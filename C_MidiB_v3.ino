// ============================================================
// C_MidiB_v3
// Teensy 4.1 — USB MIDI Controller
//
// PURPOSE
// - Receive EXEC press/release from Main board over UART
// - Send USB MIDI CC messages
// - Read local faders
// - Read local encoders (A/B + PUSH)
// - Drive LED strip
// - Status LED feedback
//
// EXEC UART PROTOCOL
// - EXEC <n> 1  → pressed
// - EXEC <n> 0  → released
//
// NO MAGICQ SERIAL
// ============================================================

#include <Arduino.h>
#include <Encoder.h>
#include <FastLED.h>

/* ============================================================
   CONFIGURATION
   ============================================================ */

// ---------- UART FROM MAIN BOARD ----------
#define UART_PORT Serial1
#define UART_BAUD 115200

// ---------- MIDI ----------
#define MIDI_CH 1

// ---------- STATUS LED ----------
#define LED_STATUS 13   // onboard LED

// ---------- LED STRIP ----------
#define LED_PIN 32      // FastLED-safe on Teensy 4.1
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRB
CRGB leds[NUM_LEDS];

// ---------- FADERS ----------
#define NUM_FADERS 10
const uint8_t faderPins[NUM_FADERS] = {
  A0, A1, A2, A3, A4, A5, A6, A7, A8, A9
};

// ---------- ENCODERS ----------
#define NUM_ENCODERS 8

// Encoder pin groups: {A, B, PUSH}
const uint8_t encoderPins[NUM_ENCODERS][3] = {
  {  2,  3,  4 },
  {  5,  6,  7 },
  {  8,  9, 10 },
  { 11, 12, 24 },
  { 25, 26, 27 },
  { 28, 29, 30 },
  { 33, 34, 35 },
  { 36, 37, 38 }
};

// ---------- MIDI CC BASES ----------
#define CC_FADER_BASE    101
#define CC_ENC_PUSH_BASE 111
#define CC_ENC_ROT_BASE  120

// ---------- TIMING ----------
#define UART_TIMEOUT        2000
#define STATUS_BLINK_TIME   40
#define ENCODER_RATE_LIMIT  5   // ms

/* ============================================================
   STATE
   ============================================================ */

// Faders
uint8_t lastFaderValues[NUM_FADERS] = {0};

// Encoders
Encoder encoders[NUM_ENCODERS] = {
  Encoder( 2,  3),
  Encoder( 5,  6),
  Encoder( 8,  9),
  Encoder(11, 12),
  Encoder(25, 26),
  Encoder(28, 29),
  Encoder(33, 34),
  Encoder(36, 37)
};

long lastEncPos[NUM_ENCODERS] = {0};
unsigned long lastEncTime[NUM_ENCODERS] = {0};
bool lastEncPush[NUM_ENCODERS] = {0};

// Status LED state
bool computerDetected = false;
unsigned long lastUARTTime = 0;
bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  pinMode(LED_STATUS, OUTPUT);
  digitalWrite(LED_STATUS, LOW);

  UART_PORT.begin(UART_BAUD);

  // Encoder push buttons
  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {
    pinMode(encoderPins[i][2], INPUT_PULLUP);
  }

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.clear(true);
}

/* ============================================================
   MIDI HELPERS
   ============================================================ */

void blinkStatus() {
  statusBlinkActive = true;
  statusBlinkUntil = millis() + STATUS_BLINK_TIME;
}

void sendMidiCC(uint8_t cc, uint8_t value) {
  usbMIDI.sendControlChange(cc, value, MIDI_CH);
  blinkStatus();
}

/* ============================================================
   UART HANDLING (EXECs)
   ============================================================ */

void handleUART(const String &cmd) {

  // Expected: "EXEC <n> <state>"
  if (!cmd.startsWith("EXEC ")) return;

  int s1 = cmd.indexOf(' ');
  int s2 = cmd.indexOf(' ', s1 + 1);
  if (s2 < 0) return;

  int execNum = cmd.substring(s1 + 1, s2).toInt();
  int state   = cmd.substring(s2 + 1).toInt();

  if (execNum < 1 || execNum > 30) return;

  if (state == 1) {
    sendMidiCC(execNum, 127);
  }
  else if (state == 0) {
    sendMidiCC(execNum, 0);
  }

  computerDetected = true;
  lastUARTTime = millis();
}

void readUART() {
  static String buffer = "";

  while (UART_PORT.available()) {
    char c = UART_PORT.read();

    if (c == '\n' || c == '\r') {
      if (buffer.length()) {
        handleUART(buffer);
        buffer = "";
      }
    }
    else {
      buffer += c;
    }
  }
}

/* ============================================================
   FADERS → MIDI
   ============================================================ */

void readFaders() {
  for (uint8_t i = 0; i < NUM_FADERS; i++) {
    int raw = analogRead(faderPins[i]);
    uint8_t val = map(raw, 0, 1023, 0, 127);

    if (abs(val - lastFaderValues[i]) > 1) {
      lastFaderValues[i] = val;
      sendMidiCC(CC_FADER_BASE + i, val);
    }
  }
}

/* ============================================================
   ENCODERS → MIDI
   ============================================================ */

void readEncoders() {

  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {

    // ----- ROTATION -----
    long pos = encoders[i].read();
    if (pos != lastEncPos[i]) {

      unsigned long now = millis();
      if (now - lastEncTime[i] >= ENCODER_RATE_LIMIT) {
        lastEncTime[i] = now;

        if (pos > lastEncPos[i]) {
          sendMidiCC(CC_ENC_ROT_BASE + i, 65); // CW
        } else {
          sendMidiCC(CC_ENC_ROT_BASE + i, 63); // CCW
        }
      }
      lastEncPos[i] = pos;
    }

    // ----- PUSH -----
    bool pressed = (digitalRead(encoderPins[i][2]) == LOW);
    if (pressed != lastEncPush[i]) {
      lastEncPush[i] = pressed;
      sendMidiCC(CC_ENC_PUSH_BASE + i, pressed ? 127 : 0);
    }
  }
}

/* ============================================================
   MAIN LOOP
   ============================================================ */

void loop() {

  readUART();
  readFaders();
  readEncoders();

  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
  }

  // STATUS LED behavior
  if (!computerDetected) {
    digitalWrite(LED_STATUS, LOW);
  }
  else if (statusBlinkActive && millis() < statusBlinkUntil) {
    digitalWrite(LED_STATUS, LOW);
  }
  else {
    digitalWrite(LED_STATUS, HIGH);
    statusBlinkActive = false;
  }

  // Keep USB MIDI responsive
  while (usbMIDI.read()) {}
}
