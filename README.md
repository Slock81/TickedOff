# TickedOff

**Independent, local-first, MIT-licensed replacement firmware for the Ulanzi TC001 Smart Pixel Clock (`ESP32-D0WD`, 32×8 RGB LED matrix).**

| Outdoor Weather (Clear Day) | Outdoor Weather (Clear Night) |
| :---: | :---: |
| ![TickedOff Clear Day Weather](docs/images/20261231_152635.jpg) | ![TickedOff Clear Night Weather](docs/images/20261231_170826.jpg) |

| 12-Hour Clock & Weekday Bar | Birthday Countdown Easter Egg |
| :---: | :---: |
| ![TickedOff Time Display](docs/images/20261231_143146.jpg) | ![TickedOff Birthday Countdown](docs/images/20261231_155709.jpg) |

---

## Why We Built This

The Ulanzi TC001 has solid hardware—an ESP32-D0WD, 256-LED 32×8 WS2812B matrix, onboard SHT30 temperature/humidity sensor, battery-backed DS1307 RTC, ambient light sensor, and three physical buttons—paired with deeply frustrating factory firmware.

Our offline analysis of the factory 4 MB flash image ([docs/firmware_analysis.md](docs/firmware_analysis.md)) confirmed the exact root causes:

- **Hardcoded China-only weather:** Weather requests are hardcoded to `http://d1.weather.com.cn/sk_2d/<cityCode>.html`, with no international provider support.
- **No Fahrenheit / Celsius selection:** There is no user-facing `°F` / `°C` toggle anywhere in the stock firmware.
- **Broken time & timezone handling:** No usable IANA timezone / automatic DST support and no 12-hour AM/PM clock mode.
- **Aging, brittle software stack:** Built on a 2021 Arduino-ESP32 `1.0.6` / ESP-IDF `3.3.5` SDK with hardcoded third-party social/time endpoints.

Instead of patching an unmaintainable 2021 binary or forking non-commercial firmware (see [docs/architecture_decision.md](docs/architecture_decision.md)), **TickedOff** was built cleanly from the ground up on modern **PlatformIO + Arduino-ESP32 4.0** with **zero mandatory cloud dependencies** and **100% MIT-compatible licensing**.

---

## Implemented Capabilities

### Time, Timezones & Outage Resilience
- **IANA Timezone Selection + Automatic DST:** Choose standard IANA zones (e.g., `America/New_York`, `America/Los_Angeles`, `Europe/London`, `UTC`) or click **Use Browser TZ** in the Web UI. Mapped to POSIX TZ rules and executed natively by ESP32 Newlib—automatic Daylight Saving Time with zero runtime cloud calls.
- **12-Hour (AM/PM) & 24-Hour Modes:** Crisp 5-pixel-tall font with zero-jitter blinking colon, color-coded `AM`/`PM` indicator, optional leading zero (`09:30` vs. `9:30`), and a 7-day weekday bar along the bottom row.
- **UTC NTP + Onboard DS1307 RTC Fallback:** Synchronizes in UTC via standard SNTP (`pool.ntp.org` / configurable) and automatically writes UTC back to the onboard battery-backed **DS1307** RTC. On reboot or Wi-Fi outage, the clock immediately seeds from the DS1307 and keeps accurate local time.
- **Sync Visibility:** Live sync badge (`NTP Synced` / `RTC Fallback` / `Unsynced`), local time, UTC time, and last NTP sync timestamp displayed in the Web UI.

### Weather & Indoor Environment
- **Global Outdoor Weather (Open-Meteo):** Free, global, zero-API-key outdoor weather fetched every 15 minutes with browser-assisted **City Lookup** or manual latitude/longitude entry and on-demand refresh.
- **Selectable `°F` / `°C`:** Applies consistently to both outdoor weather and indoor sensor readings.
- **Indoor SHT30 Sensor + Thermal Calibration:** Reads the onboard SHT30 (`I2C 0x44`) with CRC-8 verification and a user-configurable temperature offset (`°C`) to compensate for internal enclosure heat.

