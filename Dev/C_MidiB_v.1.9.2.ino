// ============================================================
// C_MidiB_v1_9
// Teensy 4.1 — MIDI + LED Controller
//
// PURPOSE
// - Receives EXEC commands from Board 1 over UART
// - Converts EXEC presses/releases into MIDI CC messages
// - Receives MIDI feedback (faders) from the computer
// - Drives an RGB LED strip with status + fader feedback
// - Drives a STATUS LED that indicates:
//     * Computer presence
//     * MIDI OUT activity (blink)
//
// STATUS LED LEFT LOGIC
// - OFF  : no computer detected
// - ON   : computer detected
// - BLINK: each MIDI message sent by this board
// ============================================================

#include <Arduino.h>     // Core Arduino types and functions
#include <Encoder.h>     // (Reserved / future use)
#include <FastLED.h>     // LED strip control

/* ============================================================
   CONFIGURATION
   ============================================================ */

// ---------- UART ----------
// Serial link to Board 1 (EXEC buttons & commands)
#define UART_PORT Serial1
#define UART_BAUD 115200

// ---------- MIDI ----------
// MIDI channel used when sending CC messages to the computer
#define MIDI_CH 1

// ---------- STATUS LED ----------
// Simple single-color LED used for diagnostics
#define LED_LEFT 21

// ---------- LED STRIP ----------
// Addressable RGB LED strip configuration
#define LED_PIN 20
#define NUM_LEDS 84
#define LED_TYPE SK6812
#define COLOR_ORDER GRB     // FastLED-compatible RGB ordering

// LED array managed by FastLED
CRGB leds[NUM_LEDS];

// ---------- LED STRIP BEHAVIOR ----------
// Region used for the chase animation
#define LED_START 21
#define LED_END   76

#define CHASE_WIDTH 5        // Number of LEDs lit in the chase
#define CHASE_LOOP_TIME 3000 // Time for one full chase loop (ms)

// ---------- COLORS ----------
const CRGB COLOR_BLUE = CRGB(0, 0, 255);
const CRGB COLOR_CYAN = CRGB(0, 255, 255);

// ---------- BRIGHTNESS ----------
#define LED_DEFAULT_BRIGHT 128  // ~50% brightness
uint8_t ledBrightness = LED_DEFAULT_BRIGHT;

/* ============================================================
   FADERS → LED MAP
   ============================================================ */

// Number of faders expected from MIDI feedback
#define NUM_FADERS 10

// Stores the last received MIDI CC value for each fader
// Range: 0–127
uint8_t faderValues[NUM_FADERS] = {0};

/* ============================================================
   RUNTIME STATE
   ============================================================ */

// Whether LED strip output is enabled at all
bool ledsEnabled = true;

// Computer detection based on UART activity
bool computerDetected = false;
bool lastComputerDetected = false;

// Timestamp of last UART activity
unsigned long lastUARTTime = 0;

// If no UART data is seen for this long, assume computer lost
#define UART_TIMEOUT 2000  // ms

// Variables for the cyan chase animation
unsigned long lastChaseUpdate = 0;
uint16_t chasePosition = LED_START;

// ---------- EXEC → MIDI ----------
// Stores which EXEC button is currently active
// Needed because "EXEC 0" means "release last one"
uint8_t activeExec = 0;

// ---------- STATUS LED BLINK ----------
// Indicates a MIDI message was just sent
bool statusBlinkActive = false;

// Timestamp until which the blink stays active
unsigned long statusBlinkUntil = 0;

// How long the blink lasts (short = crisp visual feedback)
#define STATUS_BLINK_TIME 40   // ms

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  // Configure the status LED pin
  pinMode(LED_LEFT, OUTPUT);
  digitalWrite(LED_LEFT, LOW); // Start OFF

  // Start UART communication with Board 1
  UART_PORT.begin(UART_BAUD);

  // Initialize the LED strip
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(ledBrightness);
  FastLED.clear(true);  // Clear LEDs and push to strip

  // Optional startup message
  UART_PORT.println("OK");
}

/* ============================================================
   MIDI SEND HELPER
   ============================================================ */

// Centralized function for sending MIDI CC messages
// This ensures that every MIDI OUT triggers the status LED blink
void sendMidiCC(uint8_t cc, uint8_t value) {

  // Send MIDI Control Change message over USB
  usbMIDI.sendControlChange(cc, value, MIDI_CH);

  // Trigger status LED blink ONLY if a computer is present
  if (computerDetected) {
    statusBlinkActive = true;
    statusBlinkUntil = millis() + STATUS_BLINK_TIME;
  }
}

/* ============================================================
   UART COMMAND HANDLING
   ============================================================ */

