# 💊 RFID-Based Automatic Smart Medicine Dispenser

An **ESP32-powered** automatic medicine dispenser that uses RFID authentication, RTC scheduling, and servo motors to dispense the correct medicine dose at a scheduled time — only after the patient scans their registered RFID card.

---

## 🚀 Features

- ⏰ **RTC Scheduling** — DS3231 keeps accurate time and triggers the alarm
- 🔐 **RFID Authentication** — Only the registered card can unlock dispensing
- 🔴🟢 **LED + Buzzer Alerts** — Visual and audio alarm at medicine time
- ⚙️ **3x Servo Motor Dispensing** — Automated selection, dose control, and push output
- 📶 **Wi-Fi Ready** — Infrastructure for Firebase/app integration
- 🔁 **Daily Repeat** — Alarm auto-resets for the next day

---

## 🛠️ Hardware Components

| Component | Quantity |
|-----------|----------|
| ESP32 DevKit | 1 |
| MFRC522 RFID Module | 1 |
| DS3231 RTC Module | 1 |
| SG90 Servo Motor | 3 |
| Red LED | 1 |
| Green LED | 1 |
| Buzzer | 1 |
| Resistors (220Ω) | 2 |
| PVC Pipe + Rotating Disks | — |
| Jumper Wires + Breadboard | — |

---

## 🔌 Pin Connections

### RFID Module (MFRC522) → ESP32
| RFID Pin | ESP32 Pin |
|----------|-----------|
| SDA (SS) | GPIO 5 |
| SCK | GPIO 18 |
| MOSI | GPIO 23 |
| MISO | GPIO 19 |
| RST | GPIO 13 |
| VCC | **3.3V** |
| GND | GND |

### RTC Module (DS3231) → ESP32
| RTC Pin | ESP32 Pin |
|---------|-----------|
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| VCC | 3.3V |
| GND | GND |

### Output Components
| Component | ESP32 Pin |
|-----------|-----------|
| Red LED (+) | GPIO 2 → 220Ω → GND |
| Green LED (+) | GPIO 4 → 220Ω → GND |
| Buzzer (+) | GPIO 32 |
| Top Servo Signal | GPIO 25 |
| Bottom Servo Signal | GPIO 26 |
| Push Servo Signal | GPIO 27 |

> ⚠️ **Power servos from a separate 5V supply. Do NOT use ESP32's 3.3V pin. Share GND.**

---

## 🏗️ Mechanical Design

The dispenser uses a **multi-disk gravity-based mechanism** with 5 disks:

1. **Top Fixed Disk** — stationary base
2. **Top Rotating Disk** — 3 compartments (Medicine A, B, C), driven by Servo 1
3. **Middle Fixed Disk** — single hole for controlled drop
4. **Bottom Rotating Disk** — 6 collection points, driven by Servo 2
5. **Bottom Slanted Output Disk** — guides tablets out of the machine via Servo 3

---

## ⚙️ How It Works

1. RTC checks scheduled time → Buzzer beeps + Red LED turns ON
2. Patient scans RFID card
3. ✅ **Correct card** → Green LED ON, servos dispense medicine
4. ❌ **Wrong card** → Triple beep, alarm continues
5. Servos return to home position, system resets for next day

### Servo Sequence (on correct card scan):
```
Servo 1 (Top)    → Rotates to select medicine compartment
Servo 2 (Bottom) → Steps through slots to collect required tablets
Servo 3 (Push)   → Sweeps to 90° to push tablets out, returns to 0°
```

---

## 💻 Software Setup

### Prerequisites
- [VS Code](https://code.visualstudio.com/) + [PlatformIO](https://platformio.org/) extension

### Libraries (auto-installed via `platformio.ini`)
- `miguelbalboa/MFRC522`
- `adafruit/RTClib`
- `madhephaestus/ESP32Servo`

### Configuration Steps

1. **Clone the repo** and open in PlatformIO

2. **Set Wi-Fi credentials** in `src/main.cpp`:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```

3. **Set alarm time**:
   ```cpp
   int alarmHour = 8;
   int alarmMinute = 0;
   ```

4. **Set RTC time** — Uncomment this line, upload once, then comment it again:
   ```cpp
   rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
   ```

5. **Register your RFID card** — Scan your card and update:
   ```cpp
   byte allowedUID[4] = {0xXX, 0xXX, 0xXX, 0xXX};
   ```

6. Upload and open **Serial Monitor at 115200 baud**

---

## 📁 Project Structure

```
rfid/
├── src/
│   └── main.cpp       # Main firmware
├── platformio.ini      # PlatformIO build config
└── README.md
```

---

## 🔮 Future Improvements

- [ ] Firebase/mobile app for remote schedule updates
- [ ] Ultrasonic sensor (HC-SR04) for pill drop verification
- [ ] LCD display for patient feedback
- [ ] Multiple patient support with different RFID cards
- [ ] Battery backup
- [ ] Medicine level detection

---

## 📄 License

MIT License — free to use and modify for educational and personal projects.
