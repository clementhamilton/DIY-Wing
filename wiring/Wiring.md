
# ✅ Teensy 4.0 — Wiring Table

### 📌 Role: **Buttons / Encoders / Matrix + UART to 4.1**

---

## 🔌 Power

| Teensy 4.0 Pin | Connects to                  | Notes                      |
| -------------- | ---------------------------- | -------------------------- |
| VIN            | USB hub 5 V                  | Add 100 nF + 100 µF to GND |
| GND            | Ground bus                   | Common system ground       |
| 3.3 V          | (optional) encoder reference | **Output only**            |
| VBAT           | —                            | Not used                   |
| Program        | Button                       | Leave accessible           |

---

## ⌨️ Button Matrix

### Columns (14)

| Column | Teensy Pin |
| ------ | ---------- |
| C1     | 2          |
| C2     | 3          |
| C3     | 4          |
| C4     | 5          |
| C5     | 6          |
| C6     | 7          |
| C7     | 8          |
| C8     | 9          |
| C9     | 10         |
| C10    | 11         |
| C11    | 12         |
| C12    | 14         |
| C13    | 15         |
| C14    | 16         |

---

### Rows (8)

| Row | Teensy Pin                              |
| --- | --------------------------------------- |
| R1  | 17                                      |
| R2  | 18                                      |
| R3  | 19                                      |
| R4  | 20                                      |
| R5  | 21                                      |
| R6  | 22                                      |
| R7  | 23                                      |
| R8  | 24 |
---
## Diodes (1x/switch)
* From spare pin on the switch to Row Bus

<img width="248" height="369" alt="Screenshot 2025-12-28 at 12 42 10" src="https://github.com/user-attachments/assets/54df6bb8-ed59-410b-90ba-e56d33af53f7" />

---

## 🔁 UART (to Teensy 4.1)

| Function | Teensy 4.0 Pin |
| -------- | -------------- |
| RX       | 0              |
| TX       | 1              |
| Baud     | 115200         |

---


## 💡 Status LED

| Teensy Pin | Wiring              |
| ---------- | ------------------- |
| 13         | → 330 Ω → LED → GND |

---

---

# ✅ Teensy 4.1 — Wiring Table

### 📌 Role: **MIDI / Faders / Encoders / LED strip + UART from 4.0**

---

## 🔌 Power

| Teensy 4.1 Pin | Connects to            | Notes                               |
| -------------- | ---------------------- | ----------------------------------- |
| VIN            | USB hub 5 V            | Add 100 nF + 100 µF to GND          |
| GND            | Ground bus             | **Common system ground**            |
| 3.3 V          | Faders / encoders Vref | **Output only – do NOT back-power** |
| VBAT           | —                      | Not used                            |
| Program        | Button                 | Leave accessible                    |

---

## 🔁 UART (from Teensy 4.0)

| Function | Teensy 4.1 Pin | Notes              |
| -------- | -------------- | ------------------ |
| RX       | 0              | Receives EXEC data |
| TX       | 1              | Unused             |
| Baud     | 115200         | Must match 4.0     |

---

## 🎚 Faders → MIDI CC 101–110

Each fader:

* One side → **3.3 V**
* Other side → **GND**
* Wiper → Teensy analog pin

| Fader | Teensy Pin | Analog |
| ----- | ---------- | ------ |
| F1    | 14         | A0     |
| F2    | 15         | A1     |
| F3    | 16         | A2     |
| F4    | 17         | A3     |
| F5    | 18         | A4     |
| F6    | 19         | A5     |
| F7    | 20         | A6     |
| F8    | 21         | A7     |
| F9    | 22         | A8     |
| F10   | 23         | A9     |

Recommended: **10 kΩ linear potentiometers**

---

## 🎛 Encoders (CW / CCW / PUSH)

### Wiring rules

* A & B → encoder phases
* PUSH → momentary switch to **GND**
* PUSH pins use `INPUT_PULLUP`

| Encoder | A (CW) | B (CCW) | PUSH |
| ------: | -----: | ------: | ---: |
|   Enc 1 |      2 |       3 |    4 |
|   Enc 2 |      5 |       6 |    7 |
|   Enc 3 |      8 |       9 |   10 |
|   Enc 4 |     11 |      12 |   24 |
|   Enc 5 |     25 |      26 |   27 |
|   Enc 6 |     28 |      29 |   30 |
|   Enc 7 |     33 |      34 |   35 |
|   Enc 8 |     36 |      37 |   38 |

Notes:

* No VCC required for mechanical encoders
* All encoder GND pins → ground bus
* Encoder push is debounced in software

---

## 🌈 LED Strip (SK6812 / WS2812)

| Signal | Teensy 4.1 Pin | Notes                        |
| ------ | -------------- | ---------------------------- |
| DATA   | **32** with 330Ω Resistor        | FastLED-safe pin             |
| +5 V   | External PSU   | **Do NOT power from Teensy** |
| GND    | Ground bus     | Must be common with Teensy   |