// Parses and executes a single complete UART command
void handleUARTCommand(const String &cmd) {

  // ---------- EXEC → MIDI ----------
  // Format: "EXEC <number>"
  if (cmd.startsWith("EXEC ")) {

    // Convert the number after "EXEC "
    int execNum = cmd.substring(5).toInt();

    // EXEC press
    if (execNum > 0 && execNum <= 127) {
      activeExec = execNum;
      sendMidiCC(activeExec, 127); // Button down
    }

    // EXEC release
    else if (execNum == 0 && activeExec > 0) {
      sendMidiCC(activeExec, 0);   // Button up
      activeExec = 0;
    }
    return; // EXEC handled, exit early
  }

  // ---------- LED STRIP CONTROL ----------
  // Commands coming from Board 1 long-press
  if (cmd == "LED OFF") {
    ledsEnabled = false;
    FastLED.clear(true);
  }
  else if (cmd == "LED ON") {
    ledsEnabled = true;
    FastLED.setBrightness(LED_DEFAULT_BRIGHT);
    FastLED.show();
  }

  // ---------- LEGACY / BACKWARD COMPAT ----------
  else if (cmd == "LED BRIGHT 0") {
    ledsEnabled = false;
    FastLED.clear(true);
  }
  else if (cmd == "LED BRIGHT DEFAULT") {
    ledsEnabled = true;
    FastLED.setBrightness(LED_DEFAULT_BRIGHT);
    FastLED.show();
  }

  // ---------- HANDSHAKE ----------
  else if (cmd == "STATUS?") {
    UART_PORT.println("OK");
  }
}

/* ============================================================
   UART INPUT
   ============================================================ */

// Reads incoming UART bytes and assembles commands line-by-line
void readUART() {
  static String buffer = ""; // Accumulates characters until newline

  while (UART_PORT.available()) {
    char c = UART_PORT.read();

    // End of command
    if (c == '\n' || c == '\r') {
      if (buffer.length()) {
        handleUARTCommand(buffer);
        buffer = "";
      }
    }
    // Normal character
    else {
      buffer += c;
    }

    // Any UART activity means the computer is alive
    lastUARTTime = millis();
    computerDetected = true;
  }
}

/* ============================================================
   MIDI INPUT (FROM COMPUTER)
   ============================================================ */

// Reads MIDI coming from the computer
// Used only for LED feedback (fader visualization)
void readMidiIn() {
  while (usbMIDI.read()) {

    // Only care about Control Change messages
    if (usbMIDI.getType() == usbMIDI.ControlChange) {
      uint8_t cc  = usbMIDI.getData1();
      uint8_t val = usbMIDI.getData2();

      // CC 101–110 map to faders 1–10
      if (cc >= 101 && cc <= 110) {
        faderValues[cc - 101] = val;
      }
    }
  }
}

/* ============================================================
   LED STRIP HELPERS
   ============================================================ */

// Converts a fader value (0–127) to a color
// Blue (low) → Cyan (high)
CRGB faderColor(uint8_t value) {
  uint8_t green = map(value, 0, 127, 0, 255);
  return CRGB(0, green, 255);
}

// Draws fader feedback on LEDs 0–19
void drawFaderLEDs() {

  // LEDs 0–9 show faders 10–1 (reversed)
  for (uint8_t i = 0; i < 10; i++) {
    leds[i] = faderColor(faderValues[9 - i]);
  }

  // LEDs 10–19 show faders 1–10 (normal)
  for (uint8_t i = 0; i < 10; i++) {
    leds[i + 10] = faderColor(faderValues[i]);
  }
}

// Fills the rest of the strip with solid blue
void solidBlue() {
  for (uint16_t i = 20; i < NUM_LEDS; i++) {
    leds[i] = COLOR_BLUE;
  }
}

// Cyan chase animation (runs when no computer is detected)
void cyanChase() {

  unsigned long now = millis();

  // Time per chase step
  unsigned long stepTime =
    CHASE_LOOP_TIME / (LED_END - LED_START + 1);

  // Throttle updates
  if (now - lastChaseUpdate < stepTime) return;
  lastChaseUpdate = now;

  // Clear chase area
  for (uint16_t i = LED_START; i <= LED_END; i++) {
    leds[i] = CRGB::Black;
  }

  // Draw chase segment
  for (uint8_t i = 0; i < CHASE_WIDTH; i++) {
    uint16_t idx = chasePosition + i;
    if (idx > LED_END) idx = LED_START + (idx - LED_END - 1);
    leds[idx] = COLOR_CYAN;
  }

  // Advance chase
  chasePosition++;
  if (chasePosition > LED_END) chasePosition = LED_START;
}

/* ============================================================
   MAIN LOOP
   ============================================================ */

void loop() {

  // Handle UART commands from Board 1
  readUART();

  // Handle MIDI input from the computer
  readMidiIn();

  // Detect loss of computer connection
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
    chasePosition = LED_START;
  }

  // ---------- STATUS LED LEFT ----------
  // OFF  if no computer
  // OFF  briefly when blinking
  // ON   otherwise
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

  // ---------- LED STRIP ----------
  if (!ledsEnabled) {
    FastLED.clear(true);
  }
  else {

    // Draw fader feedback
    drawFaderLEDs();

    // Background animation
    if (computerDetected) {
      if (!lastComputerDetected) {
        solidBlue(); // One-time fill when computer appears
      }
    }
    else {
      cyanChase();
    }

    FastLED.show();
  }

  lastComputerDetected = computerDetected;
}
