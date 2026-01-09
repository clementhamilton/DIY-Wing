#include <Encoder.h>
#include <Adafruit_NeoPixel.h>

/* ======================================================
   CONFIG
   ====================================================== */

#define NUM_FADERS    10
#define NUM_ENCODERS  8

#define STATUS_LED    13
#define LED_PIN       32
#define LED_COUNT     80

#define DEBUG_SERIAL  true

/* ======================================================
   LED SECTIONS
   ====================================================== */

#define LED_OUTER_START  1
#define LED_OUTER_END    56
#define LED_FADER_START  67
#define LED_FADER_END    76
#define IDX(human) ((human) - 1)

/* ======================================================
   SYSTEM STATE
   ====================================================== */

#define BOOT_DURATION_MS 3000

enum SystemState {
  STATE_BOOT,
  STATE_IDLE,
  STATE_MAIN
};

SystemState systemState = STATE_BOOT;
elapsedMillis bootTimer;

/* ======================================================
   STATUS LED
   ====================================================== */

#define STATUS_BLINK_BOOT_MS 120
#define STATUS_PULSE_MS     40

elapsedMillis statusTimer;
bool statusLEDState = true;
bool statusPulseActive = false;

/* ======================================================
   DATA
   ====================================================== */

uint16_t lastFaderValues[NUM_FADERS];
Encoder* encoders[NUM_ENCODERS];
long lastEncoderPos[NUM_ENCODERS];
bool lastEncoderBtnState[NUM_ENCODERS];

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRBW + NEO_KHZ800);

/* ======================================================
   PIN MAP
   ====================================================== */

const uint8_t faderPins[NUM_FADERS] = {
  14, 15, 16, 17, 18,
  19, 20, 21, 22, 23
};

struct EncoderPins {
  uint8_t a;
  uint8_t b;
  uint8_t btn;
};

EncoderPins encoderPins[NUM_ENCODERS] = {
  {36, 37, 38},
  {33, 34, 35},
  {28, 29, 30},
  {25, 26, 27},
  {11, 12, 24},
  { 8,  9, 10},
  { 5,  6,  7},
  { 2,  3,  4}
};

/* ======================================================
   FADER LED COLOURS
   ====================================================== */

const uint8_t defaultRGBW[NUM_FADERS][4] = {
  {  0, 180, 200, 40 },
  {150,  80, 200, 30 },
  {220, 140,  20, 40 },
  {200,  40,  80, 20 },
  { 40, 200, 140, 30 },
  { 20,  60, 200, 20 },
  {150,  80, 200, 30 },
  {220, 140,  20, 40 },
  {120, 220,  40, 20 },
  {  0, 180, 200, 40 }
};

#define FADER_MIN_BRIGHTNESS 0.05f
#define FADER_MAX_BRIGHTNESS 0.30f

uint32_t BLUE, CYAN;

/* ======================================================
   SETUP
   ====================================================== */

void setup() {
  if (DEBUG_SERIAL) Serial.begin(115200);

  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, HIGH);

  for (uint8_t i = 0; i < NUM_FADERS; i++) {
    pinMode(faderPins[i], INPUT);
    lastFaderValues[i] = 0;
  }

  for (uint8_t i = 0; i < NUM_ENCODERS; i++) {
    encoders[i] = new Encoder(encoderPins[i].a, encoderPins[i].b);
    pinMode(encoderPins[i].btn, INPUT_PULLUP);
    lastEncoderPos[i] = encoders[i]->read();
    lastEncoderBtnState[i] = false;
  }

  strip.begin();
  strip.clear();
  strip.show();

  BLUE = strip.Color(0, 0, 255, 0);
  CYAN = strip.Color(0, 255, 255, 0);
}

/* ======================================================
   LOOP
   ====================================================== */

void loop() {
  handleSystemState();
  updateStatusLED();

  if (systemState == STATE_MAIN) {
    readFaders();
    readEncoders();
  }
}

/* ======================================================
   STATUS LED CONTROL
   ====================================================== */

void updateStatusLED() {
  if (systemState == STATE_BOOT || systemState == STATE_IDLE) {
    if (statusTimer > STATUS_BLINK_BOOT_MS) {
      statusTimer = 0;
      statusLEDState = !statusLEDState;
      digitalWrite(STATUS_LED, statusLEDState);
    }
    return;
  }

  if (statusPulseActive && statusTimer > STATUS_PULSE_MS) {
    digitalWrite(STATUS_LED, HIGH);
    statusPulseActive = false;
  }
}

inline void pulseStatusLED() {
  digitalWrite(STATUS_LED, LOW);
  statusTimer = 0;
  statusPulseActive = true;
}
