// ============================================================
// C_MidiB_v1_0
// Teensy 4.1 — MIDI + Encoder + Fader + LED Controller
// ============================================================

#include <Arduino.h>
#include <usbMIDI.h>
#include <Encoder.h>
#include <FastLED.h>

/* ============================================================
   CONFIGURATION
   ============================================================ */

// ---------- UART ----------
#define UART_PORT Serial1
#define UART_BAUD 115200

// ---------- MIDI ----------
#define MIDI_CH 1

// ---------- FADERS ----------
#define NUM_FADERS 10
const uint8_t faderPins[NUM_FADERS] = {
  A0, A1, A2, A3, A4,
  A5, A6, A7, A8, A9
};
#define FADER_CC_BASE 101

// ---------- ENCODERS ----------
#define NUM_ENCODERS 8
#define ENCODER_CC_BASE 111

// Encoder pins (A,B pairs)
Encoder encoders[NUM_ENCODERS] = {
  Encoder(2, 3),
  Encoder(4, 5),
  Encoder(6, 7),
  Encoder(8, 9),
  Encoder(10, 11),
  Encoder(12, 13),
  Encoder(14, 15),
  Encoder(16, 17)
};

// ---------- LED STRIP ----------
#define LED_PIN 20
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRBW

CRGBW leds[NUM_LEDS];

// Brightness
uint8_t ledBrightness = 64;       // Default brightness
const uint8_t LED_DEFAULT_BRIGHT = 64;

// ---------- TIMING ----------
#define FADER_DEADBAND 4          // Ignore tiny ADC noise
#define ENCODER_STEP 4            // Detents per CC step

/* ============================================================
   STATE
   ============================================================ */

uint16_t lastFaderValue[NUM_FADERS] = {0};
long lastEncoderPos[NUM_ENCODERS] = {0};

bool ledsEnabled = true;

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  // --- USB MIDI ---
  usbMIDI.setProductString("Command Wing");

  // --- UART ---
  UART_PORT.begin(UART_BAUD);

  // --- LED strip ---
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(ledBrightness);
  FastLED.clear(true);

  // --- Boot state ---
  ledsEnabled = true;
  sendOK();
}

/* ============================================================
   UART HELPERS
   ============================================================ */

void sendOK() {
  UART_PORT.println("OK");
}

void handleUARTCommand(const String &cmd) {

  // --- LED brightness to 0 ---
  if (cmd == "LED BRIGHT 0") {
    ledBrightness = 0;
    FastLED.setBrightness(0);
    FastLED.show();
    ledsEnabled = false;
  }

  // --- LED brightness default ---
  else if (cmd == "LED BRIGHT DEFAULT") {
    ledBrightness = LED_DEFAULT_BRIGHT;
    FastLED.setBrightness(ledBrightness);
    FastLED.show();
    ledsEnabled = true;
  }

  // --- Status request ---
  else if (cmd == "STATUS?") {
    sendOK();
  }
}

/* ============================================================
   UART RECEIVE
   ============================================================ */

void readUART() {
  static String buffer = "";

  while (UART_PORT.available()) {
    char c = UART_PORT.read();

    if (c == '\n' || c == '\r') {
      if (buffer.length()) {
        handleUARTCommand(buffer);
        buffer = "";
      }
    } else {
      buffer += c;
    }
  }
}

/* ============================================================
   FADERS
   ============================================================ */

void readFaders() {

  for (uint8_t i = 0; i < NUM_FADERS; i++) {

    uint16_t raw = analogRead(faderPins[i]);      // 0–1023
    uint16_t value = raw >> 3;                     // 0–127

    if (abs((int)value - (int)lastFaderValue[i]) > FADER_DEADBAND) {
      lastFaderValue[i] = value;
      usbMIDI.sendControlChange(FADER_CC_BASE + i, value, MIDI_CH);
    }
  }
}

/* ============================================================
   ENCODERS
   ============================================================ */

void readEncoders() {

  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {

    long pos = encoders[i].read();
    long delta = pos - lastEncoderPos[i];

    if (abs(delta) >= ENCODER_STEP) {

      int steps = delta / ENCODER_STEP;
      lastEncoderPos[i] += steps * ENCODER_STEP;

      // Convert to relative CC
      uint8_t value = (steps > 0) ? 1 : 127;

      usbMIDI.sendControlChange(
        ENCODER_CC_BASE + i,
        value,
        MIDI_CH
      );
    }
  }
}

/* ============================================================
   LED PLACEHOLDER
   ============================================================ */

void updateLEDs() {
  if (!ledsEnabled) return;

  // Placeholder pattern (solid white, dim)
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = CRGBW(0, 0, 0, 20);
  }
  FastLED.show();
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();
  readFaders();
  readEncoders();
  updateLEDs();

  // USB MIDI housekeeping
  while (usbMIDI.read()) {}
}
