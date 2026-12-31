# TickedOff Architecture Decision Record (Milestone 3)

Date: 2026-12-31  
Target Hardware: Ulanzi TC001 (`ESP32-D0WD` rev `v1.1`, `4 MB` SPI flash, `USB-SERIAL CH340` on `COM3`)  
Related Documents: [reconnaissance.md](../reconnaissance.md), [docs/backup_manifest.md](backup_manifest.md), [docs/firmware_analysis.md](firmware_analysis.md), [docs/requirements.md](requirements.md)

---

## 1. Executive Recommendation

**Recommended Approach: Approach C — Build Independent `TickedOff` Firmware** using PlatformIO, modern **Arduino-ESP32 (ESP-IDF 5.x)**, and permissive open-source libraries (`FastLED`, `ESPAsyncWebServer`, `ArduinoJson`, ESP-IDF SNTP/NVS/LittleFS).

**Rationale Summary:**
- **Approach A (Patch Stock Firmware)** is impractical: no source code exists, the binary is built on an EOL 2021 stack (Arduino-ESP32 `1.0.6` / ESP-IDF `3.3.5`), and adding IANA time zones, 12h/24h AM/PM rendering, °F/°C selection, and Open-Meteo weather is unmaintainable via binary patching.
- **Approach B1 (Adapt AWTRIX NG)** conflicts directly with `TickedOff`'s goals and license: `Blueforcer/awtrix-ng` is licensed under the **PolyForm Noncommercial License 1.0.0** (not OSI open source, incompatible with `TickedOff`'s MIT license) and is architected primarily as a smart-home/pushed-app display (Home Assistant/Node-RED/Berry scripting) rather than a standalone self-contained clock with built-in weather configuration.
- **Approach B2 (Adapt Ulanzi TC001 Evolved)** is MIT-licensed and technically much closer to `TickedOff`'s goals (PlatformIO, Open-Meteo, POSIX TZ, 12h/24h, SHT30), making it an **excellent reference implementation**; however, forking a large multi-feature codebase (crypto/stock tickers, ADS-B airspace radar, Android companion app) introduces unnecessary complexity and maintenance coupling compared to building a clean, purpose-built `TickedOff` codebase.
- **Approach C (Independent Firmware)** delivers full architectural control, clean MIT licensing, modern TLS/SNTP/LittleFS support, comfortable 4 MB flash headroom with dual-slot OTA, and first-class IANA timezone + 12h/24h + °F/°C + Open-Meteo support tailored specifically to `TickedOff`'s requirements.

---

## 2. Verified Facts vs. Assumptions

| Area | Verified (From Our Hardware/Backup or Upstream Docs) | Assumed / Requires Hardware Verification (Milestone 4) |
| --- | --- | --- |
| **MCU & Flash** | `ESP32-D0WD` rev `v1.1`, 40 MHz crystal, `4 MB` DIO SPI flash (`3.3V`), unencrypted flash, CH340 auto-reset on `COM3` *(verified in Milestones 1–2)*. | Exact eFuse bit states (not yet queried with `espefuse summary`). |
| **LED Matrix Data Pin** | **GPIO 32**, FastLED clockless WS2812-style, `RGB_ORDER = 66` (`GRB`) *(verified from DROM template signature in Milestone 2)*. | Exact 32x8 pixel wiring topology (community docs report serpentine layout; must verify visually on bring-up). |
| **Non-LED Peripherals** | Factory binary references RTC (`RTC BOOT ERROR`), indoor temp (`isIndoorTemp`), buzzer (`buzzer`), ambient light (`autoBrightness`/`LUX`), battery ADC (`isBattery`), and 3 buttons (`left`/`middle`/`right`). | Community TC001 pinout (to be verified on our unit via I2C scan & GPIO test): I2C `SDA=21`/`SCL=22`, SHT30/SHTC3 (`0x44`), RTC DS1307/DS3231 (`0x68`), Buzzer `GPIO 15` (needs pull-down/init at boot to avoid whine), Buttons `GPIO 26`/`27`/`14` (active LOW), Battery ADC `GPIO 34`, LDR `GPIO 35` (or `GPIO 33` on some revisions). |
| **AWTRIX NG** | `Blueforcer/awtrix-ng`, supports classic ESP32 + 4 MB (`usb-awtrix-ng-4mb.bin`), PolyForm Noncommercial 1.0.0 license, NTP + TZ, `time24h`/`timeLeadingZero`/`timeShowAmPm`, pushed HTTP/MQTT apps & Berry scripting *(verified via upstream docs/repo)*. | Exact free heap/flash headroom on classic ESP32-D0WD under heavy web UI + Berry script workloads. |
| **Ulanzi TC001 Evolved** | `hackra76/Ulanzi-TC001-Evolved`, MIT License, PlatformIO + Arduino-ESP32, Open-Meteo (zero API key), SHT30, background NTP + POSIX TZ strings, 12h/24h AM/PM, local web UI + Android companion app *(verified via upstream repo)*. | Exact partition table sizes and whether our specific TC001 board revision matches its exact LDR/RTC/SHT30 assumptions. |

