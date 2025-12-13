// ============================================================
// C_MidiB_v1_2
// Teensy 4.1 — MIDI + LED Controller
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

// ---------- DEFAULT COLORS ----------
const CRGBW COLOR_BLUE = CRGBW(0, 0, 255, 0);
const CRGBW COLOR_CYAN = CRGBW(0, 255, 255, 0);

// ---------- BRIGHTNESS ----------
#define LED_DEFAULT_BRIGHT 128  // 50%
uint8_t ledBrightness = LED_DEFAULT_BRIGHT;

/* ============================================================
   STATE
   ============================================================ */

bool ledsEnabled = true;
bool computerDetected = false;

unsigned long lastUARTTime = 0;
#define UART_TIMEOUT 2000  // ms until computer considered gone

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

  if (cmd == "LED BRIGHT 0") {
    ledsEnabled = false;
    FastLED.clear(true);
  }

  else if (cmd == "LED BRIGHT DEFAULT") {
    ledsEnabled = true;
    ledBrightness = LED_DEFAULT_BRIGHT;
    FastLED.setBrightness(ledBrightness);
    FastLED.show(); // <--- RECOMMENDED ADDITION
  }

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

    lastUARTTime = millis();
    computerDetected = true;
  }
}

/* ============================================================
   LED MODES
   ============================================================ */

void solidBlue() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = COLOR_BLUE;
  }
  FastLED.show();
}

void cyanChase() {

  unsigned long now = millis();
  unsigned long stepTime =
    CHASE_LOOP_TIME / (LED_END - LED_START + 1);

  if (now - lastChaseUpdate < stepTime) return;
  lastChaseUpdate = now;

  // Clear range
  for (uint16_t i = LED_START; i <= LED_END; i++) {
    leds[i] = CRGBW(0, 0, 0, 0);
  }

  // Draw chase
  for (uint8_t i = 0; i < CHASE_WIDTH; i++) {
    uint16_t idx = chasePosition + i;
    if (idx > LED_END) idx = LED_START + (idx - LED_END - 1);
    leds[idx] = COLOR_CYAN;
  }

  chasePosition++;
  if (chasePosition > LED_END) chasePosition = LED_START;

  FastLED.show();
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();

  // Detect loss of computer
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
    chasePosition = LED_START;
  }

  if (!ledsEnabled) {
    FastLED.clear(true);
  }
  else if (computerDetected) {
    solidBlue();
  }
  else {
    cyanChase();
  }

  while (usbMIDI.read()) {}
}
