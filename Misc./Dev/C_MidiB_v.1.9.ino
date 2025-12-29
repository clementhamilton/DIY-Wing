// ============================================================
// C_MidiB_v1_9
// Teensy 4.1 — MIDI + LED Controller
// EXEC from Board 1 → MIDI CC starting at CC 1
//
// STATUS LED LEFT:
//   OFF  = no computer detected
//   ON   = computer detected
//   BLINK OFF→ON on each MIDI message SENT by Board 2
// ============================================================

#include <Arduino.h>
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

// ---------- STATUS LED ----------
#define LED_LEFT 21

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

// ---------- COLORS ----------
const CRGB COLOR_BLUE = CRGB(0, 0, 255);
const CRGB COLOR_CYAN = CRGB(0, 255, 255);

// ---------- BRIGHTNESS ----------
#define LED_DEFAULT_BRIGHT 128
uint8_t ledBrightness = LED_DEFAULT_BRIGHT;

/* ============================================================
   FADERS → LED MAP
   ============================================================ */

#define NUM_FADERS 10
uint8_t faderValues[NUM_FADERS] = {0};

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

// ---------- EXEC → MIDI ----------
uint8_t activeExec = 0;

// ---------- STATUS LED BLINK ----------
bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;
#define STATUS_BLINK_TIME 40   // ms (short, crisp)

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  pinMode(LED_LEFT, OUTPUT);
  digitalWrite(LED_LEFT, LOW);

  UART_PORT.begin(UART_BAUD);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(ledBrightness);
  FastLED.clear(true);

  UART_PORT.println("OK");
}

/* ============================================================
   MIDI SEND HELPER (centralized blink trigger)
   ============================================================ */

void sendMidiCC(uint8_t cc, uint8_t value) {
  usbMIDI.sendControlChange(cc, value, MIDI_CH);

  if (computerDetected) {
    statusBlinkActive = true;
    statusBlinkUntil = millis() + STATUS_BLINK_TIME;
  }
}

/* ============================================================
   UART HANDLING
   ============================================================ */

void handleUARTCommand(const String &cmd) {

  // ---------- EXEC → MIDI CC ----------
  if (cmd.startsWith("EXEC ")) {
    int execNum = cmd.substring(5).toInt();

    if (execNum > 0 && execNum <= 127) {
      activeExec = execNum;
      sendMidiCC(activeExec, 127);
    }
    else if (execNum == 0 && activeExec > 0) {
      sendMidiCC(activeExec, 0);
      activeExec = 0;
    }
    return;
  }

  // ---------- LED STRIP ----------
  if (cmd == "LED OFF") {
    ledsEnabled = false;
    FastLED.clear(true);
  }
  else if (cmd == "LED ON") {
    ledsEnabled = true;
    FastLED.setBrightness(LED_DEFAULT_BRIGHT);
    FastLED.show();
  }

  // ---------- Legacy ----------
  else if (cmd == "LED BRIGHT 0") {
    ledsEnabled = false;
    FastLED.clear(true);
  }
  else if (cmd == "LED BRIGHT DEFAULT") {
    ledsEnabled = true;
    FastLED.setBrightness(LED_DEFAULT_BRIGHT);
    FastLED.show();
  }

  else if (cmd == "STATUS?") {
    UART_PORT.println("OK");
  }
}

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

CRGB faderColor(uint8_t value) {
  uint8_t green = map(value, 0, 127, 0, 255);
  return CRGB(0, green, 255);
}

void drawFaderLEDs() {
  for (uint8_t i = 0; i < 10; i++) {
    leds[i]      = faderColor(faderValues[9 - i]);
    leds[i + 10] = faderColor(faderValues[i]);
  }
}

void solidBlue() {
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

  for (uint16_t i = LED_START; i <= LED_END; i++) {
    leds[i] = CRGB::Black;
  }

  for (uint8_t i = 0; i < CHASE_WIDTH; i++) {
    uint16_t idx = chasePosition + i;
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

  // --- Computer timeout ---
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
    chasePosition = LED_START;
  }

  // --- STATUS LED LEFT ---
  if (!computerDetected) {
    digitalWrite(LED_LEFT, LOW);
  }
  else if (statusBlinkActive && millis() < statusBlinkUntil) {
    digitalWrite(LED_LEFT, LOW);
  }
  else {
    digitalWrite(LED_LEFT, HIGH);
    statusBlinkActive = false;
  }

  // --- LED STRIP ---
  if (!ledsEnabled) {
    FastLED.clear(true);
  }
  else {

    drawFaderLEDs();

    if (computerDetected) {
      if (!lastComputerDetected) {
        solidBlue();
      }
    }
    else {
      cyanChase();
    }

    FastLED.show();
  }

  lastComputerDetected = computerDetected;
}
