# 🎛️ Command Wing — DIY Lighting Control Surface

A **DIY lighting command wing** built around **two Teensy microcontrollers** and a **USB hub–based architecture**, providing:

* HID **keyboard keys** for software shortcuts
* **MIDI CC** control for faders and encoders
* Addressable **RGBW LED feedback**
* Robust power distribution and grounding
* Clear separation between **UI logic** and **I/O + LEDs**

Designed primarily for **ChamSys MagicQ**, but adaptable to other lighting software.

---

## 🧠 Architecture Overview

The system is split into **two microcontrollers**, both connected to the computer through a **USB 2.0 hub**.

---

### 1️⃣ Main Board — User Interface Controller

**Teensy 4.0**

Handles:

* 14 × 8 **keyboard matrix** (with diodes)
* HID **USB keyboard** output
* Execute key logic
* Long-press detection
* UART communication to MIDI board
* Status LED

USB role:

* **HID Keyboard only**

---

### 2️⃣ MIDI Board — I/O + LED Controller

**Teensy 4.1**

Handles:

* 10 analog **faders**
* 8 **rotary encoders** (with push)
* USB **MIDI device**
* Addressable **SK6812 RGBW LED strip**
* LED animations and fader visualization
* UART communication with Main Board
* Status LED

USB role:

* **USB MIDI only**

---

## 🔌 USB & Power Architecture (Important)

All USB devices are connected through a **USB 2.0 hub**, which acts as the **ground reference (star point)**.

### USB Roles

| Device     | USB Role     | Connection               |
| ---------- | ------------ | ------------------------ |
| Teensy 4.0 | HID Keyboard | USB Hub                  |
| Teensy 4.1 | USB MIDI     | USB Hub                  |
| USB Hub    | Upstream     | USB-C (data) to computer |

### USB-C Ports

* **USB-C (Data)** → Computer → USB Hub
* **USB-C PD (Power)** → 5V only → LED strip power

⚠️ Data and LED power are intentionally separated.

---

## 🔄 Inter-Board Communication (UART)

Boards communicate via **TTL UART**.

| Signal | Teensy 4.0 | Teensy 4.1 |
| ------ | ---------- | ---------- |
| TX     | Pin 1      | Pin 0      |
| RX     | Pin 0      | Pin 1      |
| GND    | GND        | GND        |

* **Baud rate:** `115200`
* Common ground required (via hub star ground)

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
* Upload `MainB_X.X.ino`

---

### Flashing MIDI Board (Teensy 4.1)

* Board: **Teensy 4.1**
* USB Type: **MIDI**
* Required libraries:

  * `FastLED`
  * `Encoder`
* Upload `MidiB_X.X.ino`

---

## ⌨️ Keyboard Matrix — Main Board (Teensy 4.0)

### Matrix Size

* **14 columns**
* **8 rows**
* **112 keys max**

### Electrical

* 1× **1N4148 diode per key**
* Rows = `OUTPUT`
* Columns = `INPUT_PULLUP`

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

⚠️ Pin **24** is a bottom pad.

---

## 🎚 Execute Keys (Main Board)

* Columns **4–13**
* Rows **0, 6, 7**
* Sent as **MIDI CC via logic**

| Row   | CC Range |
| ----- | -------- |
| Row 6 | CC 1–10  |
| Row 7 | CC 11–20 |
| Row 0 | CC 21–30 |

---

## 🎚 Faders — MIDI Board (Teensy 4.1)

* **10 Bourns PTA slide potentiometers**
* Powered from **3.3 V**
* No resistors required

### Pin Assignment

| Fader | Teensy 4.1 Pin |
| ----- | -------------- |
| 1     | 14             |
| 2     | 15             |
| 3     | 16             |
| 4     | 17             |
| 5     | 18             |
| 6     | 19             |
| 7     | 20             |
| 8     | 21             |
| 9     | 22             |
| 10    | 23             |

* Shared **3.3 V bus**
* Shared **GND bus**
* Individual wipers to pins

---

## 🔁 Encoders — MIDI Board

* 8 mechanical rotary encoders (PEC12R style)
* No 3.3 V required
* Use `INPUT_PULLUP`

### Per Encoder

* A → GPIO
* B → GPIO
* C → GND
* Push → GPIO
* Push other side → GND

---

## 💡 LED System — MIDI Board

### Hardware

* **SK6812 RGBW**
* Powered from **USB-C PD 5V**
* **1000 µF bulk capacitor at LED input**
* Data resistor optional

### Wiring

* **Data:** Teensy 4.1 **Pin 32** with a 330Ω Resistor
* **GND:** LED GND → hub star ground
* **5V:** Direct from PD board

---

### LED Boot State

* ON
* 50% brightness
* Solid blue

### Status Logic

* Main board responding → solid blue
* No response → cyan chase animation

---

## 🔴 Status LEDs

| LED   | Pin        | Meaning       |
| ----- | ---------- | ------------- |
| Right | 13 (Teensy 4.0)         | Keyboard board OK |
| Left | 13 (Teensy 4.1)         | MIDI board OK |

---

## 🔌 Power & Decoupling (Critical)

### Required Capacitors

* **100 nF + 100 µF**

  * At USB hub (IN)
  * At VIN/GND on **each Teensy**
* **1000 µF**

  * At LED strip power input

### Grounding Rules

* USB Hub **GND = star point**
* LED ground joins system **once**
* No daisy-chaining through Teensys

---

## ⚠️ Design Constraints

* Teensy cannot reliably expose **HID + MIDI** simultaneously
* Solution: **two-board architecture**
* USB roles are fixed
* LED power isolated from USB data

---

## 🧪 Tested On

* macOS
* Teensy 4.0 + 4.1
* Arduino IDE 1.8.19
* Teensyduino 1.59

---

## 📜 License

Open hardware / open firmware
Free to use, modify, and build