### Display, Controls & Scheduling
- **Interleaved Two-Timer Rotation:** Keeps the time front-and-center with separate durations for **Time** (default `30 s`) and **Other** cards (default `8 s`), automatically interleaving them as `TIME → Other 1 → TIME → Other 2 → …` (set to `0` for manual-only).
- **Customizable Daytime & Nighttime Pages:** Toggle **Time**, **Date**, **Outdoor Weather**, **Indoor Temp/RH**, and **Birthday Countdown** independently for daytime vs. nighttime.
- **Nighttime Counting-Sheep Time Card:** During scheduled Night Mode hours (or via the **Preview Night Mode (30s)** button), displays a warm dim amber-red clock (`HH:MM`, no redundant AM/PM) alongside a stationary wooden fence and a calm flock of muted-color sheep (warm cream, dusty beige, soft warm grey, muted brown, and moonlight ivory) hopping across left-to-right with a ~1.5-second breather between sheep.
- **Birthday Countdown Easter Egg:** Enter your birthday month & day in the Web UI to show a flickering 8×8 birthday cake and days remaining (with automatic leap-year & year-rollover math)—and a festive rainbow `HBD!` celebration with confetti on the big day.
- **Physical Buttons (facing clock):**
  - **Left (`GPIO 26`) / Right (`GPIO 14`):** Step manually between enabled pages.
  - **Middle (`GPIO 27`):** Quick-toggle `12h/24h` (on Time / Sheep Time), `MM/DD` vs `DD/MM` (on Date), or `°F/°C` (on Weather/Indoor) and save to NVS.
- **Auto-Brightness & True Ultra-Dim Night Schedule:** Smoothed LDR ambient-light dimming (`GPIO 35`) plus a local-time nighttime schedule supporting a true brightness floor of `1` with desaturated night colors for dark bedrooms.

### Hardened LAN-Only Web UI & Local OTA
- **Self-Contained Dark-Mode Web UI:** Served directly from the ESP32 at **`http://tickedoff.local`** (zero external CDNs).
- **Defense-in-Depth LAN Security:**
  - Enforces RFC 1918 private-LAN client IPs **and same-subnet matching** against your Wi-Fi subnet (`403 Forbidden` otherwise).
  - Enforces `Host` header validation (`tickedoff.local` / local IP) to block DNS rebinding, plus `Origin` checks on `POST` requests.
  - Setup hotspot (`TickedOff-Setup`, `192.168.4.1`) with 2.4 GHz network scanner and **Show password** toggle **automatically shuts off** as soon as the clock joins your home Wi-Fi.
  - Saved Wi-Fi passwords are stored in NVS and **never** echoed back in API responses.
  - Zero UPnP, zero NAT-PMP, zero reverse tunnels, zero telemetry.
- **Local LAN OTA:** Upload new `firmware.bin` builds straight from your browser in ~5 seconds using dual A/B OTA partitions (`app0`/`app1`).

---

## Display Pages & Live Matrix Previews

The TC001 matrix is **32 columns × 8 rows (256 RGB LEDs)**. Each card below is rendered directly from TickedOff's exact pixel bitmaps and color palettes:

| Page | 32×8 Matrix Preview | Notes |
| --- | --- | --- |
| **Time** | ![Time Preview](docs/images/preview_time.png) | Fixed-width blinking colon, blue `AM` / warm amber `PM`, 7-day bar |
| **Night Sheep Time** | ![Night Sheep Preview](docs/images/preview_night_sheep.gif) | Night-only card: warm amber-red digits + stationary fence & muted-color sheep jumping left-to-right |
| **Outdoor Weather** | ![Outdoor Weather Preview](docs/images/preview_weather.png) | 8×8 WMO weather icon + color-tinted temperature (cool blue ≤ 0 °C, warm orange ≥ 28 °C) |
| **Indoor Temp / RH** | ![Indoor Sensor Preview](docs/images/preview_indoor.png) | Onboard SHT30 with configurable thermal offset calibration |
| **Date** | ![Date Preview](docs/images/preview_date.png) | Configurable `MM/DD` or `DD/MM`, Sunday or Monday week start |
| **Birthday Countdown** | ![Birthday Countdown Preview](docs/images/preview_birthday.gif) | Flickering candle cake + days remaining (switches to rainbow `HBD!` + confetti on your birthday) |

