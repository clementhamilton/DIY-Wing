<<<<<<< HEAD
# 🎛️ Command Wing – DIY Lighting Control Surface

A **DIY lighting command wing** built around **two Teensy boards**, providing:

* HID **keyboard keys** for software shortcuts
* **MIDI CC** control for executors, faders, and encoders
* Addressable **RGBW LED feedback**
* Clean separation between **UI logic** and **I/O + LEDs**

Designed primarily for lighting software such as **Chamsys**, but adaptable to others.
=======
# 🎛️ Command Wing — DIY Lighting Control Surface

A **DIY lighting command wing** built around **two Teensy microcontrollers** and a **USB hub–based architecture**, providing:

* HID **keyboard keys** for software shortcuts
* **MIDI CC** control for faders and encoders
* Addressable **RGBW LED feedback**
* Robust power distribution and grounding
* Clear separation between **UI logic** and **I/O + LEDs**

Designed primarily for **ChamSys MagicQ**, but adaptable to other lighting software.
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

## 🧠 Architecture Overview

<<<<<<< HEAD
The system is split into **two microcontrollers**:

### 1️⃣ Main Board — *User Interface Controller*
=======
The system is split into **two microcontrollers**, both connected to the computer through a **USB 2.0 hub**.

---

### 1️⃣ Main Board — User Interface Controller
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

**Teensy 4.0**

Handles:

<<<<<<< HEAD
* 14 × 8 keyboard matrix (with diodes)
* HID keyboard output (USB)
* Execute key logic
* Long-press detection
* UART communication to MIDI board
* Status LEDs

USB connection:

* **USB HID Keyboard only**

---

### 2️⃣ MIDI Board — *I/O + LED Controller*
=======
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
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

**Teensy 4.1**

Handles:

<<<<<<< HEAD
* 10 faders (analog)
* 8 rotary encoders
* USB MIDI device
* Addressable SK6812 RGBW LED strip
* LED animations & fader visualization
* UART communication with Main Board

USB connection:
=======
* 10 analog **faders**
* 8 **rotary encoders** (with push)
* USB **MIDI device**
* Addressable **SK6812 RGBW LED strip**
* LED animations and fader visualization
* UART communication with Main Board
* Status LED

USB role:
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

* **USB MIDI only**

---

<<<<<<< HEAD
## 🔌 USB Connections (Important)

| Board                   | USB Type     | Connects To |
| ----------------------- | ------------ | ----------- |
| Main Board (Teensy 4.0) | **Keyboard** | Computer    |
| MIDI Board (Teensy 4.1) | **MIDI**     | Computer    |

👉 The boards **do not share USB roles**.
👉 MIDI and HID are intentionally split to avoid Teensy USB-type limitations.

---

## 🔄 Inter-Board Communication

The boards communicate via **UART (TTL serial)**:

* **Main → MIDI**: LED control, status requests
* **MIDI → Main**: Status confirmation (`"OK"`)

### UART Wiring

| Signal | Main Board | MIDI Board |
=======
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
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86
| ------ | ---------- | ---------- |
| TX     | Pin 1      | Pin 0      |
| RX     | Pin 0      | Pin 1      |
| GND    | GND        | GND        |

<<<<<<< HEAD
**Baud rate:** `115200`

---

## 🧩 Firmware Files

```
/MainB_2.4/
  └── MainB_2.4.ino

/MidiB_1.6/
  └── MidiB_1.6.ino
```
=======
* **Baud rate:** `115200`
* Common ground required (via hub star ground)
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

## 🔧 Flashing Instructions

### Requirements

* Arduino IDE **1.8.19**
* Teensyduino **1.59**
* macOS tested

---

### Flashing Main Board (Teensy 4.0)

<<<<<<< HEAD
1. Open `MainB_2.4.ino`
2. **Tools → Board**: `Teensy 4.0`
3. **Tools → USB Type**:

   ```
   Keyboard
   ```
4. Compile & upload

✔ This board presents itself as a **USB HID keyboard**
=======
* Board: **Teensy 4.0**
* USB Type: **Keyboard**
* Upload `MainB_X.X.ino`
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

### Flashing MIDI Board (Teensy 4.1)

<<<<<<< HEAD
1. Open `MidiB_1.6.ino`
2. **Tools → Board**: `Teensy 4.1`
3. **Tools → USB Type**:

   ```
   MIDI
   ```
4. Install required libraries:

   * `FastLED`
   * `Encoder`
5. Compile & upload

✔ This board presents itself as a **USB MIDI device**

---

