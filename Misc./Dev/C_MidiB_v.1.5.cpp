// ============================================================
// C_MidiB_v1_5
// Teensy 4.1 — MIDI + LED Controller (Fader LED Mapping)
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

// ---------- LED STRIP ----------
#define LED_PIN 20
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRBW

CRGBW leds[NUM_LEDS];

// ---------- LED BEHAVIOR ----------
#define LED_START 21
#define LED_END   76
#define CHASE_WIDTH 5
#define CHASE_LOOP_TIME 3000  // ms

// ---------- COLORS ----------
const CRGBW COLOR_BLUE = CRGBW(0, 0, 255, 0);
const CRGBW COLOR_CYAN = CRGBW(0, 255, 255, 0);

// ---------- BRIGHTNESS ----------
#define LED_DEFAULT_BRIGHT 128  // 50%
uint8_t ledBrightness = LED_DEFAULT_BRIGHT;

/* ============================================================
   FADERS → LED MAP
   ============================================================ */

#define NUM_FADERS 10
uint8_t faderValues[NUM_FADERS] = {0}; // 0–127

/* ============================================================
   STATE
   ============================================================ */

bool ledsEnabled = true;
bool computerDetected = false;
bool lastComputerDetected = false;

unsigned long lastUARTTime = 0;
#define UART_TIMEOUT 2000

unsigned long lastChaseUpdate = 0;
uint16_t chasePosition = LED_START;

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  usbMIDI.setProductString("Command Wing");

  UART_PORT.begin(UART_BAUD);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(ledBrightness);
  FastLED.clear(true);

  sendOK();
}

/* ============================================================
   UART HELPERS
   ============================================================ */

void sendOK() {
  UART_PORT.println("OK");
  computerDetected = true;
  lastUARTTime = millis();
}

void handleUARTCommand(const String &cmd) {

  if (cmd.startsWith("EXEC ")) {
    int cc = cmd.substring(5).toInt();
    if (cc > 0 && cc <= 30) {
      usbMIDI.sendControlChange(cc, 127, 1);
    } else {
      // release
      // optional: track last CC if needed
    }
  }

  else if (cmd == "LED OFF") {
    ledsEnabled = false;
    FastLED.clear(true);
  }

  else if (cmd == "LED ON") {
    ledsEnabled = true;
    FastLED.setBrightness(LED_DEFAULT_BRIGHT);
  }

  else if (cmd == "STATUS?") {
    UART_PORT.println("OK");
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

    lastUARTTime = millis();
    computerDetected = true;
  }
}

/* ============================================================
   MIDI INPUT (FADER FEEDBACK)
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
   LED HELPERS
   ============================================================ */

CRGBW faderColor(uint8_t value) {
  // value: 0–127 → teal amount
  uint8_t green = map(value, 0, 127, 0, 255);
  // Returns a color that shifts from dark blue to cyan/teal as value increases
  return CRGBW(0, green, 255, 0); 
}

void drawFaderLEDs() {

  // LEDs 1–10 → faders 10–1 (reverse)
  for (uint8_t i = 0; i < 10; i++) {
    // LED index i, Fader index 9-i
    leds[i] = faderColor(faderValues[9 - i]);
  }

  // LEDs 11–20 → faders 1–10 (normal)
  for (uint8_t i = 0; i < 10; i++) {
    // LED index i+10, Fader index i
    leds[i + 10] = faderColor(faderValues[i]);
  }
}

void solidBlue() {
  // CORRECTED: Starts from index 20 (LED 21) to preserve the Fader LEDs (1-20)
  for (uint16_t i = 20; i < NUM_LEDS; i++) { 
    leds[i] = COLOR_BLUE;
  }
}

void cyanChase() {

  unsigned long now = millis();
  unsigned long stepTime =
    CHASE_LOOP_TIME / (LED_END - LED_START + 1);

  if (now - lastChaseUpdate < stepTime) return;
  lastChaseUpdate = now;

  // Clear range only, keeping Fader LEDs untouched
  for (uint16_t i = LED_START; i <= LED_END; i++) {
    leds[i] = CRGBW(0, 0, 0, 0);
  }

  // Draw chase
  for (uint8_t i = 0; i < CHASE_WIDTH; i++) {
    uint16_t idx = chasePosition + i;
    // Handle wrap-around
    if (idx > LED_END) idx = LED_START + (idx - LED_END - 1);
    leds[idx] = COLOR_CYAN;
  }

  chasePosition++;
  if (chasePosition > LED_END) chasePosition = LED_START;
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();
  readMidiIn();

  // Detect loss of computer (Heartbeat logic)
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
    chasePosition = LED_START;
  }

  if (!ledsEnabled) {
    FastLED.clear(true);
  }
  else {

    // 1. Draw Fader Feedback (Always runs when enabled)
    drawFaderLEDs();

    // 2. Draw Background/Mode
    if (computerDetected) {
      // Run Solid Blue only once upon connecting
      if (!lastComputerDetected) {
        solidBlue();
      }
    }
    else {
      // Run Chase pattern when disconnected
      cyanChase();
    }

    FastLED.show();
  }

  lastComputerDetected = computerDetected;
}