### Built-In 8×8 Pixel Weather Icons (WMO Weather Codes)

```text
  Clear Day (0)      Clear Night (0)    Partly Cloudy (1-2)   Cloudy / Fog (3,45)
  ⬛⬛⬛🟨⬛⬛⬛⬛     ⬛⬛⬛🟦🟦⬛⬛⬛     ⬛🟨⬛🟨⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛
  ⬛🟨⬛🟨⬛🟨⬛⬛     ⬛⬛🟦🟦⬛⬛⬛⬛     ⬛⬛🟨🟨⬛⬛⬛⬛     ⬛⬛⬛⬜⬜⬛⬛⬛
  ⬛⬛🟨🟨🟨⬛⬛⬛     ⬛🟦🟦⬛⬛⬛⬛⬛     ⬛🟨⬜⬜⬛⬛⬛⬛     ⬛⬛⬜⬜⬜⬜⬛⬛
  🟨🟨🟨🟧🟨🟨🟨⬛     ⬛🟦🟦⬛⬛⬛⬛⬛     ⬛⬛⬜⬜⬜⬜⬛⬛     ⬛⬜⬜⬜⬜⬜⬜⬛
  ⬛⬛🟨🟨🟨⬛⬛⬛     ⬛🟦🟦⬛⬛⬛⬛⬛     ⬛⬜⬜⬜⬜⬜⬜⬛     ⬜⬜⬜⬜⬜⬜⬜⬜
  ⬛🟨⬛🟨⬛🟨⬛⬛     ⬛⬛🟦🟦⬛⬛⬛⬛     ⬛🌫️🌫️🌫️🌫️🌫️🌫️⬛     ⬛🌫️🌫️🌫️🌫️🌫️🌫️⬛
  ⬛⬛⬛🟨⬛⬛⬛⬛     ⬛⬛⬛🟦🟦⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛
  ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛

  Rain / Drizzle     Snow (71-77,85-86) Thunderstorm (95+) Birthday Cake
  ⬛⬛🌫️🌫️🌫️🌫️⬛⬛     ⬛⬛⬜⬜⬜⬜⬛⬛     ⬛⬛🌫️🌫️🌫️🌫️⬛⬛     ⬛⬛⬛🟨⬛⬛⬛⬛
  ⬛🌫️🌫️🌫️🌫️🌫️🌫️⬛     ⬛⬜⬜⬜⬜⬜⬜⬛     ⬛🌫️🌫️🌫️🌫️🌫️🌫️⬛     ⬛⬛⬛🟧⬛⬛⬛⬛
  🌫️🌫️🌫️🌫️🌫️🌫️🌫️🌫️     🌫️🌫️🌫️🌫️🌫️🌫️🌫️🌫️     🌫️🌫️🌫️🌫️🌫️🌫️🌫️🌫️     ⬛⬛⬛⬜⬛⬛⬛⬛
  ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛🟨🟨⬛⬛⬛     ⬛🩷🩵🩷🩵🩷🩷⬛
  ⬛🟦⬛⬛🟦⬛⬛⬛     ⬛🩵⬛⬛🩵⬛⬛⬛     ⬛⬛🟨🟨⬛⬛⬛⬛     ⬛🩷🩷🩷🩷🩷🩷⬛
  🟦⬛⬛🟦⬛⬛🟦⬛     ⬛⬛⬛🩵⬛⬛🩵⬛     ⬛⬛⬛🟨🟨⬛⬛⬛     ⬛🟧🟧🟧🟧🟧🟧⬛
  ⬛⬛🟦⬛⬛🟦⬛⬛     ⬛🩵⬛⬛🩵⬛⬛⬛     ⬛⬛🟨⬛⬛⬛⬛⬛     ⬛🟧🟧🟧🟧🟧🟧⬛
  ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬛⬛⬛⬛⬛⬛⬛⬛     ⬜⬜⬜⬜⬜⬜⬜⬜
```

---

## Verified Hardware Mapping (`Ulanzi TC001`)