## ⌨️ Keyboard Matrix (Main Board)
=======
* Board: **Teensy 4.1**
* USB Type: **MIDI**
* Required libraries:

  * `FastLED`
  * `Encoder`
* Upload `MidiB_X.X.ino`

---

## ⌨️ Keyboard Matrix — Main Board (Teensy 4.0)
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

### Matrix Size

* **14 columns**
* **8 rows**
* **112 keys max**

### Electrical

<<<<<<< HEAD
* 1N4148 diode per key
* Rows = `INPUT_PULLUP`
* Columns = driven LOW one at a time

### Pin Assignment (Main Board)

#### Columns (Right → Left physically)

```
Pins 2–15
```

#### Rows (Top → Bottom physically)

```
Pins 16–23
```

---

## ⌨️ HID Key Mapping (Main Board)

Only **columns 0–3** send HID keyboard events.
Columns **4–13** are execute keys (handled separately).

### HID Keymap (col,row → key)

```
(0,0) N        (1,0) A        (2,0) P
(0,1) E        (1,1) F        (2,1) H        (3,1) X
(0,2) S        (1,2) M        (2,2) B        (3,2) L
(0,3) R        (1,3) U        (2,3) L
(0,4) SHIFT                  (3,4) F6
(0,5) CTRL+F   (1,5) CTRL+L   (2,5) CTRL+G   (3,5) F7
(0,6) CTRL+B   (1,6) CTRL+C   (2,6) CTRL+P
(0,7) F3       (1,7) F2       (2,7) F1       (3,7) F5
```

Modifiers are handled explicitly in firmware (CTRL / SHIFT).
=======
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
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

## 🎚 Execute Keys (Main Board)

<<<<<<< HEAD
Execute keys are **physical keys** but send **MIDI CC** via logic:

* Columns **4–13**
* Rows **0, 6, 7**

### CC Mapping

| Physical Row | CC Range |
| ------------ | -------- |
| Row 6        | CC 1–10  |
| Row 7        | CC 11–20 |
| Row 0        | CC 21–30 |

Sent as:

* Press → `127`
* Release → `0`

---

## 🎚 MIDI Board — Faders

* **10 analog faders**
* CC **101–110**
* 7-bit resolution (0–127)

### Pin Assignment (Teensy 4.1)

```
A0–A9
```

---

## 🔁 MIDI Board — Encoders

* **8 rotary encoders**
* Relative CC output
* CC **111+**

Encoder acceleration can be added later.

---

## 💡 LED System (MIDI Board)

### Hardware

* SK6812 **RGBW**
* 84 LEDs
* Data pin: **Pin 20**
* Power from **USB-C PD port (5V)**

### Boot Behavior

* LEDs ON
* **50% brightness**
* Solid **blue**

---

### Computer Detection Logic

* If Main Board responds → **solid blue**
* If no response → **cyan chase animation**

#### Chase Details

* LED range: **21 → 76**
* Width: **5 LEDs**
* Full loop: **3 seconds**

---

### Fader → LED Mapping

| LEDs  | Fader        | Direction |
| ----- | ------------ | --------- |
| 1–10  | Fader 10 → 1 | Reverse   |
| 11–20 | Fader 1 → 10 | Normal    |

Color shifts:

```
Blue → Teal as fader increases
```

---

### LED On / Off (Long Press)

* Triggered by **Main Board long press**
* UART commands:

  * `"LED BRIGHT 0"` → LEDs OFF
  * `"LED BRIGHT DEFAULT"` → LEDs ON

---

## 🔴 Status LEDs (Main Board)

| LED       | Meaning       |
| --------- | ------------- |
| Right LED | MIDI board OK |
| Left LED  | UART activity |

---

## ⚠️ Known Constraints / Design Decisions

* Teensy **cannot** expose HID Keyboard + MIDI together reliably across OSes
* Solution: **split responsibilities across two boards**
* USB roles are fixed per board
* MIDI passthrough from Main Board is intentionally avoided

---

## 🚀 Future Extensions (Planned)

* Per-execute LED feedback
* Encoder acceleration curves
* EEPROM-stored brightness
* MIDI IN → LED sync
* Multiple HID layers
=======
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
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

## 🧪 Tested On

* macOS
<<<<<<< HEAD
* Arduino IDE 1.8.19
* Teensyduino 1.59
* Teensy 4.0 + 4.1
=======
* Teensy 4.0 + 4.1
* Arduino IDE 1.8.19
* Teensyduino 1.59
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86

---

## 📜 License

<<<<<<< HEAD
    Open for everyone to use
=======
Open hardware / open firmware
Free to use, modify, and build
>>>>>>> 29f5eb2531da2816ef830de06fbad533f68bef86
