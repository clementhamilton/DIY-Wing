# 🎛️ Command Wing — DIY Lighting Control Surface

A **DIY lighting command wing** built around **two Teensy microcontrollers** and a **USB hub–based architecture**, providing:

* HID **keyboard keys** for software shortcuts
* **Serial (ChamSys Rem)** control for playbacks, encoders, and faders
* Addressable **RGBW LED feedback**
* Robust power distribution and grounding
* Clear separation between **UI logic** and **lighting engine control**

Designed specifically for **ChamSys MagicQ**, using its **native serial remote protocol**.

---

## 🧠 Architecture Overview

The system is split into **two microcontrollers**, both connected to the computer through a **USB 2.0 hub**.

---

### 1️⃣ Main Board — User Interface Controller

**Teensy 4.0**

Handles:

* 14 × 8 **keyboard matrix** (with diodes)
* HID **USB keyboard** output
* Execute key scanning and state tracking
* Long-press detection
* UART communication to Serial board
* Status LED

USB role:

* **HID Keyboard only**

---

### 2️⃣ Serial Board — Lighting Control + LED Controller

**Teensy 4.1**

Handles:

* 10 analog **faders**
* 8 **rotary encoders** (with push)
* **Serial (ChamSys Rem)** communication to MagicQ
* Addressable **SK6812 RGBW LED strip**
* LED animations and fader visualisation
* UART communication with Main Board
* Status LED

USB role:

* **USB Serial only**

> ⚠️ This board no longer exposes USB MIDI.

---

## 🔌 USB & Power Architecture (Important)

All USB devices are connected through a **USB 2.0 hub**, which acts as the **ground reference (star point)**.

### USB Roles

| Device     | USB Role     | Connection               |
| ---------- | ------------ | ------------------------ |
| Teensy 4.0 | HID Keyboard | USB Hub                  |
| Teensy 4.1 | USB Serial   | USB Hub                  |
| USB Hub    | Upstream     | USB-C (data) to computer |

### USB-C Ports

* **USB-C (Data)** → Computer → USB Hub
* **USB-C PD (Power)** → 5V only → LED strip power

⚠️ Data and LED power are intentionally separated.

---

## 🔄 Inter-Board Communication (UART)

Boards communicate via **TTL UART** for EXEC button state.

| Signal | Teensy 4.0 | Teensy 4.1 |
| ------ | ---------- | ---------- |
| TX     | Pin 1      | Pin 0      |
| RX     | Pin 0      | Pin 1      |
| GND    | GND        | GND        |

* **Baud rate:** `115200`
* Common ground required (via hub star ground)

### UART Protocol (EXECs)

```
EXEC <n> 1   → EXEC pressed
EXEC <n> 0   → EXEC released
```

This explicit protocol supports **multiple EXECs held simultaneously**.

---

## 🔧 Flashing Instructions

### Requirements

* Arduino IDE **1.8.19**
* Teensyduino **1.59**
* macOS tested

---

### Flashing Main Board (Teensy 4.0)

* Board: **Teensy 4.0**
* USB Type: **Keyboard**
* Upload `MainB_v2_10.ino`

---

### Flashing Serial Board (Teensy 4.1)

* Board: **Teensy 4.1**
* USB Type: **Serial**
* Required libraries:

  * `FastLED`
  * `Encoder`
* Upload `SerialB_v3.ino`

---

## ⌨️ Keyboard Matrix — Main Board (Teensy 4.0)

### Matrix Size

* **14 columns**
* **8 rows**
* **112 keys max** - Not all keys of the matrix are populated

### Electrical

* 1× **1N4148 diode per key**
* Columns = `OUTPUT`
* Rows = `INPUT_PULLUP`

---

### Pin Assignment

#### Columns (14)

```
2, 3, 4, 5, 6, 7, 8,
9, 10, 11, 12, 14, 15, 16
```

#### Rows (8)

```
17, 18, 19, 20, 21, 22, 23, 24
```

⚠️ Pin **24** is a bottom pad of the Teensy.

---

## ▶️ Execute Keys — Main Board

* Columns **4–13**
* Rows **0, 6, 7**
* Sent via **UART**, not MIDI

| Row   | EXEC Range | MagicQ Action      |
| ----- | ---------- | ------------------ |
| Row 6 | 1–10       | Playback **Pause** |
| Row 7 | 11–20      | Playback **Go**    |
| Row 0 | 21–30      | Playback **Flash** |

Master GO, NEXT and PREV keys are not coded on either board yet.‼️

---

## 🎚 Faders — Serial Board (Teensy 4.1)

* **10 Bourns PTA slide potentiometers**
* Powered from **3.3 V**
* No resistors required

### Pin Assignment

| Fader | Teensy 4.1 Pin |
| ----- | -------------- |
| 1     | 14 (A0)        |
| 2     | 15 (A1)        |
| 3     | 16 (A2)        |
| 4     | 17 (A3)        |
| 5     | 18 (A4)        |
| 6     | 19 (A5)        |
| 7     | 20 (A6)        |
| 8     | 21 (A7)        |
| 9     | 22 (A8)        |
| 10    | 23 (A9)        |

Mapped in MagicQ as:

```
PB <n> LEVEL 0–100
```

---

## 🔁 Encoders — Serial Board

* 8 mechanical rotary encoders (PEC12R style)
* No 3.3 V required
* Use `INPUT_PULLUP`

### Per Encoder

* A → GPIO
* B → GPIO
* C → GND
* Push → GPIO
* Push other side → GND

### MagicQ Mapping

* Rotate → `ENC <n> + / -`
* Push → `ENC <n> PUSH / RELEASE`

---

## 💡 LED System — Serial Board

### Hardware

* **SK6812 RGBW**
* Powered from **USB-C PD 5V**
* **1000 µF bulk capacitor at LED input**
* Data resistor required

### Wiring

* **Data:** Teensy 4.1 **Pin 32** → 330 Ω → LED DIN
* **GND:** LED GND → hub star ground
* **5V:** Direct from PD board

---

### LED Behaviour

* Boot: solid blue
* Computer / MagicQ connected: solid blue
* No activity / timeout: cyan chase
* Brightness controlled in firmware

---

## 🔴 Status LEDs

| LED           | Pin             | Meaning              |
| ------------- | --------------- | -------------------- |
| Right (Main)  | 13 (Teensy 4.0) | UI board active      |
| Left (Serial) | 13 (Teensy 4.1) | MagicQ serial active |

Static on **correct teensy bootup**.
Blinking on user input indicates **data transmission**.
Blinking constantly on **teensy error**.

---

## 🔌 Power & Decoupling (Critical)

### Required Capacitors

* **100 nF + 100 µF**

  * At USB hub input
  * At VIN/GND on **each Teensy**
* **1000 µF**

  * At LED strip power input

### Grounding Rules

* USB Hub **GND = star point**
* LED ground joins system **once**
* No daisy-chaining through Teensys

---

## ⚠️ Design Constraints

* A single teensy cannot handle the **large keyboard matrix**, **ten faders** and **eight encoders**
* Solution: **two-board architecture**
* USB roles are fixed per board
* MagicQ control uses **native serial protocol**
* LED power isolated from USB data, one **USB-C** port for data and Teensy Power and one **USB-C PD** port for LED Power

---

## 🧪 Tested On

* macOS
* Teensy 4.0 + Teensy 4.1
* Arduino IDE 1.8.19
* Teensyduino 1.59
* MagicQ PC (Serial ChamSys Rem)

---

## 📜 License

Open hardware / open firmware
Free to use, modify, and build
