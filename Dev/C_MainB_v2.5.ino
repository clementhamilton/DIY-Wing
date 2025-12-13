// C_MainB_v2_4 — Keyboard + UART proxy (NO USB MIDI)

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

#define LED_RIGHT 24
#define LED_LEFT  25

#define DEBOUNCE_DELAY 10
#define LONG_PRESS_TIME 4000

/* ============================
   HID KEYMAP (cols 0–3)
   ============================ */


const uint16_t hidKeymap[ROWS][4] = {

  /* Row 0 */ { KEY_N, KEY_A, KEY_P, NO_KEY },
  /* Row 1 */ { KEY_E, KEY_F, KEY_H, KEY_X },
  /* Row 2 */ { KEY_S, KEY_M, KEY_B, KEY_L },
  /* Row 3 */ { KEY_R, KEY_U, KEY_L, NO_KEY },
  /* Row 4 */ { KEY_LEFT_SHIFT, NO_KEY, NO_KEY, KEY_F6 },
  /* Row 5 */ { NO_KEY, NO_KEY, NO_KEY, KEY_F7 },
  /* Row 6 */ { NO_KEY, NO_KEY, NO_KEY, NO_KEY },
  /* Row 7 */ { KEY_F3, KEY_F2, KEY_F1, KEY_F5 }
};


/* ============================
   STATE
   ============================ */

bool keyState[ROWS][COLS] = {};
bool lastReading[ROWS][COLS] = {};
bool longPressFired[ROWS][COLS] = {};

unsigned long lastDebounce[ROWS][COLS] = {};
unsigned long pressTime[ROWS][COLS] = {};

bool ledsDimmed = false;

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
  pinMode(LED_LEFT, OUTPUT);

  for (uint8_t c=0;c<COLS;c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }
  for (uint8_t r=0;r<ROWS;r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }
}


/* ============================
   Control Key Combo
   ============================ */

void pressHID(uint8_t row, uint8_t col) {

  // Ctrl + combos
  if (row == 5 && col == 0) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_F); return; }
  if (row == 5 && col == 1) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_L); return; }
  if (row == 5 && col == 2) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_G); return; }

  if (row == 6 && col == 0) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_B); return; }
  if (row == 6 && col == 1) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_C); return; }
  if (row == 6 && col == 2) { Keyboard.press(KEY_LEFT_CTRL); Keyboard.press(KEY_P); return; }

  // Normal single key
  uint16_t key = hidKeymap[row][col];
  if (key != NO_KEY) {
    Keyboard.press(key);
  }
}

void releaseHID(uint8_t row, uint8_t col) {
  Keyboard.releaseAll();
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
              UART.print("EXEC ");
              UART.println(0);
            } else if (c < 4 && !longPressFired[r][c]) {
              releaseHID(r, c);
            }
          }
        }

        if (reading && !longPressFired[r][c] &&
            millis() - pressTime[r][c] >= LONG_PRESS_TIME &&
            r == 2 && c == 2) {

          UART.println(ledsDimmed ? "LED ON" : "LED OFF");
          ledsDimmed = !ledsDimmed;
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
