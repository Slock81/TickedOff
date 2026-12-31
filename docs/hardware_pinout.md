# Ulanzi TC001 Verified Hardware Pinout (Milestone 4)

Date: 2026-12-31  
Unit Tested: Ulanzi TC001 (`ESP32-D0WD` rev `v1.1`, MAC `84:1f:e8:bc:59:24`, `4 MB` DIO flash, `COM3` CH340)  
Hardware Abstraction Header: [firmware/include/board_tc001.h](../firmware/include/board_tc001.h)

---

## 1. Verified GPIO & Peripheral Summary

| Component | Pin / Address | Type / Protocol | Verified Behavior |
| --- | --- | --- | --- |
| **LED Matrix Data** | `GPIO 32` | WS2812B (`FastLED`, `GRB`) | 32×8 (`256` LEDs), top-left origin, **horizontal serpentine** |
| **Piezo Buzzer** | `GPIO 15` | Digital Out / LEDC PWM | Must be driven `LOW` at boot to stay silent |
| **Left Button** *(facing clock)* | `GPIO 26` | Digital In (`INPUT_PULLUP`) | Active-LOW (`HIGH` idle, `LOW` pressed) |
| **Middle Button** | `GPIO 27` | Digital In (`INPUT_PULLUP`) | Active-LOW (`HIGH` idle, `LOW` pressed) |
| **Right Button** | `GPIO 14` | Digital In (`INPUT_PULLUP`) | Active-LOW (`HIGH` idle, `LOW` pressed) |
| **Light Sensor (LDR)** | `GPIO 35` | Analog In (`ADC1`, `11dB`) | Higher reading = brighter (`~3189` / `2692 mV` room light → `1332` / `1228 mV` covered) |
| **Battery Voltage Divider** | `GPIO 34` | Analog In (`ADC1`, `11dB`) | Steady `~2618` raw (`~2278 mV`) on USB power |
| **I2C SDA** | `GPIO 21` | I2C (`100 kHz`) | Shared bus for SHT3x & DS1307 |
| **I2C SCL** | `GPIO 22` | I2C (`100 kHz`) | Shared bus for SHT3x & DS1307 |
| **Temp / Humidity Sensor** | `I2C 0x44` | **SHT30 / SHT31** | Single-shot `0x24 0x00` read succeeded with valid T & RH CRC-8 (`30.61 °C` / `87.09 °F`, `25.3%` RH) |
| **Hardware RTC** | `I2C 0x68` | **DS1307** | Confirmed DS1307 (registers `0x08`–`0x12` are SRAM, not DS3231 temp/ctrl); actively ticking in 24h mode (`CH=0`) |

---

## 2. Verified LED Matrix Geometry

Visual verification using 6 low-brightness (`24/255`) marker pixels (`idx 0=Red`, `1=Green`, `2=Blue`, `31=White`, `32=Yellow`, `33=Cyan`):

- **Color Order:** `GRB` confirmed (`0, 1, 2` displayed Red, Green, Blue).
- **Origin `(0, 0)`:** **Top-left** when facing the clock.
- **Row 0 (`y = 0`):** Runs **left → right** (`idx 0` at top-left through `idx 31` at top-right).
- **Row 1 (`y = 1`):** Runs **right → left** (`idx 32` directly below `idx 31` at right edge, `idx 33` immediately to its left).
- **Coordinate Formula (`tc001::xyToIndex(x, y)`):**
  - Even rows (`y % 2 == 0`): `idx = y * 32 + x`
  - Odd rows (`y % 2 == 1`): `idx = y * 32 + (31 - x)`

---

## 3. Practical Engineering Notes for Milestone 5

- **Reliable Flashing Baud Rate:** CH340 on Windows experienced a serial data-stream drop at `460800` baud during upload; **`115200` baud** (`upload_speed = 115200`) uploaded and hash-verified cleanly every time.
- **Indoor Temperature Calibration Offset:** Inside the powered TC001 enclosure, the SHT30 reads warmer than ambient room air (~`30.6 °C` / `87.1 °F` on USB power). `TickedOff` should expose a user-configurable temperature calibration offset in the Web UI.
- **RTC Time Standard:** Store **UTC** in the onboard **DS1307** (`0x68`, 24-hour mode) whenever NTP syncs, and seed ESP32 system time from DS1307 on boot so offline/power-cycled starts immediately display accurate local time once the persisted NVS POSIX TZ rule is applied.
- **Power Safety:** Keep LED matrix brightness capped/sensible for USB-C operation (especially when lighting many white pixels simultaneously).
