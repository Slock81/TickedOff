# TickedOff Firmware Requirements

Date: 2026-12-31  
Target Device: Ulanzi TC001 (`ESP32-D0WD` rev `v1.1`, `4 MB` SPI flash, 32x8 RGB LED matrix)  
Project License: MIT ([LICENSE](../LICENSE))

---

## 1. Project Goals

Replace the stock Ulanzi TC001 firmware with a clean, maintainable, local-first open-source firmware that eliminates hardcoded Chinese services, fixes broken time/timezone handling, adds proper temperature-unit selection, and provides a modern local web configuration interface with zero mandatory cloud dependencies.

---

## 2. Functional Requirements

### 2.1 Configurable Time Handling

1. **12/24-Hour Display Format**
   - User-selectable **12-hour** or **24-hour** clock format via the web configuration interface.
   - **12-hour mode must display an AM/PM indicator** (designed to fit legibly within the 32x8 pixel matrix alongside the time).
   - Optional **leading-zero** toggle (e.g., `09:30` vs. `9:30` in 12-hour and/or 24-hour mode).

2. **Configurable Time Zone (IANA + Automatic DST)**
   - User-selectable time zone in the web configuration interface using **IANA time zone identifiers** (e.g., `America/New_York`, `America/Los_Angeles`, `Europe/London`, `UTC`), **not** fixed UTC offsets.
   - Automatic **Daylight Saving Time (DST)** transitions without manual adjustment (mapped from IANA identifier to POSIX TZ rule for ESP32 Newlib `tzset()`).
   - Sensible neutral default (`UTC`) on initial boot, with optional browser-based timezone detection helper in the web UI. **Never hardcode China time (`CST-8`) or any specific geographic location.**

3. **Time Synchronization (NTP + Outage Resilience)**
   - Synchronize system time in **UTC** using standard ESP32/ESP-IDF **SNTP/NTP** (e.g., `pool.ntp.org`, `time.nist.gov`, with user-configurable NTP server option).
   - Apply the configured local time zone strictly at display/formatting time.
   - **Wi-Fi outage & reboot resilience:** Maintain accurate time between NTP syncs using the ESP32 internal clock and—once verified on hardware—seed from and periodically update the onboard battery-backed I2C RTC so the clock displays accurate time immediately on reboot even without Wi-Fi.
   - **Visibility:** Display NTP synchronization status in the web configuration interface (sync state, last successful sync timestamp, active NTP server, current UTC time, and resolved local time).

4. **Time Settings Persistence**
   - Persist `time_format` (`12h`/`24h`), `leading_zero`, `tz_iana`, `tz_posix`, and `ntp_server` across reboots and power cycles in ESP32 NVS.

### 2.2 Weather & Temperature-Unit Handling

1. **Selectable Temperature Units**
   - User-selectable **Fahrenheit (`°F`)** or **Celsius (`°C`)** setting, persisted in NVS.
   - Applies consistently to both **outdoor weather** and **indoor sensor temperature** readings.
2. **Configurable Weather Provider & Location**
   - Built-in support for at least one global, zero-API-key provider (**Open-Meteo**, using latitude/longitude or city geocoding lookup).
   - Extensible provider interface allowing optional providers (e.g., **OpenWeatherMap** with user-supplied API key).
   - No hardcoded `weather.com.cn` or region-locked providers.

### 2.3 Display, Pages & Scheduling

1. **Customizable Display Pages & Rotation**
   - Enable/disable individual pages (Time, Date, Outdoor Weather, Indoor Temperature/Humidity, Battery/Status).
   - Configurable page rotation interval and display order.
2. **Brightness & Nighttime Scheduling**
   - Manual brightness control and optional ambient-light (LDR) auto-brightness.
   - Configurable nighttime dimming/sleep schedule (start/end time, night brightness level) evaluated in the user's configured local time zone.
3. **Date Configuration**
   - Configurable date format (e.g., `MM/DD`, `DD/MM`, optional weekday indicator bar and start-of-week Sunday/Monday).

### 2.4 Local Web Configuration & Connectivity

1. **Independent Local Web Interface**
   - Self-hosted, responsive local web UI served directly from the ESP32 (no external CDN dependencies required for basic operation).
   - Accessible via local IP address and mDNS hostname (e.g., `tickedoff.local` or configurable hostname).
2. **Wi-Fi Provisioning**
   - SoftAP captive portal fallback on first boot or when saved Wi-Fi credentials fail.
   - Wi-Fi credentials persisted in NVS; option to reconfigure or reset Wi-Fi cleanly.
3. **Local OTA Updates**
   - Support local web-based firmware upload (`.bin`) using dual-slot A/B OTA partitions (`app0`/`app1`).
   - No mandatory cloud/manufacturer OTA server.

---

## 3. Non-Functional Requirements

- **Hardware Target:** Must run reliably within `ESP32-D0WD` RAM (~320 KB usable DRAM) and `4 MB` SPI flash (leaving room for dual OTA slots + NVS + filesystem).
- **Zero Mandatory Cloud Dependencies:** Core clock, local web UI, indoor sensor, and brightness scheduling must work completely offline; internet access is only used for optional NTP sync and user-selected weather APIs.
- **Permissive Open-Source Licensing:** All code and third-party libraries must be compatible with `TickedOff`'s **MIT License** (no non-commercial or copyleft-incompatible dependencies).
- **Reversibility & Safety:** Hardware bring-up must verify non-LED GPIO pins and I2C peripherals before assuming pinouts; the verified factory flash backup (`backups/tc001_factory_original.bin`) remains preserved and unmodified.
