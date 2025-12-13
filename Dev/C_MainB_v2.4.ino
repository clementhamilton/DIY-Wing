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
  { KEY_Q, KEY_W, KEY_E, KEY_R },
  { KEY_A, KEY_S, KEY_D, KEY_F },
  { KEY_Z, KEY_X, KEY_C, KEY_V },
  { KEY_1, KEY_2, KEY_3, KEY_4 },
  { KEY_5, KEY_6, KEY_7, KEY_8 },
  { KEY_9, KEY_0, KEY_MINUS, KEY_EQUAL },
  { KEY_LEFT_SHIFT, KEY_LEFT_CTRL, KEY_LEFT_ALT, KEY_SPACE },
  { KEY_ESC, KEY_TAB, KEY_ENTER, KEY_BACKSPACE }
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
              Keyboard.press(hidKeymap[r][c]);
            }
          } else {
            if (isExecute(r,c)) {
              UART.print("EXEC ");
              UART.println(0);
            } else if (c < 4 && !longPressFired[r][c]) {
              Keyboard.release(hidKeymap[r][c]);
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
