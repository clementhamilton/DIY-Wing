// ============================================================
// C_MainB_v2_9
// Teensy — Keyboard + EXEC sender
//
// PURPOSE
// - Scan an 8×14 key matrix
// - Columns 0–3 send USB HID keyboard shortcuts
// - Columns 4–13 send EXEC commands to Board 2 over UART
// - One long-press toggles LED strip on Board 2
//
// STATUS LED (LED_RIGHT)
// - OFF  : no computer detected (no recent activity)
// - ON   : computer detected, idle
// - BLINK: OFF→ON when data is SENT
//          • UART messages
//          • HID keypresses (press only)
//
// NOTES
// - NO USB MIDI
// - NO direct LED strip control
// - Board 2 owns MIDI + LED output
// ============================================================

#include <Arduino.h>
#include <Keyboard.h>

/* ============================================================
   MATRIX CONFIGURATION
   ============================================================ */

#define ROWS 8
#define COLS 14

// Columns: skip pin 13 to free it for the status LED
const uint8_t colPins[COLS] = {
  2, 3, 4, 5, 6, 7, 8,
  9, 10, 11, 12, 14, 15, 16
};

const uint8_t rowPins[ROWS] = {
  17, 18, 19, 20, 21, 22, 23, 24
};

/* ============================================================
   UART (TO BOARD 2)
   ============================================================ */

#define UART Serial1
#define UART_BAUD 115200

/* ============================================================
   STATUS LED
   ============================================================ */

#define LED_RIGHT 13

/* ============================================================
   TIMING CONSTANTS
   ============================================================ */

#define DEBOUNCE_DELAY     10     // ms
#define LONG_PRESS_TIME   4000   // ms
#define UART_TIMEOUT      2000   // ms
#define STATUS_BLINK_TIME 40     // ms

/* ============================================================
   HID KEYMAP (COLUMNS 0–3 ONLY)
   ============================================================ */

#define NO_KEY 0

enum KeyType {
  KT_NONE,
  KT_KEY,
  KT_CTRL_KEY,
  KT_SHIFT,
  KT_FKEY
};

struct HidKey {
  KeyType type;
  uint16_t key;
};

const HidKey hidKeymap[8][4] = {
  { {KT_KEY, KEY_N}, {KT_KEY, KEY_A}, {KT_KEY, KEY_P}, {KT_NONE, 0} },
  { {KT_KEY, KEY_E}, {KT_KEY, KEY_F}, {KT_KEY, KEY_H}, {KT_KEY, KEY_X} },
  { {KT_KEY, KEY_S}, {KT_KEY, KEY_M}, {KT_KEY, KEY_B}, {KT_KEY, KEY_L} },
  { {KT_KEY, KEY_R}, {KT_KEY, KEY_U}, {KT_KEY, KEY_L}, {KT_NONE, 0} },
  { {KT_SHIFT, 0},   {KT_NONE, 0},   {KT_NONE, 0},   {KT_FKEY, KEY_F6} },
  { {KT_CTRL_KEY, KEY_F}, {KT_CTRL_KEY, KEY_L}, {KT_CTRL_KEY, KEY_G}, {KT_FKEY, KEY_F7} },
  { {KT_CTRL_KEY, KEY_B}, {KT_CTRL_KEY, KEY_C}, {KT_CTRL_KEY, KEY_P}, {KT_NONE, 0} },
  { {KT_FKEY, KEY_F3}, {KT_FKEY, KEY_F2}, {KT_FKEY, KEY_F1}, {KT_FKEY, KEY_F5} }
};

/* ============================================================
   RUNTIME STATE
   ============================================================ */

bool keyState[ROWS][COLS] = {};
bool lastReading[ROWS][COLS] = {};
bool longPressFired[ROWS][COLS] = {};

unsigned long lastDebounce[ROWS][COLS] = {};
unsigned long pressTime[ROWS][COLS] = {};

bool ledsDimmed = false;

// --- Status / activity tracking ---
bool computerDetected = false;
unsigned long lastUARTTime = 0;

bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;

/* ============================================================
   EXEC HELPERS
   ============================================================ */

// Check whether this key is an EXEC button
bool isExecute(uint8_t r, uint8_t c) {
  return (c >= 4 && c <= 13) && (r == 0 || r == 6 || r == 7);
}

// Map row/column to EXEC index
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
   ACTIVITY / STATUS LED HELPER
   ============================================================ */

// Called whenever THIS BOARD sends data (UART or HID)
void signalActivity() {
  computerDetected = true;
  lastUARTTime = millis();

  statusBlinkActive = true;
  statusBlinkUntil = millis() + STATUS_BLINK_TIME;
}

/* ============================================================
   UART SEND HELPERS
   ============================================================ */

void sendUART(const String &msg) {
  UART.println(msg);
  signalActivity();
}

void sendUART(const char *msg) {
  sendUART(String(msg));
}

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  Keyboard.begin();
  UART.begin(UART_BAUD);

  pinMode(LED_RIGHT, OUTPUT);
  digitalWrite(LED_RIGHT, LOW);

  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }

  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }
}

/* ============================================================
   HID HELPERS
   ============================================================ */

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

  // Blink status LED on HID activity (press only)
  signalActivity();
}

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

void scanMatrix() {

  for (uint8_t c = 0; c < COLS; c++) {
    digitalWrite(colPins[c], LOW);
    delayMicroseconds(5);

    for (uint8_t r = 0; r < ROWS; r++) {

      bool reading = (digitalRead(rowPins[r]) == LOW);

      if (reading != lastReading[r][c]) {
        lastDebounce[r][c] = millis();
        lastReading[r][c] = reading;
      }

      if (millis() - lastDebounce[r][c] > DEBOUNCE_DELAY) {

        if (reading != keyState[r][c]) {
          keyState[r][c] = reading;

          // ---------- KEY PRESSED ----------
          if (reading) {
            pressTime[r][c] = millis();
            longPressFired[r][c] = false;

            if (isExecute(r, c)) {
              sendUART(String("EXEC ") + executeIndex(r, c));
            }
            else if (c < 4) {
              pressHID(r, c);
            }
          }

          // ---------- KEY RELEASED ----------
          else {
            if (isExecute(r, c)) {
              sendUART("EXEC 0");
            }
            else if (c < 4 && !longPressFired[r][c]) {
              releaseHID(r, c);
            }
          }
        }

        // ---------- LONG PRESS ----------
        // Row 2, Col 2 toggles LED strip on Board 2
        if (reading && !longPressFired[r][c] &&
            millis() - pressTime[r][c] >= LONG_PRESS_TIME &&
            r == 2 && c == 2) {

          ledsDimmed = !ledsDimmed;
          sendUART(ledsDimmed ? "LED OFF" : "LED ON");
          longPressFired[r][c] = true;
        }
      }
    }

    digitalWrite(colPins[c], HIGH);
  }
}

/* ============================================================
   MAIN LOOP
   ============================================================ */

void loop() {

  scanMatrix();

  // Lose computer detection if no activity for a while
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
  }

  // STATUS LED behavior (matches Board 2 philosophy)
  if (!computerDetected) {
    digitalWrite(LED_RIGHT, LOW);
  }
  else if (statusBlinkActive && millis() < statusBlinkUntil) {
    digitalWrite(LED_RIGHT, LOW);
  }
  else {
    digitalWrite(LED_RIGHT, HIGH);
    statusBlinkActive = false;
  }
}
