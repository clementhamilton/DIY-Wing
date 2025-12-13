## 🧠 Main Board — Teensy 4.0

**Role:**

* Keyboard matrix (HID Keyboard)
* Execute keys → forwarded to MIDI board via UART
* Status LEDs
* Long-press LED control command

### USB Type

* **Keyboard**
  (Main board does **not** expose USB MIDI)

---

### 🔢 Keyboard Matrix

**Columns** (right → left physically, but indexed 0–13 in code):

```
Pins:  2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
Index: 0  1  2  3  4  5  6  7   8   9   10   11   12   13
```

**Rows** (top → bottom physically, indexed 0–7):

```
Pins:  16, 17, 18, 19, 20, 21, 22, 23
Index: 0   1   2   3   4   5   6   7
```

**Electrical setup**

* Columns → `OUTPUT`, driven LOW one at a time
* Rows → `INPUT_PULLUP`
* **1N4148 diode per key**, oriented **row → column**

---

### 🔁 UART (Main ↔ MIDI board)

```
Teensy 4.0  →  Teensy 4.1
Pin 1 (TX)  →  Pin 0 (RX)
Pin 0 (RX)  ←  Pin 1 (TX)
GND         ↔  GND
```

* Port: **Serial1**
* Baud: **115200**
* Used for:

  * LED brightness ON/OFF
  * Status / heartbeat
  * Execute key forwarding

---

### 💡 Status LEDs

```
Pin 24 → LED_RIGHT  (MIDI board OK)
Pin 25 → LED_LEFT   (UART activity)
```

* Each LED **must** have a series resistor (330–1kΩ)

---

## 🎛 MIDI Board — Teensy 4.1

**Role:**

* USB MIDI device (to computer)
* Faders + encoders → MIDI CC
* SK6812 RGBW LED strip control
* LED animations & feedback

### USB Type

* **Serial + MIDI**

---

### 🔁 UART (MIDI ↔ Main board)

```
Teensy 4.1  →  Teensy 4.0
Pin 0 (RX)  ←  Pin 1 (TX)
Pin 1 (TX)  →  Pin 0 (RX)
GND         ↔  GND
```

* Port: **Serial1**
* Baud: **115200**

---

### 🎚 Faders (10× analog)

```
A0  → Fader 1  → CC 101
A1  → Fader 2  → CC 102
A2  → Fader 3  → CC 103
A3  → Fader 4  → CC 104
A4  → Fader 5  → CC 105
A5  → Fader 6  → CC 106
A6  → Fader 7  → CC 107
A7  → Fader 8  → CC 108
A8  → Fader 9  → CC 109
A9  → Fader 10 → CC 110
```

* 10k linear faders
* Ends → 3.3V & GND
* Wiper → analog pin

---

### 🔄 Encoders (PEC12R, 8×)

```
Enc 1: Pins  2,  3 → CC 111
Enc 2: Pins  4,  5 → CC 112
Enc 3: Pins  6,  7 → CC 113
Enc 4: Pins  8,  9 → CC 114
Enc 5: Pins 10, 11 → CC 115
Enc 6: Pins 12, 13 → CC 116
Enc 7: Pins 14, 15 → CC 117
Enc 8: Pins 16, 17 → CC 118
```

* Uses `Encoder` library
* Relative CC (1 / 127)

---

### 🌈 LED Strip (SK6812 RGBW)

```
Data → Pin 20
5V   → External PD supply
GND  → Common ground
```

* Data line:

  * 330Ω series resistor recommended
  * 5 cm run → **no level shifter required**
* LEDs:

  * Total: **84**
  * LEDs 1–20 → fader visualisation
  * LEDs 21–76 → chase / status
* Brightness:

  * Default: **50%**
  * Controlled via UART from main board

---

## 🔌 Grounding (Important)

* All grounds must be common:

  * Teensy 4.0 GND
  * Teensy 4.1 GND
  * LED strip GND
  * Power supply GND
