// C_MainB_v2_8 — Keyboard + EXEC sender
// Long press sends LED strip commands to Board 2
// NO USB MIDI, NO direct LED control

#include <Arduino.h>
#include <Keyboard.h>

/* ============================
   CONFIG
   ============================ */

#define ROWS 8
#define COLS 14

const uint8_t colPins[COLS] = {
  2,3,4,5,6,7,8,9,10,11,12,13,14,15
};

const uint8_t rowPins[ROWS] = {
  16,17,18,19,20,21,22,23
};

#define UART Serial1
#define UART_BAUD 115200

#define LED_RIGHT 24   // local indicator only (optional)

#define DEBOUNCE_DELAY 10
#define LONG_PRESS_TIME 4000

/* ============================
   HID KEYMAP (cols 0–3)
   ============================ */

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
  /* Row 0 */ { {KT_KEY, KEY_N}, {KT_KEY, KEY_A}, {KT_KEY, KEY_P}, {KT_NONE, 0} },
  /* Row 1 */ { {KT_KEY, KEY_E}, {KT_KEY, KEY_F}, {KT_KEY, KEY_H}, {KT_KEY, KEY_X} },
  /* Row 2 */ { {KT_KEY, KEY_S}, {KT_KEY, KEY_M}, {KT_KEY, KEY_B}, {KT_KEY, KEY_L} },
  /* Row 3 */ { {KT_KEY, KEY_R}, {KT_KEY, KEY_U}, {KT_KEY, KEY_L}, {KT_NONE, 0} },
  /* Row 4 */ { {KT_SHIFT, 0},   {KT_NONE, 0},   {KT_NONE, 0},   {KT_FKEY, KEY_F6} },
  /* Row 5 */ { {KT_CTRL_KEY, KEY_F}, {KT_CTRL_KEY, KEY_L}, {KT_CTRL_KEY, KEY_G}, {KT_FKEY, KEY_F7} },
  /* Row 6 */ { {KT_CTRL_KEY, KEY_B}, {KT_CTRL_KEY, KEY_C}, {KT_CTRL_KEY, KEY_P}, {KT_NONE, 0} },
  /* Row 7 */ { {KT_FKEY, KEY_F3}, {KT_FKEY, KEY_F2}, {KT_FKEY, KEY_F1}, {KT_FKEY, KEY_F5} }
};

/* ============================
   STATE
   ============================ */

bool keyState[ROWS][COLS] = {};
bool lastReading[ROWS][COLS] = {};
bool longPressFired[ROWS][COLS] = {};

unsigned long lastDebounce[ROWS][COLS] = {};
unsigned long pressTime[ROWS][COLS] = {};

bool ledsDimmed = false;   // logical state only

/* ============================
   EXECUTE KEYS
   ============================ */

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

/* ============================
   SETUP
   ============================ */

void setup() {

  Keyboard.begin();
  UART.begin(UART_BAUD);

  pinMode(LED_RIGHT, OUTPUT);
  digitalWrite(LED_RIGHT, LOW);

  for (uint8_t c=0;c<COLS;c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }
  for (uint8_t r=0;r<ROWS;r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }
}

/* ============================
   HID HELPERS
   ============================ */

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

/* ============================
   MATRIX SCAN
   ============================ */

void scanMatrix() {

  for (uint8_t c=0;c<COLS;c++) {
    digitalWrite(colPins[c], LOW);
    delayMicroseconds(5);

    for (uint8_t r=0;r<ROWS;r++) {

      bool reading = digitalRead(rowPins[r]) == LOW;

      if (reading != lastReading[r][c]) {
        lastDebounce[r][c] = millis();
        lastReading[r][c] = reading;
      }

      if (millis() - lastDebounce[r][c] > DEBOUNCE_DELAY) {

        if (reading != keyState[r][c]) {
          keyState[r][c] = reading;

          if (reading) {
            pressTime[r][c] = millis();
            longPressFired[r][c] = false;

            if (isExecute(r,c)) {
              UART.print("EXEC ");
              UART.println(executeIndex(r,c));
            } else if (c < 4) {
              pressHID(r, c);
            }
          } else {
            if (isExecute(r,c)) {
              UART.println("EXEC 0");
            } else if (c < 4 && !longPressFired[r][c]) {
              releaseHID(r, c);
            }
          }
        }

        // Long press → LED strip command to Board 2
        if (reading && !longPressFired[r][c] &&
            millis() - pressTime[r][c] >= LONG_PRESS_TIME &&
            r == 2 && c == 2) {

          ledsDimmed = !ledsDimmed;
          UART.println(ledsDimmed ? "LED OFF" : "LED ON");
          longPressFired[r][c] = true;
        }
      }
    }
    digitalWrite(colPins[c], HIGH);
  }
}

void loop() {
  scanMatrix();
}
