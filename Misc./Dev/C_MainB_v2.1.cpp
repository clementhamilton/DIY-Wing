// C_MainB_v2_1

#include <Arduino.h>
#include <Keyboard.h>
#include <usbMIDI.h>

/* ============================
   CONFIG
   ============================ */

#define ROWS 8
#define COLS 14

const uint8_t colPins[COLS] = {
  2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};

const uint8_t rowPins[ROWS] = {
  16, 17, 18, 19, 20, 21, 22, 23
};

/* UART to MIDI board */
#define HARDWARE_SERIAL Serial2
#define UART_BAUD 115200

/* Status LEDs */
#define LED_RIGHT 24
#define LED_LEFT  25

#define MIDI_CH 1
#define NO_KEY 0

/* Timing */
#define DEBOUNCE_DELAY 10      // ms
#define LONG_PRESS_TIME 4000   // ms

/* ============================
   HID KEYMAP (cols 0–3 only)
   ============================ */

const uint16_t hidKeymap[ROWS][4] = {
  /* Row 0 */ { KEY_Q, KEY_W, KEY_E, KEY_R },
  /* Row 1 */ { KEY_A, KEY_S, KEY_D, KEY_F },
  /* Row 2 */ { KEY_Z, KEY_X, KEY_C, KEY_V },
  /* Row 3 */ { KEY_1, KEY_2, KEY_3, KEY_4 },
  /* Row 4 */ { KEY_5, KEY_6, KEY_7, KEY_8 },
  /* Row 5 */ { KEY_9, KEY_0, KEY_MINUS, KEY_EQUAL },
  /* Row 6 */ { KEY_LEFT_SHIFT, KEY_LEFT_CTRL, KEY_LEFT_ALT, KEY_SPACE },
  /* Row 7 */ { KEY_ESC, KEY_TAB, KEY_ENTER, KEY_BACKSPACE }
};

/* ============================
   STATE
   ============================ */

bool keyState[ROWS][COLS] = {0};
bool lastReading[ROWS][COLS] = {0};
bool longPressFired[ROWS][COLS] = {0};

unsigned long lastDebounceTime[ROWS][COLS] = {0};
unsigned long pressTime[ROWS][COLS] = {0};

bool ledsDimmed = false;

/* ============================
   EXECUTE CC LOGIC
   ============================ */

bool isExecuteKey(uint8_t row, uint8_t col) {
  return (col >= 4 && col <= 13) &&
         (row == 0 || row == 6 || row == 7);
}

uint8_t executeCC(uint8_t row, uint8_t col) {
  uint8_t index = col - 4;

  if (row == 6) return 1  + index;  // CC 1–10
  if (row == 7) return 11 + index;  // CC 11–20
  if (row == 0) return 21 + index;  // CC 21–30

  return 0;
}

/* ============================
   SETUP
   ============================ */

void setup() {

  usbMIDI.setProductString("Command Wing");

  Keyboard.begin();
  HARDWARE_SERIAL.begin(UART_BAUD);

  pinMode(LED_RIGHT, OUTPUT);
  pinMode(LED_LEFT, OUTPUT);
  digitalWrite(LED_RIGHT, HIGH);
  digitalWrite(LED_LEFT, LOW);

  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }

  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }
}

/* ============================
   MATRIX SCAN
   ============================ */

void scanMatrix() {

  for (uint8_t c = 0; c < COLS; c++) {

    digitalWrite(colPins[c], LOW);
    delayMicroseconds(5);

    for (uint8_t r = 0; r < ROWS; r++) {

      bool reading = (digitalRead(rowPins[r]) == LOW);

      if (reading != lastReading[r][c]) {
        lastDebounceTime[r][c] = millis();
        lastReading[r][c] = reading;
      }

      if ((millis() - lastDebounceTime[r][c]) > DEBOUNCE_DELAY) {

        if (reading != keyState[r][c]) {
          keyState[r][c] = reading;

          /* ---------- PRESS ---------- */
          if (reading) {
            pressTime[r][c] = millis();
            longPressFired[r][c] = false;

            if (isExecuteKey(r, c)) {
              usbMIDI.sendControlChange(executeCC(r, c), 127, MIDI_CH);
            } else if (c < 4) {
              Keyboard.press(hidKeymap[r][c]);
            }
          }

          /* ---------- RELEASE ---------- */
          else {
            if (isExecuteKey(r, c)) {
              usbMIDI.sendControlChange(executeCC(r, c), 0, MIDI_CH);
            } else if (c < 4 && !longPressFired[r][c]) {
              Keyboard.release(hidKeymap[r][c]);
            }
          }
        }

        /* ---------- LONG PRESS ---------- */
        if (reading && !longPressFired[r][c]) {
          if ((millis() - pressTime[r][c]) >= LONG_PRESS_TIME) {

            // Row 2, Col 2 (0-based)
            if (r == 2 && c == 2) {
              if (ledsDimmed) {
                HARDWARE_SERIAL.println("LED BRIGHT DEFAULT");
              } else {
                HARDWARE_SERIAL.println("LED BRIGHT 0");
              }
              ledsDimmed = !ledsDimmed;
            }

            longPressFired[r][c] = true;
          }
        }
      }
    }

    digitalWrite(colPins[c], HIGH);
  }
}

/* ============================
   LOOP
   ============================ */

void loop() {
  scanMatrix();

  // USB MIDI housekeeping
  while (usbMIDI.read()) {}
}
