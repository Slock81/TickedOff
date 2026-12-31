# Ulanzi TC001 Factory Firmware Offline Analysis

Date: 2026-12-31  
Target Image: `backups/tc001_factory_original.bin` (`4,194,304` bytes)  
SHA-256: `DE43190C7482EE8845974AA0029BB6D9B83F7D722AC2890C32DF1D3FA98E6D7B`  
Scope: Strictly offline, read-only static inspection. No firmware was executed, the backup binary was not modified, and the physical clock was not accessed.

---

## 1. Verified Findings

### 1.1 Bootloader, Flash Encryption, and Partition Table

- **Flash Encryption:** **Disabled** (plaintext ESP32 image headers, valid plaintext partition table, and readable DROM strings).
- **Bootloader (`0x001000`–`0x008000`):**
  - ESP32 Image v1, Entry point `0x400806a8`, 4 segments (`DRAM`/`DIRAM`, `CACHE_APP`, `IRAM`), last segment ends at `0x4298` (~17 KB total including footer).
  - Flash settings: `4MB`, `40m`, `DIO`, WP pin `0xee` (disabled), Chip ID `0` (`ESP32`).
  - Image checksum `0xe0` (**valid**); SHA-256 validation hash `0bf6684ae43dcd8e38ff175f3e1c586c17315e2a7acb57d8dfeaa1ce09343af4` (**valid**).
- **Partition Table (`0x008000`):**
  - MD5 checksum `3e74a399f8859c234514de43eeb7924c` (**valid**).
  - Matches the standard Arduino-ESP32 `min_spiffs` 4 MB layout:

| Name | Type | Subtype | Offset | Size | Non-`0xFF` Bytes | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `nvs` | `data` | `nvs` | `0x009000` | `0x005000` (20 KB) | `8,159` | Namespaces: `PCDA`, `misc`, `nvs.net80211`, `phy`, `dhcp_state` |
| `otadata` | `data` | `ota` | `0x00e000` | `0x002000` (8 KB) | `12` | Slot 0 `ota_seq=1` (active: `app0`); Slot 1 `ota_seq=0` |
| `app0` | `app` | `ota_0` | `0x010000` | `0x1e0000` (1,920 KB) | `1,563,124` | Active factory application image |
| `app1` | `app` | `ota_1` | `0x1f0000` | `0x1e0000` (1,920 KB) | `0` | Completely erased (`0xFF`); no prior OTA applied |
| `spiffs` | `data` | `spiffs` | `0x3d0000` | `0x030000` (192 KB) | `1,517` | Minimal runtime data (`/APPLIST`, `01801`, `USMA0499`); no web assets |

### 1.2 Application Firmware Boundaries & Image Metadata (`app0`)

- **Region:** `0x010000`–`0x1F0000` (`1,966,080` bytes allocated).
- **Actual Image Size:** 6 segments (`DROM`, `DRAM`, `IRAM`, `IROM`); final segment (`Segment 5`, IRAM) ends at offset `0x0017d2ac + 0x04830 = 0x00181adc` (~`1.51 MB` including checksum and validation hash, leaving ~377 KB headroom in `app0`).
- **Image Header:** Version `1`, Entry point `0x400849c4`, `4MB`, `40m`, `DIO`.
- **Integrity:** Checksum `0x70` (**valid**); SHA-256 validation hash `bc4681134d7a63496e9886f7e73d3d2af1846f1c8d9497ac33486c4afabe1b9a` (**valid**).
- **`esp_app_desc_t` (`0x010020`):**
  - `Project name`: `esp32-arduino-lib-builder`
  - `App version`: `9036908-dirty`
  - `Compile time`: `Mar 26 2021 06:09:28`
  - `ESP-IDF`: `v3.3.5-1-g85c43024c`
  - `Secure version`: `0`
  - `ELF file SHA256`: all zeros (standard artifact of Arduino-ESP32 prebuilt SDK libs; the date reflects the SDK build, not necessarily the Ulanzi app compile date).
- **Build Toolchain:** Embedded source path `C:/Users/Lawis/.platformio/packages/framework-arduinoespressif32@3.10006.210326/libraries/WebServer/src/detail/RequestHandler.h` confirms the firmware was built with **PlatformIO** using **Arduino-ESP32 v1.0.6** (`3.10006.210326`).

### 1.3 Identifiable Libraries, Frameworks & Hardware Clues

