// ============================================================
// C_MidiB_v1_9_3
// Teensy 4.1 — MIDI + LED Controller
//
// MIDI OUT:
// - EXEC buttons (from Board 1): CC 1–30
// - FADERS 1–10 (local):        CC 101–110 (absolute)
// - ENCODERS 1–8 (from Board 1):CC 120–127 (relative)
//
// MIDI IN:
// - CC 101–110 → LED feedback
//
// NO MAGICQ SERIAL
// NO OSC
// ============================================================

#include <Arduino.h>
#include <Encoder.h>
#include <FastLED.h>

/* ============================================================
   CONFIGURATION
   ============================================================ */

// ---------- UART FROM BOARD 1 ----------
#define UART_PORT Serial1
#define UART_BAUD 115200

// ---------- MIDI ----------
#define MIDI_CH 1

// ---------- STATUS LED ----------
#define LED_LEFT 13

// ---------- LED STRIP ----------
#define LED_PIN 20
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];

// ---------- LED BEHAVIOR ----------
#define LED_START 21
#define LED_END   76
#define CHASE_WIDTH 5
#define CHASE_LOOP_TIME 3000

// ---------- BRIGHTNESS ----------
#define LED_DEFAULT_BRIGHT 128

// ---------- FADERS ----------
#define NUM_FADERS 10
const uint8_t faderPins[NUM_FADERS] = {
  A0,A1,A2,A3,A4,A5,A6,A7,A8,A9
};

// ---------- ENCODERS ----------
#define NUM_ENCODERS 8
#define ENCODER_CC_BASE 120

// ---------- TIMING ----------
#define UART_TIMEOUT 2000
#define STATUS_BLINK_TIME 40
#define ENCODER_RATE_LIMIT 5   // ms

/* ============================================================
   STATE
   ============================================================ */

uint8_t faderValues[NUM_FADERS] = {0};
uint8_t lastFaderValues[NUM_FADERS] = {0};

bool computerDetected = false;
unsigned long lastUARTTime = 0;

bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;

// EXEC
uint8_t activeExec = 0;

// Encoder rate limit
unsigned long lastEncTime[NUM_ENCODERS] = {0};

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  pinMode(LED_LEFT, OUTPUT);
  digitalWrite(LED_LEFT, LOW);

  UART_PORT.begin(UART_BAUD);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(LED_DEFAULT_BRIGHT);
  FastLED.clear(true);
}

/* ============================================================
   MIDI SEND HELPERS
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
   UART HANDLING (EXEC + ENCODERS)
   ============================================================ */

void handleUART(const String &cmd) {

  // ---------- EXEC ----------
  if (cmd.startsWith("EXEC ")) {
    int n = cmd.substring(5).toInt();

    if (n > 0 && n <= 30) {
      activeExec = n;
      sendMidiCC(n, 127);
    }
    else if (n == 0 && activeExec > 0) {
      sendMidiCC(activeExec, 0);
      activeExec = 0;
    }
  }

  // ---------- ENCODERS ----------
  else if (cmd.startsWith("ENC ")) {
    uint8_t enc = cmd.substring(4,5).toInt();   // 1–8
    char dir = cmd.charAt(cmd.length() - 1);

    if (enc < 1 || enc > NUM_ENCODERS) return;

    unsigned long now = millis();
    if (now - lastEncTime[enc - 1] < ENCODER_RATE_LIMIT) return;
    lastEncTime[enc - 1] = now;

    uint8_t cc = ENCODER_CC_BASE + (enc - 1);

    if (dir == '+') sendMidiCC(cc, 65);
    else if (dir == '-') sendMidiCC(cc, 63);
  }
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
    } else {
      buffer += c;
    }

    computerDetected = true;
    lastUARTTime = millis();
  }
}

/* ============================================================
   FADERS → MIDI CC 101–110
   ============================================================ */

void readFaders() {
  for (uint8_t i = 0; i < NUM_FADERS; i++) {
    int raw = analogRead(faderPins[i]);
    uint8_t val = map(raw, 0, 1023, 0, 127);

    if (abs(val - lastFaderValues[i]) > 1) {
      lastFaderValues[i] = val;
      sendMidiCC(101 + i, val);
    }
  }
}

/* ============================================================
   MIDI IN → LED FEEDBACK
   ============================================================ */

void readMidiIn() {
  while (usbMIDI.read()) {
    if (usbMIDI.getType() == usbMIDI.ControlChange) {
      uint8_t cc = usbMIDI.getData1();
      uint8_t val = usbMIDI.getData2();

      if (cc >= 101 && cc <= 110) {
        faderValues[cc - 101] = val;
      }
    }
  }
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();
  readFaders();
  readMidiIn();

  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
  }

  // STATUS LED
  if (!computerDetected) digitalWrite(LED_LEFT, LOW);
  else if (statusBlinkActive && millis() < statusBlinkUntil)
    digitalWrite(LED_LEFT, LOW);
  else {
    digitalWrite(LED_LEFT, HIGH);
    statusBlinkActive = false;
  }

  // Required to keep USB MIDI responsive
  while (usbMIDI.read()) {}
}
