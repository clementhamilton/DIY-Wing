/* ======================================================
   TEENSY 4.0 — 14x8 MATRIX CORE
   UART TX + STATUS LED
   ====================================================== */
#include <Arduino.h>
#include <Keyboard.h>


/* ================= COMNPUTER DETECTION ================= */
extern volatile uint8_t usb_configuration;
bool computerDetected = false;

#define STATUS_BOOT_BLINK_MS 120

elapsedMillis bootBlinkTimer;
bool bootBlinkState = false;

/* ================= PIN CONFIG ================= */

#define NUM_COLS 14
#define NUM_ROWS 8

// Columns 1–14
const uint8_t COL_PINS[NUM_COLS] = {
  2, 3, 4, 5,        // Col 1–4
  6, 7, 8, 9, 10,   // Col 5–9
  11, 12,           // Col 10–11
  14, 15, 16        // Col 12–14
};

// Rows 1–8
const uint8_t ROW_PINS[NUM_ROWS] = {
  23, 22, 21, 20,
  19, 18, 17, 24
};

// Status LED + UART
#define STATUS_LED_PIN 13
#define UART_TX_PIN    1   // Serial1 TX

/* ================= TIMING ================= */

#define DEBOUNCE_MS       5
#define STATUS_PULSE_MS  40

/* ================= DATA ================= */

bool lastKeyState[NUM_ROWS][NUM_COLS];
elapsedMillis debounceTimer[NUM_ROWS][NUM_COLS];

elapsedMillis statusTimer;
bool statusPulseActive = false;

/* ======================================================
   LOGICAL KEY ACTIONS
   ====================================================== */

enum ActionID {
  ACT_NONE = 0,

  ACT_P,
  ACT_A,
  ACT_N,
  ACT_H,
  ACT_F,
  ACT_O,
  ACT_L,
  ACT_X,
  ACT_B,
  ACT_M,
  ACT_S,
  ACT_I,
  ACT_U,
  ACT_R,

  ACT_SHIFT,
  ACT_CTRL_F,
  ACT_CTRL_I,
  ACT_CTRL_G,
  ACT_CTRL_P,
  ACT_CTRL_C,
  ACT_CTRL_B
};

/* ======================================================
   KEY GRID (COLS 1–4 ONLY)
   ====================================================== */

const ActionID keyGrid[NUM_ROWS][4] = {

  { ACT_N,      ACT_A,      ACT_P, ACT_NONE },
  { ACT_O,      ACT_F,      ACT_H, ACT_X },
  { ACT_S,      ACT_M,      ACT_B, ACT_L },
  { ACT_R,      ACT_U,      ACT_I, ACT_NONE },
  { ACT_SHIFT,  ACT_NONE,   ACT_NONE, ACT_NONE },
  { ACT_CTRL_F, ACT_CTRL_I, ACT_CTRL_G, ACT_NONE },
  { ACT_CTRL_B, ACT_CTRL_C, ACT_CTRL_P, ACT_NONE },
  { ACT_NONE,   ACT_NONE,   ACT_NONE, ACT_NONE }
};

bool shiftActive = false;

/* ======================================================
   LED SWITCH - HOLD DETECTION
   ====================================================== */
#define KEY_B_LONG_PRESS_MS 5000

unsigned long keyBPressTime = 0;
bool keyBLongPressFired = false;
bool keyBHeld = false;


/* ======================================================
   SETUP
   ====================================================== */

void setup() {

  // Status LED (ON by default)
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, HIGH);

  // Columns: OUTPUT, idle HIGH
  for (uint8_t c = 0; c < NUM_COLS; c++) {
    pinMode(COL_PINS[c], OUTPUT);
    digitalWrite(COL_PINS[c], HIGH);
  }

  // Rows: INPUT_PULLUP
  for (uint8_t r = 0; r < NUM_ROWS; r++) {
    pinMode(ROW_PINS[r], INPUT_PULLUP);
  }

  // UART TX
  Serial1.begin(115200);
}

/* ======================================================
   LOOP
   ====================================================== */

void loop() {
  scanMatrix();
  updateStatusLED();
  checkKeyBLongPress();
}

/* ======================================================
   MATRIX SCAN
   ====================================================== */

void scanMatrix() {

  for (uint8_t c = 0; c < NUM_COLS; c++) {

    // Activate column
    digitalWrite(COL_PINS[c], LOW);
    delayMicroseconds(3);

    for (uint8_t r = 0; r < NUM_ROWS; r++) {

      bool pressed = (digitalRead(ROW_PINS[r]) == LOW);

      if (pressed != lastKeyState[r][c]) {
        if (debounceTimer[r][c] > DEBOUNCE_MS) {
          debounceTimer[r][c] = 0;
          lastKeyState[r][c] = pressed;

          sendKeyEvent(r, c, pressed);
          pulseStatusLED();
        }
      }
    }

    // Deactivate column
    digitalWrite(COL_PINS[c], HIGH);
  }
}