- **Arduino-ESP32 / ESP-IDF v3.3.5** (`FreeRTOS`, `lwIP`, `mbedTLS`, `NVS`, `SPIFFS`, `Preferences`, `ESP32HTTPClient`, `MDNS`).
- **FastLED** (`lib/FastLED/platforms/esp/32/clockless_esp32.h`):
  - C++ template signature at `0x00f2d0` explicitly records:
    `ClocklessController<DATA_PIN, T1, T2, T3, RGB_ORDER, ...> [with int DATA_PIN = 32; int T1 = 60; int T2 = 150; int T3 = 90; EOrder RGB_ORDER = (EOrder)66u; ...]`
  - **Verified hardware pin:** The RGB LED matrix data line is driven on **GPIO 32** (with `RGB_ORDER = 66` / `0x42`, i.e., `GRB`).
- **Dot2D** (`dot2d-0.1.0`, `src/Dot2D/base/dtScheduler.cpp`) — 2D pixel-matrix scene/animation scheduler (`------Dot2d Director init succeed.`).
- **WiFiManager** (customized fork with Ulanzi branding and `#D50050` CSS theme) + Arduino **`WebServer`**.
- **ESPAsyncWebServer** (`ESPAsyncWebServer-PING`, `asyncesp`, `/ws`, `/update/identity`).
- **Hardware peripherals referenced in app strings:** RTC (`ERROR!!! RTC BOOT ERROR`), buzzer (`buzzer`), indoor temperature (`isIndoorTemp`), battery monitoring (`isBattery`, `esp_adc_cal_raw_to_voltage`), ambient light (`autoBrightness`, `LUX`), and 3 physical buttons (`left`, `middle`, `right`).

### 1.4 URLs, API Endpoints, MQTT & Cloud Services

No proprietary Ulanzi cloud backend URL was found in the binary. All embedded external endpoints are third-party public APIs:

| Category | Verified Endpoint / Pattern | Purpose |
| --- | --- | --- |
| **Weather** | `http://d1.weather.com.cn/sk_2d/<cityCode>.html` (`Referer`, `www.weather.com.cn`) | Weather & AQI lookup (`weathercode`, `temp`, `aqi`) |
| **Time / Timezone** | `http://worldtimeapi.org/api/ip` | Auto-timezone & Unix time (`unixtime`, `utc_offset`) |
| **Time (Fallback/CN)** | `https://vv.video.qq.com/checktime?otype=json` | Tencent Video JSON time check |
| **Bilibili** | `https://api.bilibili.com/x/relation/stat?vmid=` | Bilibili follower counter |
| **Weibo** | `https://m.weibo.cn/api/container/getIndex?type=uid&value=` | Weibo follower counter |
| **YouTube** | `https://www.googleapis.com/youtube/v3/channels?part=statistics` | YouTube subscriber counter (requires user Google Cloud API key) |
| **Douyin** | `https://www.iesdouyin.com/web/api/v2/user/info/?sec_uid=` | Douyin follower counter |
| **MQTT / AWTRIX** | Topic `awtrixmatrix/#`, client prefix `AWTRIXController-`, configurable `awtrixServer` & `awtrixPort` | AWTRIX Simulator mode; reports `MatrixInfo` (`wifirssi`, `wifiquality`, `wifissid`, `LUX`, `Hum`, `hPa`) and button presses (`left`, `middle`, `right`, `short`) |

### 1.5 Wi-Fi Configuration & Network Behavior

- **Provisioning / SoftAP:** Starts a captive portal AP (`192.168.4.1`, SSID `U-CLOCK`, DNS redirection via `setupDNSD`) when unconfigured or in portal mode.
- **STA Persistence:** Wi-Fi credentials and station parameters are persisted in ESP32 NVS (`nvs.net80211`), with support for Wi-Fi scan (`/wifi`, `/wifi?refresh=1`), manual SSID entry (`/0wifi`), static IP/gateway/subnet/DNS, and credential erase (`/erase`).
- **Local Discovery:** Advertises mDNS hostname **`http://clock.local`** once connected, and includes an `isShowIp` ("Show Local IP") display app.
- **WebSocket:** `/ws` endpoint is present alongside token/CRC log messages (`token = %s`, `ERROR!!! CRC FAILED!!!`).

### 1.6 OTA Update Mechanisms

- **Local Web OTA (Manual Upload):**
  1. WiFiManager's `GET /update` renders a multipart `.bin` upload form (`POST action='u'`, input `name='update'`), noting `* May not function inside captive portal, Open in browser http://192.168.4.1`.
  2. AsyncElegantOTA-style endpoints `/update/identity` (`{"id": "...", "hardware": "ESP32"}`) and `/update` (with `MD5` parameter verification and `filesystem` / firmware update modes) are also compiled in.
- **No Remote/Auto Cloud OTA:** Although ESP-IDF's `esp_https_ota` library code is linked into the SDK, **no remote firmware update URL or cloud OTA manifest server** is present in the binary.
- **A/B Partitioning:** `app0` and `app1` (1,920 KB each) plus `otadata` support dual-slot OTA rollback/switching; `app1` is currently unused.