---

## 3. Detailed Evaluation of Approaches

### Approach A: Modify / Reverse-Engineer Factory Firmware

- **Technical Reality:** The stock firmware (`app0`, ~1.51 MB) is a stripped binary compiled with PlatformIO + Arduino-ESP32 `1.0.6` (ESP-IDF `3.3.5`, March 2021) using FastLED, Dot2D `0.1.0`, and a customized WiFiManager.
- **Limitations:**
  - Weather is hardcoded to `http://d1.weather.com.cn/sk_2d/<cityCode>.html` with a China-specific JSON parser.
  - No `°C`/`°F` preference, no 12h/24h AM/PM toggle, and time sync relies on `worldtimeapi.org` / `vv.video.qq.com`.
  - No source code is available; patching binary instructions to add new HTTPS weather APIs, POSIX TZ rules, and web UI forms is fragile and non-maintainable.
- **Verdict:** **Rejected.**

---

### Approach B: Adapt Existing Open-Source / Source-Available Firmware

#### B1. AWTRIX NG (`Blueforcer/awtrix-ng`)

- **Compatibility (ESP32-D0WD / 4 MB):** Supported via dedicated 4 MB builds (`usb-awtrix-ng-4mb.bin`) with build-time generated partitions (`LittleFS` + `NVS`). However, upstream explicitly notes ESP32-S3 with larger flash/PSRAM is preferred for large icon sets and complex Berry scripts.
- **Web Configuration:** Strong built-in Web UI + SoftAP setup (`awtrixng-*`), runtime GPIO mapping, and app loop controls.
- **Weather Integration:** Designed primarily around **external push** (Home Assistant / Node-RED sending JSON over HTTP `/api/v1/apps/pushed/...` or MQTT) or **AWTRIX Hub / Berry scripts**, rather than a first-class standalone weather settings UI.
- **Time Handling:** Supports NTP, TZ configuration, `time24h`, `timeLeadingZero`, and `timeShowAmPm` (auto-hidden when seconds are enabled).
- **Licensing (Blocker for MIT Fork):** Licensed under **PolyForm Noncommercial License 1.0.0** (source-available for non-commercial use only; not OSI open source). Adapting or redistributing AWTRIX NG code inside an MIT-licensed `TickedOff` repository is **legally incompatible**.
- **Verdict:** **Not recommended for `TickedOff`** (great turnkey option if a user just wants to flash a Home Assistant display for personal use, but unsuitable as the foundation for an MIT-licensed standalone replacement firmware).

#### B2. Ulanzi TC001 Evolved (`hackra76/Ulanzi-TC001-Evolved`)

- **Compatibility (ESP32-D0WD / 4 MB):** Built specifically for the Ulanzi TC001 using PlatformIO + Arduino-ESP32/ESP-IDF.
- **Web Configuration:** Local web portal (plus companion Android app) covering Wi-Fi, clock formats, weather, and sensors.
- **Weather Integration:** Native **Open-Meteo** integration (zero API key, WMO weather codes mapped to 8x8 animated pixel icons, city presets or custom lat/lon) plus onboard SHT30 indoor temp/humidity.
- **Time Handling:** Background NTP synchronization, ESP-IDF POSIX timezone strings (supporting automatic DST), and 12h (with AM/PM) / 24h formats.
- **Licensing:** **MIT License** — fully compatible with `TickedOff`.
- **Tradeoffs:** Bundles substantial extra scope beyond `TickedOff`'s goals (crypto/stock tickers, ADS-B airspace radar, companion Android app). Forking and stripping it down risks carrying legacy architectural decisions and tight coupling, whereas using it as a **design/hardware reference** lets `TickedOff` stay minimal, clean, and purpose-built.
- **Verdict:** **Viable fallback & valuable MIT reference**, but secondary to Approach C for a clean, focused codebase.

