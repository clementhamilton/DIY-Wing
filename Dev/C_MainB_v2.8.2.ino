// ============================================================
// C_MainB_v2_8
// Teensy 4.0/4.1 — Keyboard + EXEC sender
//
// PURPOSE
// - Scans an 8×14 key matrix
// - Columns 0–3 send USB keyboard shortcuts (HID)
// - Columns 4–13 send EXEC commands to Board 2 over UART
// - A specific long-press sends LED strip ON/OFF commands
//
// IMPORTANT
// - NO USB MIDI
// - NO direct LED strip control
// - Board 2 owns all MIDI + LED output
// ============================================================

#include <Arduino.h>    // Core Arduino functions
#include <Keyboard.h>   // USB HID keyboard support

/* ============================================================
   MATRIX CONFIGURATION
   ============================================================ */

// Number of rows and columns in the key matrix
#define ROWS 8
#define COLS 14

// Column pins (outputs)
// One column is driven LOW at a time during scanning
const uint8_t colPins[COLS] = {
  2,3,4,5,6,7,8,9,10,11,12,13,14,15
};

// Row pins (inputs with pullups)
// A pressed key connects the active column to a row
const uint8_t rowPins[ROWS] = {
  16,17,18,19,20,21,22,23
};

/* ============================================================
   UART (TO BOARD 2)
   ============================================================ */

// Serial port used to send EXEC + LED commands
#define UART Serial1
#define UART_BAUD 115200

/* ============================================================
   LOCAL INDICATOR LED
   ============================================================ */

// Optional local LED (not part of system state)
#define LED_RIGHT 24

/* ============================================================
   TIMING CONSTANTS
   ============================================================ */

// Debounce time for each key (ms)
#define DEBOUNCE_DELAY 10

// Duration required to trigger a long press (ms)
#define LONG_PRESS_TIME 4000

/* ============================================================
   HID KEYMAP (COLUMNS 0–3 ONLY)
   ============================================================ */

// Marker for empty keys
#define NO_KEY 0

// Types of HID key actions supported
enum KeyType {
  KT_NONE,       // No action
  KT_KEY,        // Simple key press
  KT_CTRL_KEY,   // CTRL + key combination
  KT_SHIFT,      // Shift modifier
  KT_FKEY        // Function key
};

// Description of one HID action
struct HidKey {
  KeyType type;
  uint16_t key;
};

// HID key mapping for rows × first 4 columns
// Only columns 0–3 are used for keyboard shortcuts
const HidKey hidKeymap[8][4] = {
  /* Row 0 */ { {KT_KEY, KEY_N}, {KT_KEY, KEY_A}, {KT_KEY, KEY_P}, {KT_NONE, 0} },
  /* Row 1 */ { {KT_KEY, KEY_E}, {KT_KEY, KEY_F}, {KT_KEY, KEY_H}, {KT_KEY, KEY_X} },
  /* Row 2 */ { {KT_KEY, KEY_S}, {KT_KEY, KEY_M}, {KT_KEY, KEY_B}, {KT_KEY, KEY_L} },
  /* Row 3 */ { {KT_KEY, KEY_R}, {KT_KEY, KEY_U}, {KT_KEY, KEY_L}, {KT_NONE, 0} },
  /* Row 4 */ { {KT_SHIFT, 0},   {KT_NONE, 0},   {KT_NONE, 0},   {KT_FKEY, KEY_F6} },
  /* Row 5 */ { {KT_CTRL_KEY, KEY_F}, {KT_CTRL_KEY, KEY_L}, {KT_CTRL_KEY, KEY_G}, {KT_FKEY, KEY_F7} },
  /* Row 6 */ { {KT_CTRL_KEY, KEY_B}, {KT_CTRL_KEY, KEY_C}, {KT_CTRL_KEY, KEY_P}, {KT_NONE, 0} },
  /* Row 7 */ { {KT_FKEY, KEY_F3}, {KT_FKEY, KEY_F2}, {KT_FKEY, KEY_F1}, {KT_FKEY, KEY_F5} }
};

/* ============================================================
   RUNTIME STATE
   ============================================================ */

// Debounced key state (true = pressed)
bool keyState[ROWS][COLS] = {};

// Last raw reading from GPIO (used for debouncing)
bool lastReading[ROWS][COLS] = {};

// Whether the long-press action has already fired
bool longPressFired[ROWS][COLS] = {};

// Timestamp of last state change per key
unsigned long lastDebounce[ROWS][COLS] = {};

// Timestamp when key was pressed (for long press detection)
unsigned long pressTime[ROWS][COLS] = {};

// Logical LED strip state (tracked here, executed on Board 2)
bool ledsDimmed = false;

