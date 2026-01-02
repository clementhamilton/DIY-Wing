// ============================================================
// MainB_v3
// Teensy — Keyboard + EXEC sender
//
// PURPOSE
// - Scan an 8×14 key matrix
// - Columns 0–3 send USB HID keyboard shortcuts
// - Columns 4–13 send EXEC commands to Board 2 over UART
// - One long-press toggles LED strip on Board 2
//
// EXEC UART PROTOCOL (v2.10)
// - EXEC <n> 1  → EXEC n pressed
// - EXEC <n> 0  → EXEC n released
//
// STATUS LED (LED_RIGHT)
// - OFF  : no computer detected
// - ON   : computer detected, idle
// - BLINK: OFF→ON when data is SENT
//
// NOTES
// - NO USB MIDI
// - NO direct LED strip control
// ============================================================

#include <Arduino.h>
#include <Keyboard.h>

/* ============================================================
   DEBUG SETUP
   ============================================================ */
#define DEBUG 1 //Set to 1 for debugging, 0 to disable debugging.

#if DEBUG
  #define DBG(x)  Serial.println(x)
  #define DBG2(x,y) do { Serial.print(x); Serial.println(y); } while(0)
#else
  #define DBG(x)
  #define DBG2(x,y)
#endif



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
  23, 22, 22, 21, 20, 19, 18, 17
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

#define DEBOUNCE_DELAY     10
#define LONG_PRESS_TIME   4000
#define UART_TIMEOUT      2000
#define STATUS_BLINK_TIME 40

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

bool isExecute(uint8_t r, uint8_t c) {
  return (c >= 4 && c <= 13) && (r == 0 || r == 6 || r == 7);
}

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

/* ============================================================
   SETUP
   ============================================================ */

void setup() {
  //Debug MainB boot OK
  Serial.begin(115200);
  DBG("MainB boot OK");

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

  if (k.type == KT_SHIFT) Keyboard.press(KEY_LEFT_SHIFT);
  else if (k.type == KT_CTRL_KEY) {
    Keyboard.press(KEY_LEFT_CTRL);
    Keyboard.press(k.key);
  }
  else Keyboard.press(k.key);

  signalActivity();
}

void releaseHID(uint8_t row, uint8_t col) {
  HidKey k = hidKeymap[row][col];
  if (k.type == KT_NONE) return;

  if (k.type == KT_SHIFT) Keyboard.release(KEY_LEFT_SHIFT);
  else if (k.type == KT_CTRL_KEY) {
    Keyboard.release(k.key);
    Keyboard.release(KEY_LEFT_CTRL);
  }
  else Keyboard.release(k.key);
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
          DBG2("Key change r,c = ", String(r) + "," + String(c)); //Debug Key Change
          keyState[r][c] = reading;

          // ---------- KEY PRESSED ----------
          if (reading) {
            pressTime[r][c] = millis();
            longPressFired[r][c] = false;

            if (isExecute(r, c)) {
              DBG2("UART SEND: ", msg); //Debug EXEC SENDS
              sendUART(
                String("EXEC ") +
                executeIndex(r, c) +
                " 1"
              );
            }
            else if (c < 4) {
              pressHID(r, c);
            }
          }

          // ---------- KEY RELEASED ----------
          else {
            if (isExecute(r, c)) {
              sendUART(
                String("EXEC ") +
                executeIndex(r, c) +
                " 0"
              );
            }
            else if (c < 4 && !longPressFired[r][c]) {
              releaseHID(r, c);
            }
          }
        }

        // ---------- LONG PRESS ----------
        if (reading && !longPressFired[r][c] &&
            millis() - pressTime[r][c] >= LONG_PRESS_TIME &&
            r == 2 && c == 2) {
              DBG("LONG PRESS: LED toggle"); // DEBUG Long Press: LED Toggle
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

  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
  }

  if (!computerDetected) digitalWrite(LED_RIGHT, LOW);
  else if (statusBlinkActive && millis() < statusBlinkUntil)
    digitalWrite(LED_RIGHT, LOW);
  else {
    digitalWrite(LED_RIGHT, HIGH);
    statusBlinkActive = false;
  }
}
