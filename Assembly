# 1️⃣ Pinout Confirmation

## ✅ Main Board — Teensy 4.0 (Keyboard + Execute Keys)

### USB configuration

* **USB Type:** `Keyboard`
* Purpose:

  * HID keyboard keys
  * No USB MIDI
  * Forwards execute key presses to MIDI board over UART

---

### Matrix (14 columns × 8 rows)

> **Columns run right → left**
> **Rows run top → bottom**

#### Columns

| Column | Teensy Pin |
| -----: | ---------- |
|     C0 | 2          |
|     C1 | 3          |
|     C2 | 4          |
|     C3 | 5          |
|     C4 | 6          |
|     C5 | 7          |
|     C6 | 8          |
|     C7 | 9          |
|     C8 | 10         |
|     C9 | 11         |
|    C10 | 12         |
|    C11 | 13         |
|    C12 | 14         |
|    C13 | 15         |

* Configured as **OUTPUT**
* Driven **LOW one at a time**

#### Rows

| Row | Teensy Pin |
| --: | ---------- |
|  R0 | 16         |
|  R1 | 17         |
|  R2 | 18         |
|  R3 | 19         |
|  R4 | 20         |
|  R5 | 21         |
|  R6 | 22         |
|  R7 | 23         |

* Configured as **INPUT_PULLUP**
* **1N4148 diode per key** (row → column direction)

---

### UART to MIDI Board

| Signal | Teensy 4.0 Pin |
| ------ | -------------- |
| TX     | 1              |
| RX     | 0              |
| GND    | GND            |

* `Serial1`
* **115200 baud**
* Logic level: **3.3 V**

---

### Status LEDs

| LED       | Teensy Pin | Notes         |
| --------- | ---------- | ------------- |
| LED_RIGHT | 24         | MIDI board OK |
| LED_LEFT  | 25         | UART activity |

➡ Each LED **must have a series resistor** (330–1kΩ).

---

## ✅ MIDI Board — Teensy 4.1 (MIDI + LEDs + Faders + Encoders)

### USB configuration

* **USB Type:** `Serial + MIDI`
* Purpose:

  * USB MIDI device (“Command Wing”)
  * Receives UART commands from Main board
  * Drives LED strip

---

### UART from Main Board

| Signal | Teensy 4.1 Pin |
| ------ | -------------- |
| RX     | 0              |
| TX     | 1              |
| GND    | GND            |

* `Serial1`
* **115200 baud**

---

### LED Strip (SK6812 RGBW)

| Function | Teensy Pin         |
| -------- | ------------------ |
| DATA     | 20                 |
| +5V      | External PD supply |
| GND      | Common ground      |

* **330Ω resistor** in series with DATA
* Ground must be shared with Teensy
* Strip length: **84 LEDs**

---

### Faders (10× analog)

| Fader | Teensy Pin |
| ----- | ---------- |
| F1    | A0         |
| F2    | A1         |
| F3    | A2         |
| F4    | A3         |
| F5    | A4         |
| F6    | A5         |
| F7    | A6         |
| F8    | A7         |
| F9    | A8         |
| F10   | A9         |

* 10k linear faders
* Ends to **3.3V + GND**
* Wiper to analog pin

---

### Encoders (PEC12R, 8×)

| Encoder | A  | B  |
| ------- | -- | -- |
| E1      | 2  | 3  |
| E2      | 4  | 5  |
| E3      | 6  | 7  |
| E4      | 8  | 9  |
| E5      | 10 | 11 |
| E6      | 12 | 13 |
| E7      | 14 | 15 |
| E8      | 16 | 17 |

* No pull-ups needed (Encoder library handles it)
* Optional push buttons not used

---

# 2️⃣ Assembly / Wiring Instructions (Concise)

## Step 1 — Main Board (Teensy 4.0)

1. Solder Teensy 4.0
2. Wire **14 column lines** to pins `2–15`
3. Wire **8 row lines** to pins `16–23`
4. Add **1N4148 diode per key**

   * **Anode → row**
   * **Cathode → column**
5. Wire status LEDs:

   * Anode → pin `24` / `25`
   * Cathode → resistor → GND
6. Wire UART:

   * Pin `1` → MIDI board pin `0`
   * Pin `0` → MIDI board pin `1`
   * GND → GND
7. Connect USB-C (data + power) to computer

---

## Step 2 — MIDI Board (Teensy 4.1)

1. Solder Teensy 4.1
2. Wire UART from Main board (pins `0/1`)
3. Wire LED strip:

   * Pin `20` → **330Ω** → LED DIN
   * LED +5V → PD power
   * LED GND → common ground
4. Wire faders:

   * One side → 3.3V
   * Other side → GND
   * Wiper → A0–A9
5. Wire encoders:

   * A/B pins to defined GPIOs
6. Connect USB-C to computer (for MIDI)

---

## Step 3 — Flashing Firmware

### Main Board

* Board: **Teensy 4.0**
* USB Type: **Keyboard**
* Flash: `MainB_2.4.ino`

### MIDI Board

* Board: **Teensy 4.1**
* USB Type: **Serial + MIDI**
* Flash: `MidiB_1.6.ino`

---

# 3️⃣ Operational Overview (Short)

* Main board:

  * Scans keys
  * Sends HID keyboard
  * Sends execute presses over UART
* MIDI board:

  * Outputs all MIDI (CCs, encoders, faders)
  * Drives LEDs
* Either board alone can power up safely
* LEDs react even without a computer connected