int getExecNumber(uint8_t row, uint8_t col) {

  // Execs only live in columns 5–14
  if (col < 4 || col > 13) return -1;

  // Rows 5,6,7 only (0-based)
  if (row < 5 || row > 7) return -1;

  // Row → exec block
  // Row 7 → Exec 1–10
  // Row 6 → Exec 11–20
  // Row 5 → Exec 21–30
  int rowOffset = (7 - row) * 10;

  // Column offset (col 4 = first exec)
  int colOffset = col - 4;

  return rowOffset + colOffset + 1;
}

void checkKeyBLongPress() {

  if (keyBHeld &&
      !keyBLongPressFired &&
      millis() - keyBPressTime >= KEY_B_LONG_PRESS_MS) {

    Serial1.println("KEY_B_LONG_PRESS");
    keyBLongPressFired = true;
  }
}

/* ======================================================
  KEYBOARD AND UART
   ====================================================== */

void sendKeyEvent(uint8_t row, uint8_t col, bool pressed) {

  // ---- KEY GRID (COLS 1–4) ----
  if (col < 4) {
    ActionID action = keyGrid[row][col];
    if (action == ACT_NONE) return;

    // SHIFT tracking
    if (action == ACT_SHIFT) {
      shiftActive = pressed;
      Serial1.printf("SHIFT %d\n", pressed ? 1 : 0);
    }

    // KEY_B long press tracking
    if (action == ACT_B) {
      if (pressed) {
        keyBHeld = true;
        keyBPressTime = millis();
        keyBLongPressFired = false;
      } else {
        keyBHeld = false;
        if (!keyBLongPressFired) {
          sendHID(ACT_B, false);
        }
        return;
      }
    }
   
    // ----- X ONE-SHOT TRIGGER -----
    if (action == ACT_X && pressed) {
      Serial1.println("X");
    }

    sendHID(action, pressed);
    return;
  }

  // ---- EXEC BUTTONS (COLS 5–14) ----
  int exec = getExecNumber(row, col);
  if (exec < 0) return;

  Serial1.printf("EXEC %d %d\n", exec, pressed ? 1 : 0);
}

void sendHID(ActionID action, bool pressed) {

  if (!pressed) {
    Keyboard.releaseAll();
    return;
  }

  switch (action) {
    case ACT_P: Keyboard.press(KEY_P); break;
    case ACT_A: Keyboard.press(KEY_A); break;
    case ACT_N: Keyboard.press(KEY_N); break;
    case ACT_H: Keyboard.press(KEY_H); break;
    case ACT_F: Keyboard.press(KEY_F); break;
    case ACT_O: Keyboard.press(KEY_O); break;
    case ACT_L: Keyboard.press(KEY_L); break;
    case ACT_X: Keyboard.press(KEY_X); break;
    case ACT_B: Keyboard.press(KEY_B); break;
    case ACT_M: Keyboard.press(KEY_M); break;
    case ACT_S: Keyboard.press(KEY_S); break;
    case ACT_I: Keyboard.press(KEY_I); break;
    case ACT_U: Keyboard.press(KEY_U); break;
    case ACT_R: Keyboard.press(KEY_R); break;

    case ACT_SHIFT:
      Keyboard.press(KEY_LEFT_SHIFT);
      break;

    case ACT_CTRL_F:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_F);
      break;

    case ACT_CTRL_I:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_I);
      break;

    case ACT_CTRL_G:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_G);
      break;

    case ACT_CTRL_P:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_P);
      break;

    case ACT_CTRL_C:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_C);
      break;

    case ACT_CTRL_B:
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_B);
      break;

    default:
      break;
  }
}

/* ======================================================
   STATUS LED
   ====================================================== */

void pulseStatusLED() {
  digitalWrite(STATUS_LED_PIN, LOW);
  statusTimer = 0;
  statusPulseActive = true;
}

void updateStatusLED() {

  // ----- USB HOST DETECTION -----
  if (usb_configuration) {
    // USB enumerated
    if (!computerDetected) {
      computerDetected = true;
      digitalWrite(STATUS_LED_PIN, HIGH);
      bootBlinkState = false;
    }
  } else {
    // USB NOT enumerated (disconnect)
    if (computerDetected) {
      computerDetected = false;
      bootBlinkTimer = 0;
      bootBlinkState = false;
    }
  }

  // ----- NO COMPUTER: FAST BLINK -----
  if (!computerDetected) {
    if (bootBlinkTimer > STATUS_BOOT_BLINK_MS) {
      bootBlinkTimer = 0;
      bootBlinkState = !bootBlinkState;
      digitalWrite(STATUS_LED_PIN, bootBlinkState);
    }
    return;
  }

  // ----- COMPUTER CONNECTED: ACTIVITY PULSE -----
  if (statusPulseActive && statusTimer > STATUS_PULSE_MS) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    statusPulseActive = false;
  }
}