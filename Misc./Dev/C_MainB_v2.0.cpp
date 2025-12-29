//C_MainB_v2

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

/* UART to MIDI board - Hardware Serial Port Configuration */
#define UART_RX 7
#define UART_TX 8
#define HARDWARE_SERIAL Serial1 // Teensy 4.0 uses Serial1 for pins 7/8

/* Status LEDs */
#define LED_RIGHT 24
#define LED_LEFT  25

#define NO_KEY 0
#define MIDI_CH 1   // MIDI Channel 1

/* Debounce Delay (milliseconds) */
const int DEBOUNCE_DELAY = 10;
const long MIDI_BAUD = 31250; // Standard MIDI Baud Rate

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
bool lastKeyState[ROWS][COLS] = {0}; // State from the previous scan
unsigned long lastDebounceTime = 0;

/* ============================
   EXECUTE CC CALCULATION
   ============================ */

bool isExecuteKey(uint8_t row, uint8_t col) {
  if (col < 4 || col > 13) {
    return false;
  }
  return (row == 0 || row == 6 || row == 7);
}

uint8_t executeCC(uint8_t row, uint8_t col) {
  uint8_t index = col - 4; // 0–9
  const uint8_t BASE_CC = 1;

  if (row == 7) {
    return BASE_CC + index; // CC 1–10
  } else if (row == 6) {
    return BASE_CC + 10 + index; // CC 11–20
  } else if (row == 0) {
    return BASE_CC + 20 + index; // CC 21–30
  }

  return 0;
}

/* ============================
   SETUP
   ============================ */

void setup() {

  usbMIDI.setProductString("Command Wing");

  // 1. Initialize MIDI UART (Hardware Serial) Input/Output
  // This enables the Teensy to receive MIDI data on pin 7 (RX)
  HARDWARE_SERIAL.begin(MIDI_BAUD);

  // 2. Initialize HID Interfaces
  Keyboard.begin();

  // 3. Initialize LEDs and Matrix Pins (as before)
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
   LOOP (Matrix Scan & Dispatch)
   ============================ */

void loop() {
  
  /* ----------------------
     1. USB-to-UART MIDI BRIDGE
     ---------------------- */
  // Read any incoming MIDI data on the UART port (Serial1) and forward it over USB MIDI.
  usbMIDI.read(HARDWARE_SERIAL);