### 1.7 Webserver & Configuration Functionality

All web UI assets (HTML, CSS, JavaScript, and base64-encoded PNG icons) are compiled directly into `app0` DROM (not served from SPIFFS). UI supports English and Chinese (`zh-CN`).

- **Verified Routes:** `/`, `/sys_setting`, `/app_switch`, `/advanced_setting` (button disabled in HTML), `/wifi`, `/0wifi`, `/wifisave`, `/erase`, `/param`, `/info`, `/update`, `/update/identity`, `/restart`, `/exit`, `/close`, `/ws`.
- **General Settings (`sys_setting`):** `language`, `autoBrightness`, `brightness`, `nightBrightness`, `isNightMode`, `nightBeginHour`/`Minute`, `nightEndHour`/`Minute`, `showDurationSpeed`, `showScrollSpeed`, `timezone` (including `Auto Timezone`), `timeStyle` (`HH:mm` / `HH:mm:ss`), `dateFormat` (`MM/DD` / `DD/MM`), `showWeek`, `isSundayFirstday`.
- **App Settings (`app_switch`):** Toggles for `isTime`, `isDate`, `isWeather`, `isIndoorTemp`, `isBilibili`, `isWeibo`, `isYoutube`, `isDouyin`, `isScoreBoard`, `isChronograph`, `isTomatoClock`, `isBattery`, `isTheMatrix`, `isAwtrixSimulator`, `isShowIp`, plus per-app parameters (`cityCode`, UIDs, YouTube API key, colors, animations, `awtrixServer`, `awtrixPort`).
- **Config Storage:** Saved via Arduino `Preferences` under NVS namespace `PCDA` (`/PCDA_DD`, `/PCDA_UD`, `/PCDA_CD`, `/PCDA_AS`, `/PCDA_SYS`) and `/APPLIST` in SPIFFS.

### 1.8 Temperature-Unit Handling & Weather-Provider Integration

- **Weather Provider:** Hardcoded exclusively to **`http://d1.weather.com.cn/sk_2d/<cityCode>.html`** (`www.weather.com.cn`, China Meteorological Administration). No alternative international weather provider (OpenWeatherMap, Open-Meteo, WeatherAPI, etc.) exists in the binary.
  - Note: SPIFFS contains `01801` and `USMA0499`, indicating a US ZIP / Weather.com location code was entered, which `d1.weather.com.cn` does not natively resolve.
- **Temperature-Unit Handling:**
  - **No user-facing Celsius/Fahrenheit (`°C` / `°F`) toggle or unit configuration key exists** in `sys_setting` or `app_switch`.
  - The only `C° / F°` string in the binary (`<dt>Temperature</dt><dd>{1} C&deg; / {2} F&deg;</dd><dt>Hall</dt><dd>{3}</dd>`) is standard WiFiManager `/info` diagnostic output for the ESP32's internal die temperature sensor, not the clock display or weather app.
  - Weather/sensor display format strings (`%d%c`, `%d%%`, `%.1f kPa`, `%d AQI`) sit adjacent to `AppWeather` and `d1.weather.com.cn` (which reports temperatures in Celsius).

---

## 2. Likely Findings

- **JSON Parsing:** Likely uses `ArduinoJson` (evidenced by JSON error messages `ERROR!!! Time Json Parse Failed!`, `ERROR!!! AppWeather Parse Failed!`, and `null`/`true`/`false` tokens near `MatrixInfo`).
- **MQTT Client:** Likely uses `PubSubClient` (or a similar lightweight MQTT client) for the AWTRIX simulator (`@matrixClient`, `MQTT`, `SUBSCRIBE`, `UNSUBSCRIBE`, `awtrixmatrix/#`, default port hint `@7001`).
- **OTA Library:** The `/update/identity` + `{"id": "...", "hardware": "ESP32"}` + `MD5 parameter missing` string set strongly matches **AsyncElegantOTA**.
- **Firmware Lineage:** The `PixForce_` prefix alongside `Ulanzi Pixel Clock` / `U-CLOCK` and `Dot2D` suggests the factory firmware is based on or derived from a PixForce / Dot2D ESP32 pixel-clock codebase customized for Ulanzi.
- **Indoor Temperature Display Unit:** Because no Fahrenheit conversion setting or unit key exists in the configuration schema, both `AppWeather` and `isIndoorTemp` very likely render temperatures in **Celsius only**.

---

## 3. Unknowns (Not Verifiable From Static Strings/Headers Alone)

