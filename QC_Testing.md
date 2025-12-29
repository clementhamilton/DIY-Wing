# ✅ DIY Command Wing — QC / Testing Exam

> **Rule:**
> Do NOT skip steps.
> If one step fails, fix it before continuing.

---

## 🧪 PHASE 0 — Visual & Mechanical Inspection (NO POWER)

### 0.1 Solder Quality

* ⬜ No cold joints
* ⬜ No solder bridges
* ⬜ Bottom pad **pin 24** wire strain-relieved
* ⬜ Diode stripes all face **row bus**
* ⬜ LED strip data resistor present (≈330 Ω)

### 0.2 Orientation Check

* ⬜ Electrolytic caps: stripe → GND
* ⬜ LED strip arrow points **away from Teensy**
* ⬜ USB-C breakouts oriented correctly
* ⬜ No reversed connectors

---

## 🔌 PHASE 1 — Power & Ground Integrity (NO USB DATA)

### 1.1 Continuity (Multimeter, Power OFF)

* ⬜ All GND points are continuous
* ⬜ 3.3 V bus NOT shorted to GND
* ⬜ 5 V bus NOT shorted to GND
* ⬜ LED +5 V isolated from USB +5 V (except at star GND)

### 1.2 Capacitor Presence

* ⬜ 100 nF + 100 µF at USB Hub IN
* ⬜ 100 nF + 100 µF at Teensy 4.0 VIN
* ⬜ 100 nF + 100 µF at Teensy 4.1 VIN
* ⬜ 1000 µF at LED strip input

---

## 🔌 PHASE 2 — USB Enumeration (NO LED POWER)

### 2.1 Hub Only

* ⬜ Plug USB-C (data) into computer
* ⬜ Hub enumerates correctly
* ⬜ No overheating

### 2.2 Teensy 4.0

* ⬜ Appears as **USB Keyboard**
* ⬜ Program button resets device
* ⬜ No random disconnects

### 2.3 Teensy 4.1

* ⬜ Appears as **USB MIDI device**
* ⬜ Program button resets device
* ⬜ No USB errors

---

## 🔁 PHASE 3 — UART Link Test

### 3.1 Electrical

* ⬜ Teensy 4.0 TX → Teensy 4.1 RX
* ⬜ Teensy 4.0 RX → Teensy 4.1 TX
* ⬜ Common GND confirmed

### 3.2 Firmware Test

* ⬜ Teensy 4.1 detects Teensy 4.0 presence
* ⬜ Status LED logic responds to UART messages

---

## 💡 PHASE 4 — Status LEDs (Main Board)

### 4.1 Boot State

* ⬜ LED_RIGHT off at reset
* ⬜ LED_RIGHT turns ON when system ready

### 4.2 Error State

* ⬜ LED_RIGHT indicates UART failure correctly
* ⬜ LED does NOT flicker randomly

---

## ⌨️ PHASE 5 — Matrix & Diodes (Main Board)

### 5.1 Idle State

* ⬜ All rows read HIGH with no keys pressed
* ⬜ No phantom key presses

### 5.2 Single Key Test

* ⬜ Press key (0,0) → only that key registers
* ⬜ Repeat for corners & center

### 5.3 Ghosting Test

* ⬜ Press 3 keys in rectangle → NO ghost key
* ⬜ Confirms diode orientation correct

---

## 🎛️ PHASE 6 — Execute Keys Logic

### 6.1 HID Output

* ⬜ Each execute key sends correct HID keystroke
* ⬜ No duplicate presses
* ⬜ Long-press logic behaves correctly

### 6.2 MIDI Mapping (if applicable)

* ⬜ Rows map to expected CC ranges
* ⬜ Values stable and repeatable

---

## 🎚️ PHASE 7 — Faders (Teensy 4.1)

### 7.1 Electrical

* ⬜ Powered from **3.3 V**, not 5 V
* ⬜ Shared 3.3 V & GND buses confirmed

### 7.2 Signal Test

* ⬜ Each fader reaches full 0–max range
* ⬜ No jitter at rest
* ⬜ No cross-talk between faders

---

## 🔁 PHASE 8 — Encoders

### 8.1 Rotation

* ⬜ CW increments
* ⬜ CCW decrements
* ⬜ No skipping

### 8.2 Push Switch

* ⬜ Press registers once
* ⬜ Release registers once
* ⬜ No bounce issues

---

## 🌈 PHASE 9 — LED Strip (USB-PD POWER)

### 9.1 Power-Up

* ⬜ Connect USB-C PD
* ⬜ LED strip powers without flicker
* ⬜ No excessive heat

### 9.2 Data Test

* ⬜ Boot animation correct
* ⬜ Colors stable
* ⬜ No random LEDs

### 9.3 Stress Test

* ⬜ Full white @ 100%
* ⬜ No USB dropouts
* ⬜ No Teensy resets

---

## 🧨 PHASE 10 — Full System Stress Test

### 10.1 Simultaneous Load

* ⬜ Move all faders
* ⬜ Spin encoders
* ⬜ Press keys
* ⬜ LEDs animating

### 10.2 Stability

* ⬜ No USB disconnects
* ⬜ No missed events
* ⬜ No resets

---

## ✅ FINAL ACCEPTANCE CRITERIA

System **PASSES QC** if:

* ⬜ All phases completed
* ⬜ No intermittent behavior
* ⬜ No unexplained noise
* ⬜ Behavior matches README exactly
