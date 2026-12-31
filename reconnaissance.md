# Ulanzi TC002 Hardware Reconnaissance

Date: 2026-12-31

## 1. Workspace & Tooling Environment

- **Project Path:** `c:\projects\TickedOff`
- **Existing Repository Contents:** `.git/`, `LICENSE` (MIT, 2026 Sean), `README.md`
- **Notes:** No `.gitignore` is present yet (`.venv/` was created locally and should be ignored before committing). `git` is not currently on `PATH`.
- **System Python:** `3.15.3` (`C:\Users\sloug\AppData\Local\Python\pythoncore-3.15-64\python.exe`)
- **Isolated Environment:** `c:\projects\TickedOff\.venv`
- **Flashing / Diagnostic Tool:** `esptool v5.7.0` (with `pyserial 3.5`)

## 2. Serial Connection

- **Interface:** USB-C via `USB-SERIAL CH340`
- **Port:** `COM3`
- **Baud Rate:** `115200`
- **Auto-Reset Behavior:** `--before default-reset` and `--after hard-reset` (RTS/DTR) worked automatically without manual button holds.

## 3. Commands Executed (Non-Destructive / Read-Only)

1. ROM-bootloader MAC & chip check (`--no-stub`):
   ```powershell
   .\.venv\Scripts\python.exe -m esptool --chip auto --port COM3 --baud 115200 --before default-reset --after hard-reset --no-stub read-mac
   ```
2. SPI flash & chip identification (RAM-only stub):
   ```powershell
   .\.venv\Scripts\python.exe -m esptool --chip auto --port COM3 --baud 115200 --before default-reset --after hard-reset flash-id
   ```

No erase, write, flash, or eFuse modification commands were executed.

## 4. Detected Hardware Summary

| Property | Value |
| --- | --- |
| **Chip Family** | `ESP32` |
| **Chip Model** | `ESP32-D0WD` |
| **Silicon Revision** | `v1.1` |
| **Features** | `Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None` |
| **Crystal Frequency** | `40MHz` |
| **Base MAC Address** | `84:1f:e8:bc:59:24` |
| **Flash Manufacturer ID** | `46` |
| **Flash Device ID** | `4016` |
| **Detected Flash Size** | `4MB` |
| **Flash Voltage** | `3.3V` (set by strapping pin) |

## 5. Raw `esptool` Output

### `read-mac` (`--no-stub`)

```text
esptool v5.7.0
Serial port COM3:
Connecting.........
Detecting chip type... ESP32
Connected to ESP32 on COM3:
Chip type:          ESP32-D0WD (revision v1.1)
Features:           Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None
Crystal frequency:  40MHz
MAC:                84:1f:e8:bc:59:24


MAC:                84:1f:e8:bc:59:24

Hard resetting via RTS pin...
```

### `flash-id`

```text
esptool v5.7.0
Serial port COM3:
Connecting.....
Detecting chip type... ESP32
Connected to ESP32 on COM3:
Chip type:          ESP32-D0WD (revision v1.1)
Features:           Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None
Crystal frequency:  40MHz
MAC:                84:1f:e8:bc:59:24

Uploading stub flasher...
Running stub flasher...
Stub flasher running.

Flash Memory Information:
=========================
Manufacturer: 46
Device: 4016
Detected flash size: 4MB
Flash voltage set by a strapping pin: 3.3V

Hard resetting via RTS pin...
```