---

### Approach C: Independent `TickedOff` Firmware (Recommended)

- **Core Stack:**
  - **Build System:** PlatformIO (VS Code / CLI, reproducible `platformio.ini` + pinned library versions).
  - **Framework:** Modern **Arduino-ESP32 v3.x (ESP-IDF 5.x)** — provides modern mbedTLS/TLS 1.3, native ESP-IDF SNTP (`configTzTime`), `Preferences` (NVS), `LittleFS`, and hardware-accelerated RMT/I2C drivers.
  - **Display Layer:** `FastLED` (verified compatible on GPIO 32, GRB) + lightweight 32x8 pixel framebuffer / `Adafruit_GFX` (`FastLED_NeoMatrix` or custom minimal 3x5/4x6 bitmap font renderer optimized for 32x8 legibility, especially for `12:34 AM`/`12:34P` layouts).
  - **Web UI & REST API:** `ESPAsyncWebServer` + `AsyncTCP` (or ESP-IDF `esp_http_server`) + `ArduinoJson` v7 serving a self-contained, gzipped SPA stored in `LittleFS` (or `PROGMEM`) with zero external CDN dependencies.
  - **Weather Module:** Provider abstraction (`WeatherProvider`) with **Open-Meteo** as the default zero-API-key backend (global coverage, WMO codes, native `temperature_unit` or local °C→°F conversion) and clean extension point for OpenWeatherMap.
  - **Memory & Partitioning (4 MB Flash):**
    - `nvs` (`20 KB`) — persistent settings & Wi-Fi credentials.
    - `otadata` (`8 KB`) — dual-slot OTA selection.
    - `app0` (`1,792 KB`) & `app1` (`1,792 KB`) — dual A/B OTA firmware slots (lean custom firmware typically compiles to ~950 KB–1.2 MB, leaving >500 KB headroom).
    - `littlefs` (`384 KB`) — gzipped web UI assets and optional icon packs.
  - **Licensing:** 100% permissive open-source stack (**MIT / BSD / Apache-2.0**), cleanly aligned with `TickedOff`'s MIT license.

---

## 4. Comparison Matrix

| Criterion | Approach A: Patch Stock Binary | Approach B1: Adapt AWTRIX NG | Approach B2: Adapt TC001 Evolved | Approach C: Independent `TickedOff` |
| --- | --- | --- | --- | --- |
| **Development Effort** | Very High (binary reverse-engineering) | Medium (learn large codebase + Berry/UI changes) | Low–Medium (prune/customize existing features) | Medium (clean modular build from proven libs) |
| **Maintainability** | Very Low (fragile binary patches, 2021 SDK) | Medium (tied to upstream AWTRIX NG design) | Medium (tied to upstream TC001 Evolved structure) | **High** (clean, minimal, fully owned codebase) |
| **Standalone Functionality** | Poor (China-only weather, no °F/°C, no TZ) | Fair (push/hub-centric weather; strong display engine) | Good (Open-Meteo, POSIX TZ, 12h/24h, plus extras) | **Excellent** (tailored to exact requirements) |
| **4 MB ESP32-D0WD Fit** | Tight (1.51 MB stock image on old SDK) | Moderate (supported, but S3 favored for extras) | Good (built for TC001 4 MB) | **Excellent** (lean ~1 MB app + dual OTA + LittleFS) |
| **License Compatibility (MIT)** | Proprietary / Unknown | **Incompatible** (PolyForm Noncommercial 1.0.0) | Compatible (MIT) | **Fully Compatible** (MIT / BSD / Apache-2.0) |
| **Risk** | High (brittle, unmaintainable) | High (licensing + architecture mismatch) | Low–Medium (upstream coupling / scope bloat) | **Low** (reversible via factory backup; incremental bring-up) |

---

## 5. Time Handling Architecture Comparison