* 1000 µF capacitor across +5 V / GND at strip

---

## 💡 Status LED

| Teensy 4.1 Pin | Wiring                 |
| -------------- | ---------------------- |
| 13             | On-board LED (no wire) |

Behavior:

* OFF → no computer
* ON → computer detected
* Blink → MIDI message sent

---

## 🔌 USB (to Computer)

| Connection | Purpose       |
| ---------- | ------------- |
| USB        | MIDI over USB |

Appears as:

* **USB MIDI device**
* Optional USB Serial (unused)

---

## ✅ Pin Usage Summary

| Subsystem    | Pins                                             |
| ------------ | ------------------------------------------------ |
| UART         | 0–1                                              |
| Faders       | 14–23                                            |
| Encoders A/B | 2–3, 5–6, 8–9, 11–12, 25–26, 28–29, 33–34, 36–37 |
| Encoder PUSH | 4, 7, 10, 24, 27, 30, 35, 38                     |
| LED strip    | 32                                               |
| Status LED   | 13                                               |

---


---

### ✅ Adafruit USB-C Breakout Board - USB Hub

| Component            | 5V                          | Data−                       | Data+                       | GND                          |
| -------------------- | --------------------------- | --------------------------- | --------------------------- | ---------------------------- |
| **USB-C Breakout**   | 5V → Ribbon4 → USB Hub (IN) | D− → Ribbon4 → USB Hub (IN) | D+ → Ribbon4 → USB Hub (IN) | GND → Ribbon4 → USB Hub (IN) |
| **Ribbon4**          | 5V (pass-through)           | D− (pass-through)           | D+ (pass-through)           | GND (pass-through)           |
| **USB Hub (IN)**     | 5V input from USB-C         | D− from Ribbon4             | D+ from Ribbon4             | **Star GND point**           |
| **Capacitor 100 µF** | **+ leg → 5V**              | —                           | —                           | **− leg → GND**              |
| **Capacitor 100 nF** | Lead → 5V                   | —                           | —                           | Lead → GND                   |

---


## ✅ Teensy 4.0 — Micro-USB Device Path

| Component                  | 5V                                | Data−                             | Data+                             | GND                                |
| -------------------------- | --------------------------------- | --------------------------------- | --------------------------------- | ---------------------------------- |
| **USB Device1 (Hub Port)** | 5V → Micro USB Cable → Teensy 4.0 | D− → Micro USB Cable → Teensy 4.0 | D+ → Micro USB Cable → Teensy 4.0 | GND → Micro USB Cable → Teensy 4.0 |
| **Micro USB Cable**        | 5V (pass-through)                 | D− (pass-through)                 | D+ (pass-through)                 | GND (pass-through)                 |
| **Teensy 4.0 (Micro USB)** | 5V into VIN                       | USB D−                            | USB D+                            | GND                                |
| **Capacitor 100 µF**       | **+ Leg → 5V (VIN)**              | —                                 | —                                 | **− Leg → GND**                    |
| **Capacitor 100 nF**       | Lead → 5V (VIN)                   | —                                 | —                                 | Lead → GND                         |

---

## ✅ Teensy 4.1 — Micro-USB Device Path

| Component                  | 5V                                | Data−                             | Data+                             | GND                                |
| -------------------------- | --------------------------------- | --------------------------------- | --------------------------------- | ---------------------------------- |
| **USB Device2 (Hub Port)** | 5V → Micro USB Cable → Teensy 4.1 | D− → Micro USB Cable → Teensy 4.1 | D+ → Micro USB Cable → Teensy 4.1 | GND → Micro USB Cable → Teensy 4.1 |
| **Micro USB Cable**        | 5V (pass-through)                 | D− (pass-through)                 | D+ (pass-through)                 | GND (pass-through)                 |
| **Teensy 4.1 (Micro USB)** | 5V into VIN                       | USB D−                            | USB D+                            | GND                                |
| **Capacitor 100 µF**       | **+ Leg → 5V (VIN)**              | —                                 | —                                 | **− Leg → GND**                    |
| **Capacitor 100 nF**       | Lead → 5V (VIN)                   | —                                 | —                                 | Lead → GND                         |


---

## ✅ LED Power (USB-PD) — Wiring Table

| Component             | 5V                                 | Data−                          | Data+ | GND                          |
| --------------------- | ---------------------------------- | ------------------------------ | ----- | ---------------------------- |
| **USB-PD Board**      | 5V output → Thick Wire → LED Strip | —                              | —     | GND → Thick Wire → LED Strip |
| **Thick Wire**        | 5V (power rail)                    | —                              | —     | GND (power rail)             |
| **Capacitor 1000 µF** | **+ Leg → 5V**                     | —                              | —     | **− Leg → GND**              |
| **LED Strip**         | 5V input                           | LED Data ← Teensy 4.1 (Pin 32) | —     | GND input                    |

---

