// ============================================================
// C_SerialB_v3
// Teensy 4.1 — MagicQ Serial Control Surface
//
// PURPOSE
// - Receive EXEC press/release from Main board over UART
// - Send ChamSys Rem serial commands to MagicQ
// - Read local faders
// - Read local encoders (A/B + PUSH)
// - Drive LED strip
// - Status LED feedback
//
// EXEC UART PROTOCOL
// - EXEC <n> 1  → pressed
// - EXEC <n> 0  → released
//
// NO USB MIDI
// ============================================================

#include <Arduino.h>
#include <Encoder.h>
#include <FastLED.h>

/* ============================================================
   SERIAL CONFIG
   ============================================================ */

// ---------- UART FROM MAIN BOARD ----------
#define UART_IN   Serial1
#define UART_BAUD 115200

// ---------- SERIAL TO MAGICQ ----------
#define MQ_SERIAL Serial
#define MQ_BAUD   115200

/* ============================================================
   STATUS LED
   ============================================================ */

#define LED_STATUS 13   // onboard LED

/* ============================================================
   LED STRIP
   ============================================================ */

#define LED_PIN 32      // FastLED-safe pin
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];

/* ============================================================
   FADERS
   ============================================================ */

#define NUM_FADERS 10
const uint8_t faderPins[NUM_FADERS] = {
  A0,A1,A2,A3,A4,A5,A6,A7,A8,A9
};

uint8_t lastFader[NUM_FADERS] = {0};

/* ============================================================
   ENCODERS
   ============================================================ */

#define NUM_ENCODERS 8

// A, B, PUSH
const uint8_t encoderPins[NUM_ENCODERS][3] = {
  { 36, 37, 38 },
  { 33, 34, 35 },
  { 28, 29, 30 },
  { 25, 26, 27 },
  { 11, 12, 24 },
  {  8,  9, 10 },
  {  5,  6,  7 },
  {  2,  3,  4 }
};

Encoder encoders[NUM_ENCODERS] = {
  Encoder(36,37),
  Encoder(33,34),
  Encoder(28,29),
  Encoder(25,26),
  Encoder(11,12),
  Encoder(8,9),
  Encoder(5,6),
  Encoder(2,3)
};

long lastEncPos[NUM_ENCODERS] = {0};
unsigned long lastEncTime[NUM_ENCODERS] = {0};
bool lastEncPush[NUM_ENCODERS] = {0};

#define ENC_RATE_LIMIT 5   // ms

/* ============================================================
   STATUS / ACTIVITY STATE
   ============================================================ */

bool computerDetected = false;
unsigned long lastActivityTime = 0;

bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;

#define UART_TIMEOUT      2000
#define STATUS_BLINK_TIME 40

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  pinMode(LED_STATUS, OUTPUT);
  digitalWrite(LED_STATUS, LOW);

  UART_IN.begin(UART_BAUD);
  MQ_SERIAL.begin(MQ_BAUD);

  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {
    pinMode(encoderPins[i][2], INPUT_PULLUP);
  }

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.clear(true);

  MQ_SERIAL.println("READY");
}

/* ============================================================
   STATUS / ACTIVITY HELPERS
   ============================================================ */

void signalActivity() {
  computerDetected = true;
  lastActivityTime = millis();
  statusBlinkActive = true;
  statusBlinkUntil = millis() + STATUS_BLINK_TIME;
}

/* ============================================================
   MAGICQ SERIAL SEND
   ============================================================ */

void sendMQ(const String &cmd) {
  MQ_SERIAL.print(cmd);
  MQ_SERIAL.print("\r\n");
  signalActivity();
}

/* ============================================================
   EXEC HANDLING (FROM MAIN BOARD)
   ============================================================ */

void handleExec(const String &cmd) {

  // Expected: "EXEC <n> <state>"
  int s1 = cmd.indexOf(' ');
  int s2 = cmd.indexOf(' ', s1 + 1);
  if (s2 < 0) return;

  int exec  = cmd.substring(s1 + 1, s2).toInt();
  int state = cmd.substring(s2 + 1).toInt();

  if (exec < 1 || exec > 30) return;

  // EXEC 1–10 → PAUSE
  if (exec <= 10) {
    if (state == 1)
      sendMQ("PB " + String(exec) + " PAUSE");
  }

  // EXEC 11–20 → GO
  else if (exec <= 20) {
    if (state == 1)
      sendMQ("PB " + String(exec - 10) + " GO");
  }

  // EXEC 21–30 → FLASH
  else {
    if (state == 1)
      sendMQ("PB " + String(exec - 20) + " FLASH");
    else
      sendMQ("PB " + String(exec - 20) + " RELEASE");
  }
}

/* ============================================================
   UART RECEIVE (FROM MAIN BOARD)
   ============================================================ */

void readUART() {
  static String buffer = "";

  while (UART_IN.available()) {
    char c = UART_IN.read();

    if (c == '\n' || c == '\r') {
      if (buffer.startsWith("EXEC ")) {
        handleExec(buffer);
      }
      buffer = "";
    }
    else {
      buffer += c;
    }
  }
}

/* ============================================================
   FADERS → MAGICQ
   ============================================================ */

void readFaders() {

  for (uint8_t i = 0; i < NUM_FADERS; i++) {
    int raw = analogRead(faderPins[i]);
    uint8_t val = map(raw, 0, 1023, 0, 100);

    if (abs(val - lastFader[i]) > 1) {
      lastFader[i] = val;
      sendMQ("PB " + String(i + 1) + " LEVEL " + String(val));
    }
  }
}

/* ============================================================
   ENCODERS → MAGICQ
   ============================================================ */

void readEncoders() {

  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {

    // ----- ROTATION -----
    long pos = encoders[i].read();
    if (pos != lastEncPos[i]) {

      unsigned long now = millis();
      if (now - lastEncTime[i] >= ENC_RATE_LIMIT) {
        lastEncTime[i] = now;

        if (pos > lastEncPos[i])
          sendMQ("ENC " + String(i + 1) + " +");
        else
          sendMQ("ENC " + String(i + 1) + " -");
      }
      lastEncPos[i] = pos;
    }

    // ----- PUSH -----
    bool pressed = (digitalRead(encoderPins[i][2]) == LOW);
    if (pressed != lastEncPush[i]) {
      lastEncPush[i] = pressed;
      if (pressed)
        sendMQ("ENC " + String(i + 1) + " PUSH");
      else
        sendMQ("ENC " + String(i + 1) + " RELEASE");
    }
  }
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();
  readFaders();
  readEncoders();

  // Computer / MagicQ timeout
  if (computerDetected && millis() - lastActivityTime > UART_TIMEOUT) {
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
}
