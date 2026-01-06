// ============================================================
// MainB – Key Matrix Diagnostic + Status LED
// ============================================================

#include <Arduino.h>

/* ================= CONFIG ================= */

#define ROWS 8
#define COLS 14

#define LED_STATUS 13   // Teensy onboard LED

// UPDATE TO MATCH YOUR REAL PINS
const uint8_t rowPins[ROWS] = {23, 22, 22, 21, 20, 19, 18, 17};
const uint8_t colPins[COLS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16};

#define DEBOUNCE_MS 5

/* ================= STATE ================= */

bool keyState[ROWS][COLS];
bool lastState[ROWS][COLS];
elapsedMillis debounceTimer[ROWS][COLS];

elapsedMillis heartbeatTimer;
elapsedMillis errorBlinkTimer;

bool anyKeyPressed = false;
bool matrixError = false;
bool ledState = false;

/* ================= SETUP ================= */

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000);

  pinMode(LED_STATUS, OUTPUT);
  digitalWrite(LED_STATUS, LOW);

  Serial.println();
  Serial.println("======================================");
  Serial.println(" MainB MATRIX + STATUS LED DIAGNOSTIC ");
  Serial.println("======================================");

  // Columns
  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], HIGH);
  }

  // Rows
  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(rowPins[r], INPUT_PULLUP);
  }

  memset(keyState, 0, sizeof(keyState));
  memset(lastState, 0, sizeof(lastState));
}

/* ================= LOOP ================= */

void loop() {
  anyKeyPressed = false;
  matrixError = false;

  for (uint8_t c = 0; c < COLS; c++) {

    digitalWrite(colPins[c], LOW);
    delayMicroseconds(3);

    uint8_t pressedInColumn = 0;

    for (uint8_t r = 0; r < ROWS; r++) {

      bool pressed = (digitalRead(rowPins[r]) == LOW);
      if (pressed) pressedInColumn++;

      if (pressed != lastState[r][c]) {
        debounceTimer[r][c] = 0;
        lastState[r][c] = pressed;
      }

      if (debounceTimer[r][c] > DEBOUNCE_MS) {
        if (pressed != keyState[r][c]) {
          keyState[r][c] = pressed;
          handleKeyEvent(r, c, pressed);
        }
      }

      if (keyState[r][c]) {
        anyKeyPressed = true;
      }
    }

    if (pressedInColumn > 1) {
      matrixError = true;
    }

    digitalWrite(colPins[c], HIGH);
  }

  updateStatusLED();
}

/* ================= KEY EVENT ================= */

void handleKeyEvent(uint8_t row, uint8_t col, bool pressed) {
  uint16_t keyIndex = row * COLS + col;

  Serial.print("Key ");
  Serial.print(keyIndex);
  Serial.print("  [R");
  Serial.print(row);
  Serial.print(" C");
  Serial.print(col);
  Serial.print("]  ");

  if (col < 4) Serial.print("KEYBOARD  ");
  else         Serial.print("EXEC       ");

  Serial.println(pressed ? "PRESSED" : "RELEASED");
}

/* ================= STATUS LED ================= */

void updateStatusLED() {

  // 🔴 Error: fast blink
  if (matrixError) {
    if (errorBlinkTimer > 100) {
      errorBlinkTimer = 0;
      ledState = !ledState;
      digitalWrite(LED_STATUS, ledState);
    }
    return;
  }

  // 🔵 Key pressed: solid ON
  if (anyKeyPressed) {
    digitalWrite(LED_STATUS, HIGH);
    return;
  }

  // 🟢 Idle: heartbeat blink
  if (heartbeatTimer > 500) {
    heartbeatTimer = 0;
    ledState = !ledState;
    digitalWrite(LED_STATUS, ledState);
  }
}