/* ============================================================
   EXEC KEY HELPERS
   ============================================================ */

// Determines whether a given row/column is an EXEC button
bool isExecute(uint8_t r, uint8_t c) {
  return (c >= 4 && c <= 13) && (r == 0 || r == 6 || r == 7);
}

// Converts a row/column into an EXEC index
// Row 6 → EXEC 1–10
// Row 7 → EXEC 11–20
// Row 0 → EXEC 21–30
uint8_t executeIndex(uint8_t r, uint8_t c) {
  uint8_t idx = c - 4;
  if (r == 6) return 1  + idx;
  if (r == 7) return 11 + idx;
  if (r == 0) return 21 + idx;
  return 0;
}

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  // Enable USB keyboard device
  Keyboard.begin();

  // Start UART link to Board 2
  UART.begin(UART_BAUD);

  // Local indicator LED (optional)
  pinMode(LED_RIGHT, OUTPUT);
  digitalWrite(LED_RIGHT, LOW);

  // Configure column pins as outputs (idle HIGH)
  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }

  // Configure row pins as inputs with pullups
  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }
}

/* ============================================================
   HID KEY HELPERS
   ============================================================ */

// Presses the HID key defined in the keymap
void pressHID(uint8_t row, uint8_t col) {
  HidKey k = hidKeymap[row][col];
  if (k.type == KT_NONE) return;

  if (k.type == KT_SHIFT) {
    Keyboard.press(KEY_LEFT_SHIFT);
  }
  else if (k.type == KT_CTRL_KEY) {
    Keyboard.press(KEY_LEFT_CTRL);
    Keyboard.press(k.key);
  }
  else {
    Keyboard.press(k.key);
  }
}

// Releases the HID key defined in the keymap
void releaseHID(uint8_t row, uint8_t col) {
  HidKey k = hidKeymap[row][col];
  if (k.type == KT_NONE) return;

  if (k.type == KT_SHIFT) {
    Keyboard.release(KEY_LEFT_SHIFT);
  }
  else if (k.type == KT_CTRL_KEY) {
    Keyboard.release(k.key);
    Keyboard.release(KEY_LEFT_CTRL);
  }
  else {
    Keyboard.release(k.key);
  }
}

/* ============================================================
   MATRIX SCANNING
   ============================================================ */

// Scans the entire key matrix once
void scanMatrix() {

  // Iterate over columns
  for (uint8_t c = 0; c < COLS; c++) {

    // Activate this column
    digitalWrite(colPins[c], LOW);
    delayMicroseconds(5); // Allow signals to settle

    // Read all rows for this column
    for (uint8_t r = 0; r < ROWS; r++) {

      // Active LOW: pressed if row reads LOW
      bool reading = (digitalRead(rowPins[r]) == LOW);

      // Debounce: detect change in raw reading
      if (reading != lastReading[r][c]) {
        lastDebounce[r][c] = millis();
        lastReading[r][c] = reading;
      }

      // Only accept the change after debounce delay
      if (millis() - lastDebounce[r][c] > DEBOUNCE_DELAY) {

        // Key state has actually changed
        if (reading != keyState[r][c]) {
          keyState[r][c] = reading;

          // -------- KEY PRESSED --------
          if (reading) {
            pressTime[r][c] = millis();
            longPressFired[r][c] = false;

            // EXEC key → send EXEC number to Board 2
            if (isExecute(r, c)) {
              UART.print("EXEC ");
              UART.println(executeIndex(r, c));
            }
            // HID key → send USB keyboard press
            else if (c < 4) {
              pressHID(r, c);
            }
          }

          // -------- KEY RELEASED --------
          else {
            // EXEC release
            if (isExecute(r, c)) {
              UART.println("EXEC 0");
            }
            // HID key release (unless long-press already used it)
            else if (c < 4 && !longPressFired[r][c]) {
              releaseHID(r, c);
            }
          }
        }

        // -------- LONG PRESS DETECTION --------
        // Specific key (row 2, col 2) toggles LED strip state
        if (reading && !longPressFired[r][c] &&
            millis() - pressTime[r][c] >= LONG_PRESS_TIME &&
            r == 2 && c == 2) {

          ledsDimmed = !ledsDimmed;

          // Send LED command to Board 2
          UART.println(ledsDimmed ? "LED OFF" : "LED ON");

          longPressFired[r][c] = true;
        }
      }
    }

    // Deactivate column
    digitalWrite(colPins[c], HIGH);
  }
}

/* ============================================================
   MAIN LOOP
   ============================================================ */

void loop() {
  // Continuously scan the matrix
  scanMatrix();
}