| Capability | AWTRIX NG | Ulanzi TC001 Evolved | `TickedOff` (Approach C Recommended Design) |
| --- | --- | --- | --- |
| **Time Zone Input** | TZ string / regional settings in Web UI | POSIX TZ strings (e.g., `CET-1CEST,M3.5.0,M10.5.0/3`) | **IANA identifier selector** in Web UI (e.g., `America/New_York`) + optional browser auto-detect; mapped to POSIX TZ string via `posix_tz_db` lookup table |
| **Automatic DST** | Yes (via POSIX TZ rules) | Yes (via ESP-IDF POSIX TZ engine) | **Yes** — ESP32 Newlib `setenv("TZ", tz_posix, 1)` + `tzset()` handles DST automatically offline |
| **NTP Synchronization** | Background NTP | Non-blocking background NTP | Standard ESP-IDF SNTP via `configTzTime(tz_posix, ntp1, ntp2)` syncing **UTC** internally; local TZ applied only for display |
| **12h / 24h & AM/PM** | `time24h`, `timeLeadingZero`, `timeShowAmPm` (AM/PM hidden if seconds shown) | 12h (with AM/PM) and 24h modes | Explicit `time_format` (`12h`/`24h`), mandatory AM/PM indicator in 12h mode (compact 32x8 layout), optional `leading_zero` toggle |
| **Outage / Reboot Resilience** | NTP + RTC | NTP + internal/onboard clock | **Two-tier resilience:** On boot, load `tz_posix` from NVS and seed system time from onboard I2C RTC (`settimeofday()`); on NTP sync callback (`sntp_set_time_sync_notification_cb`), write UTC back to onboard RTC |
| **Sync Status Visibility** | Basic time display / API | Web portal / app | **Explicit Web UI status panel:** sync state (`Synced` / `RTC Fallback` / `Unsynced`), last sync timestamp, NTP server, UTC time, resolved local time, and active IANA/POSIX TZ |
| **Persistence** | LittleFS / NVS | NVS / Config storage | **NVS (`Preferences`)**: persists `tz_iana`, `tz_posix`, `time_format`, `leading_zero`, `ntp_server` across reboots |

### Why IANA-to-POSIX Mapping Matters on ESP32

ESP32's Newlib C library does not bundle the full Olson/IANA binary zoneinfo database (which is too large for 4 MB flash), but it natively supports **POSIX TZ strings** (e.g., `America/New_York` → `EST5EDT,M3.2.0,M11.1.0`) with full automatic DST calculation.

In `TickedOff`:
1. The **Web UI** embeds a compact, searchable IANA → POSIX mapping (derived from `nayarsystems/posix_tz_db`, ~15 KB raw / ~4 KB gzipped) and optionally pre-selects the user's browser timezone (`Intl.DateTimeFormat().resolvedOptions().timeZone`).
2. When the user saves a timezone, the Web UI sends both `tz_iana` and `tz_posix` to the ESP32.
3. The **ESP32** persists both in NVS, applies `configTzTime(tz_posix, ntp_server, "time.nist.gov")` immediately (no reboot required), and never needs internet access to compute DST transitions.
4. On initial factory/clean boot, `TickedOff` defaults neutrally to **`UTC` (`UTC0`)** rather than hardcoding any regional timezone.

---

## 6. Recommended Next Milestone (Milestone 4: Hardware Verification & Minimal Bring-Up)

Before writing full `TickedOff` application features, Milestone 4 should focus strictly on **non-destructive hardware pinout & peripheral verification** (only after user approval to flash a temporary diagnostic sketch, with our verified 4 MB backup ready to restore stock firmware at any time):

1. Verify `I2C` bus (`GPIO 21`/`22`) via bus scan to confirm exact addresses and chip models for the **RTC** (`0x68`: DS1307 vs. DS3231 vs. RX8025) and **temp/humidity sensor** (`0x44`: SHT30 vs. SHTC3).
2. Verify **LED matrix** (`GPIO 32`, GRB) pixel ordering (serpentine vs. progressive, origin corner).
3. Verify **buttons** (`GPIO 26`/`27`/`14`), **buzzer** (`GPIO 15` quiet init), **battery ADC** (`GPIO 34`), and **LDR ADC** (`GPIO 35` vs. `GPIO 33`).
4. Lock the verified hardware abstraction layer (`board_tc001.h`) before building core time, weather, and web UI modules.