- **Exact Vendor Firmware Version String:** `------Firmware Version : %s` and `v1.1` exist in DROM, but the exact runtime value printed for `%s` (whether `v1.1` or a formatted number) was not verified without executing or disassembling the boot routine.
- **Exact Non-LED GPIO Pinout & I2C Addresses:** While the LED matrix data pin (**GPIO 32**, GRB) is verified from the FastLED template signature, the exact GPIO pins for the 3 buttons, buzzer, LDR/battery ADC channels, and I2C bus (SDA/SCL), as well as the exact part numbers of the RTC and temperature/humidity sensors (e.g., SHTC3 vs. SHT30, DS1307 vs. RX8025), are not named in ASCII strings.
- **Exact Matrix Wiring Topology:** FastLED confirms 1-wire clockless WS2812-style protocol on GPIO 32, but serpentine vs. progressive pixel ordering and origin corner require hardware verification or rendering-code inspection.
- **WebSocket `/ws` Binary/JSON Protocol:** `/ws` and CRC error strings exist, but the exact command framing was not reverse-engineered.
- **eFuse Security State:** Confirmed flash is unencrypted, but exact eFuse bits (e.g., JTAG disable, flash voltage eFuse vs. strapping pin) were not read via `espefuse summary`.

---

## 4. Tools and Commands Used

All analysis was performed offline using the project's isolated Python environment (`c:\projects\TickedOff\.venv`, Python `3.15.3`, `esptool v5.7.0`) and read-only Python scripts stored in temporary scratch space:

1. **Image & Partition Table Parsing:** Python script reading `backups/tc001_factory_original.bin` (`rb`) to verify SHA-256, scan `0xE9` image headers, parse the `0x8000` partition table + MD5, parse `esp_app_desc_t` (`0xABCD5432`), and inspect `otadata` slots.
2. **ESP32 Image Verification (`esptool v5.7.0`):**
   ```powershell
   .\.venv\Scripts\python.exe -m esptool --chip esp32 image-info <scratch>\bootloader.bin
   .\.venv\Scripts\python.exe -m esptool --chip esp32 image-info <scratch>\app0.bin
   ```
3. **Partition & String Inspection:** Read-only Python scripts scanning NVS namespaces/key names (with credential values redacted), SPIFFS ASCII strings, and categorized DROM ASCII strings (`URLs`, `MQTT`, `OTA`, `WebServer`, `Wi-Fi`, `Temperature/Weather/Sensors`, `Libraries/Source Paths`).

---

## 5. Implications for Building Replacement Software (`TickedOff`)

1. **Unrestricted Custom Firmware Development:** Flash encryption is off, Secure Boot is not enforced, and `esptool` communicates cleanly over `COM3` with automatic RTS/DTR reset. The verified 4 MB backup allows full restoration to stock at any time.
2. **Standard 4 MB ESP32 Toolchain Compatibility:** The device runs a standard `ESP32-D0WD` (`40MHz`, `4MB` DIO flash) and already uses the standard Arduino-ESP32 `min_spiffs` layout (`1,920 KB` x 2 OTA slots + `192 KB` SPIFFS + `20 KB` NVS). Replacement firmware can target modern **PlatformIO / Arduino-ESP32** or **ESP-IDF** cleanly, with room for dual-slot OTA updates and/or LittleFS web assets.
3. **Verified LED Matrix Baseline:** FastLED `ClocklessController` on **GPIO 32** (`GRB`) gives an immediate starting point for bring-up; remaining peripherals (buttons, buzzer, I2C RTC + temp/humidity sensor, LDR, battery ADC) should be verified via a minimal non-destructive hardware probe / I2C bus scan (or community TC001 pinout cross-checked on hardware) before building the full app.
4. **Why Stock Firmware Falls Short (Direct Requirements for `TickedOff`):**
   - **Weather is China-only:** Hardcoded to `d1.weather.com.cn` with no international provider support -> replacement firmware should support an open, global provider (e.g., Open-Meteo, no API key required, or configurable OpenWeatherMap).
   - **No Fahrenheit / Unit Selection:** Stock firmware lacks any `°C`/`°F` preference -> `TickedOff` should make temperature units (and 12h/24h time, locale, timezone via POSIX TZ / NTP) first-class settings.
   - **Aging SDK & Brittle Time Sync:** Stock relies on Arduino-ESP32 v1.0.6 (2021, ESP-IDF v3.3.5) and HTTP `worldtimeapi.org` / `vv.video.qq.com` -> replacement should use standard SNTP (`pool.ntp.org`) with POSIX timezone rules and modern TLS/mbedTLS.
   - **Local-First & Maintainable OTA:** Keep local web UI + mDNS (`clock.local` or custom hostname) + clean local OTA upload (and optional MQTT/Home Assistant integration), with zero mandatory cloud dependencies.
