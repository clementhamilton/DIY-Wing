// ============================================================
// SerialB_v1_9
// Teensy 4.1 — Board 2
//
// PURPOSE
// - Receive EXEC + ENCODER commands from Board 1 (UART)
// - Send ChamSys Rem ASCII commands to MagicQ (USB Serial)
//
// EXEC → PLAYBACK
// ENCODERS → PROGRAMMER PARAMETERS (A–E, X, Y)
//
// STATUS LED LEFT
// - OFF  : no computer detected
// - ON   : computer detected
// - BLINK: OFF→ON when SERIAL command is SENT
// ============================================================

#include <Arduino.h>

/* ============================================================
   CONFIGURATION
   ============================================================ */

// ---------- UART FROM BOARD 1 ----------
#define UART_PORT Serial1
#define UART_BAUD 115200

// ---------- SERIAL TO MAGICQ ----------
#define MAGICQ_SERIAL Serial
#define MAGICQ_BAUD   115200

// ---------- STATUS LED ----------
#define LED_LEFT 21

// ---------- TIMING ----------
#define UART_TIMEOUT        2000   // ms
#define STATUS_BLINK_TIME   40     // ms
#define ENCODER_RATE_LIMIT  5      // ms per encoder step

/* ============================================================
   STATE
   ============================================================ */

bool computerDetected = false;
unsigned long lastUARTTime = 0;

bool statusBlinkActive = false;
unsigned long statusBlinkUntil = 0;

// Last EXEC pressed (needed for FLASH release)
uint8_t activeExec = 0;

// Per-encoder rate limiting
unsigned long lastEncTime[8] = {0};

/* ============================================================
   ENCODER → PARAMETER MAP
   ============================================================ */

// Encoder index starts at 1
const char *encoderParam[] = {
  nullptr, // index 0 unused
  "A",
  "B",
  "C",
  "D",
  "E",
  "X",
  "Y"
};

/* ============================================================
   SETUP
   ============================================================ */

void setup() {

  pinMode(LED_LEFT, OUTPUT);
  digitalWrite(LED_LEFT, LOW);

  UART_PORT.begin(UART_BAUD);
  MAGICQ_SERIAL.begin(MAGICQ_BAUD);

  MAGICQ_SERIAL.println("# SerialB v1.9 + Encoders READY");
}

/* ============================================================
   MAGICQ SERIAL SEND HELPER
   ============================================================ */

void sendMagicQ(const String &cmd) {

  // ChamSys Rem expects ASCII with CR/LF
  MAGICQ_SERIAL.print(cmd);
  MAGICQ_SERIAL.print("\r\n");

  // Status LED activity
  computerDetected = true;
  lastUARTTime = millis();
  statusBlinkActive = true;
  statusBlinkUntil = millis() + STATUS_BLINK_TIME;
}

/* ============================================================
   EXEC HANDLING
   ============================================================ */

void handleExec(uint8_t execNum) {

  if (execNum >= 1 && execNum <= 30) {

    activeExec = execNum;

    if (execNum <= 10) {
      sendMagicQ("PB " + String(execNum) + " GO");
    }
    else if (execNum <= 20) {
      sendMagicQ("PB " + String(execNum - 10) + " PAUSE");
    }
    else {
      sendMagicQ("PB " + String(execNum - 20) + " FLASH");
    }
  }

  else if (execNum == 0 &&
           activeExec >= 21 &&
           activeExec <= 30) {

    sendMagicQ("PB " + String(activeExec - 20) + " RELEASE");
    activeExec = 0;
  }
}

/* ============================================================
   ENCODER HANDLING
   ============================================================ */

void handleEncoder(uint8_t enc, char dir) {

  // Valid encoders: 1–7
  if (enc < 1 || enc > 7) return;

  unsigned long now = millis();

  // Rate limiting
  if (now - lastEncTime[enc] < ENCODER_RATE_LIMIT) return;
  lastEncTime[enc] = now;

  const char *param = encoderParam[enc];

  // === MAGICQ PARAMETER NUDGE ===
  // If MagicQ prefers a different keyword,
  // THIS is the only line you change.
  if (dir == '+') {
    sendMagicQ(String("ENC ") + param + " +");
  }
  else if (dir == '-') {
    sendMagicQ(String("ENC ") + param + " -");
  }
}

/* ============================================================
   UART INPUT FROM BOARD 1
   ============================================================ */

void readUART() {

  static String buffer = "";

  while (UART_PORT.available()) {
    char c = UART_PORT.read();

    if (c == '\n' || c == '\r') {
      if (buffer.length()) {

        // EXEC command
        if (buffer.startsWith("EXEC ")) {
          uint8_t execNum = buffer.substring(5).toInt();
          handleExec(execNum);
        }

        // ENCODER command: "ENC <n> +"
        else if (buffer.startsWith("ENC ")) {
          uint8_t enc = buffer.substring(4, 5).toInt();
          char dir = buffer.charAt(buffer.length() - 1);
          handleEncoder(enc, dir);
        }

        buffer = "";
      }
    }
    else {
      buffer += c;
    }

    computerDetected = true;
    lastUARTTime = millis();
  }
}

/* ============================================================
   LOOP
   ============================================================ */

void loop() {

  readUART();

  // Computer timeout detection
  if (computerDetected && millis() - lastUARTTime > UART_TIMEOUT) {
    computerDetected = false;
  }

  // STATUS LED LEFT
  if (!computerDetected) {
    digitalWrite(LED_LEFT, LOW);
  }
  else if (statusBlinkActive && millis() < statusBlinkUntil) {
    digitalWrite(LED_LEFT, LOW);
  }
  else {
    digitalWrite(LED_LEFT, HIGH);
    statusBlinkActive = false;
  }
}
