# 🛠️ Soldering TO-DO List

---

## 🔲 Command Plate
- [ ] Wire 4 columns
- [ ] Install matrix diodes (correct orientation)
- [ ] Wire 8 rows
- [ ] Continuity test rows and columns
- [ ] Verify no column-to-column shorts

---

## 🔲 X21 Plate
- [ ] Wire 10 column wires
- [ ] Install 10 matrix diodes
- [ ] Create row bus
- [ ] Continuity test row bus
- [ ] Verify diode direction

---

## 🔲 X1–11 Plate
- [ ] Wire 10 column wires
- [ ] Install 20 matrix diodes
- [ ] Create row bus 1
- [ ] Create row bus 2
- [ ] Continuity test both row buses

---

## 🎚️ Fader Plate
- [ ] Create GND bus
- [ ] Create 3.3V bus
- [ ] Wire fader data lines
- [ ] Continuity test each fader
- [ ] Verify smooth resistance sweep

---

## 🎛️ Encoder Plate
- [ ] Create GND bus
- [ ] Wire push button data ×8
- [ ] Wire rotary data A/B ×8 encoders
- [ ] Continuity test all encoder pins
- [ ] Verify no shorts between A/B channels

---

## 💡 Lighting
- [ ] Install 330Ω resistors ×3 (status LEDs)
- [ ] Connect LED anode to Teensy 4.0
- [ ] Connect LED anode to Teensy 4.1
- [ ] Connect LED cathode to encoder GND bus
- [ ] Install 330Ω resistor on LED data line
- [ ] Wire LED data
- [ ] Wire LED ground
- [ ] Wire LED 5V
- [ ] Power test LEDs at low brightness

---

## 🔌 Power & Data
### USB-C (Adafruit Breakout)
- [ ] GND
- [ ] VBUS
- [ ] Data−
- [ ] Data+

### USB-C PD
- [ ] GND
- [ ] VBUS

### USB Hub
- [ ] Connect Teensy 4.0
- [ ] Connect Teensy 4.1
- [ ] Connect GND to USB-C PD GND

---

## 🧠 Main Board — Teensy 4.0
- [ ] Install capacitor(s) 100nF–1000µF
- [ ] UART 1 → SerialB [0]
- [ ] Status LED on pin 13 + resistor

### Columns
- [ ] Pin 2  → Column 1
- [ ] Pin 3  → Column 2
- [ ] Pin 4  → Column 3
- [ ] Pin 5  → Column 4
- [ ] Pin 6  → Column X10
- [ ] Pin 7  → Column X09
- [ ] Pin 8  → Column X08
- [ ] Pin 9  → Column X07
- [ ] Pin 10 → Column X06
- [ ] Pin 11 → Column X05
- [ ] Pin 12 → Column X04
- [ ] Pin 14 → Column X03
- [ ] Pin 15 → Column X02
- [ ] Pin 16 → Column X01

### Rows
- [ ] Pin 17 → Row 2 Bottom (X11)
- [ ] Pin 18 → Row 3 Bottom
- [ ] Pin 19 → Row 4 (Shift)
- [ ] Pin 20 → Row 5 Bottom
- [ ] Pin 21 → Row 6 Top
- [ ] Pin 22 → Row 7 Top (X21)
- [ ] Pin 23 → Row 8 (Next / Prev)
- [ ] Pin 24 → Row 1 Bottom (GO / X01)

---

## 🧠 Serial Board — Teensy 4.1
- [ ] Install capacitor(s) 100nF–1000µF
- [ ] UART 0 → MainB [1]
- [ ] Status LED on pin 13 + resistor
- [ ] LED strip data on pin 32 + resistor

### Encoders
- [ ] Pins 2,3,4   → Encoder 8
- [ ] Pins 5,6,7   → Encoder 7
- [ ] Pins 8,9,10  → Encoder 6
- [ ] Pins 11,12,24 → Encoder 5
- [ ] Pins 25,26,27 → Encoder 4
- [ ] Pins 28,29,30 → Encoder 3
- [ ] Pins 33,34,35 → Encoder 2
- [ ] Pins 36,37,38 → Encoder 1

### Faders
- [ ] 3.3V (pins 0–32) → Fader 3.3V bus
- [ ] GND → Fader GND bus
- [ ] Pin 14 → Fader 1
- [ ] Pin 15 → Fader 2
- [ ] Pin 16 → Fader 3
- [ ] Pin 17 → Fader 4
- [ ] Pin 18 → Fader 5
- [ ] Pin 19 → Fader 6
- [ ] Pin 20 → Fader 7
- [ ] Pin 21 → Fader 8
- [ ] Pin 22 → Fader 9
- [ ] Pin 23 → Fader 10

---

## ✅ Final Checks
- [ ] Visual inspection of all solder joints
- [ ] Continuity test all buses
- [ ] Verify no power-to-ground shorts
- [ ] Power on via USB (no LEDs first)
- [ ] Upload test firmware
- [ ] Confirm serial output
- [ ] Confirm matrix, encoders, faders, LEDs