Verified directly on `ESP32-D0WD` (rev `v1.1`, `4 MB` DIO flash, CH340 USB-serial). Full details in [docs/hardware_pinout.md](docs/hardware_pinout.md) and [firmware/include/board_tc001.h](firmware/include/board_tc001.h).

| Peripheral | Pin / I2C Address | Notes |
| --- | --- | --- |
| **LED Matrix (32×8 WS2812B)** | `GPIO 32` | `GRB` color order, top-left origin, **horizontal serpentine** |
| **Piezo Buzzer** | `GPIO 15` | Held `LOW` at boot to stay silent |
| **Buttons (Left / Mid / Right)** | `GPIO 26` / `27` / `14` | Active-LOW with `INPUT_PULLUP` (facing clock) |
| **Ambient Light (LDR)** | `GPIO 35` | `ADC1`, higher value = brighter |
| **Battery Voltage Divider** | `GPIO 34` | `ADC1` |
| **I2C Bus (`SDA` / `SCL`)** | `GPIO 21` / `GPIO 22` | `100 kHz` |
| **Temp / Humidity (SHT30/31)** | `0x44` | Verified with T & RH CRC-8 |
| **Hardware RTC (DS1307)** | `0x68` | Stores UTC in 24-hour mode |

---

## Repository Structure & Documentation

- [firmware/](firmware/) — PlatformIO C++ firmware (`FastLED`, `Preferences`, `WebServer`, `ESPmDNS`, `HTTPClient`, `Update`)
  - [firmware/platformio.ini](firmware/platformio.ini) & [firmware/partitions.csv](firmware/partitions.csv) — 4 MB dual-OTA partition scheme (`1,792 KB` × 2 app slots + `448 KB` FS + `20 KB` NVS)
  - [firmware/include/board_tc001.h](firmware/include/board_tc001.h) — Verified GPIO/I2C/matrix abstraction
- [reconnaissance.md](reconnaissance.md) — Milestone 1: Non-destructive hardware & chip reconnaissance
- [docs/backup_manifest.md](docs/backup_manifest.md) — Milestone 2: Verified 4 MB factory backup manifest & SHA-256 checksum
- [docs/firmware_analysis.md](docs/firmware_analysis.md) — Milestone 2: Offline static analysis of the stock firmware binary
- [docs/requirements.md](docs/requirements.md) — Product & technical requirements
- [docs/architecture_decision.md](docs/architecture_decision.md) — Milestone 3: Approach A/B/C comparison & architecture rationale
- [docs/hardware_pinout.md](docs/hardware_pinout.md) — Milestone 4: Verified hardware bring-up report

---

## Building, Flashing & Restoring

### 1. Build Offline
```powershell
.\.venv\Scripts\pio.exe run -d firmware
```
Compiled binary output: `firmware\.pio\build\tc001\firmware.bin`  
Every build also automatically archives a timestamped copy to `releases/tickedoff_YYYY-MM-DD_HHMMSS.bin` (ignored by Git via `.gitignore`) via [firmware/scripts/archive_firmware.py](firmware/scripts/archive_firmware.py) so you can always roll back to any known-good build.

### 2. Initial Flash via USB (`COM3`)
```powershell
.\.venv\Scripts\pio.exe run -d firmware -t upload
```
> **CH340 Tip:** `upload_speed = 115200` is configured for reliability on Windows CH340 bridges. If `esptool` reports a strapping/flash-chip warning on a warm reset while the LEDs are brightly lit, briefly unplug/replug USB-C and retry.

### 3. Subsequent Updates via Local LAN OTA
1. Open **`http://tickedoff.local/`** on a device connected to the same Wi-Fi network.
2. Under **Local Firmware Update (LAN OTA)**, select `firmware\.pio\build\tc001\firmware.bin` and click **Upload Firmware**.

### 4. Restore Original Factory Firmware (Safety Net)
If you ever want to revert to 100% stock firmware using your local backup (excluded from Git via `.gitignore`):
```powershell
.\.venv\Scripts\python.exe -m esptool --chip esp32 --port COM3 --baud 115200 --before default-reset --after hard-reset write-flash 0x0 backups/tc001_factory_original.bin
```

---

## License

MIT License — see [LICENSE](LICENSE).
