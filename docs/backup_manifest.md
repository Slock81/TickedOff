# Ulanzi TC001 Factory Flash Backup Manifest

Date: 2026-12-31

## 1. Target Hardware

- **Device:** Ulanzi TC001
- **Chip:** `ESP32-D0WD` (revision `v1.1`)
- **MAC Address:** `84:1f:e8:bc:59:24`
- **Flash Size:** `4MB` (`0x400000` bytes; Manufacturer `46`, Device `4016`, `3.3V`)
- **Serial Port:** `COM3` (`USB-SERIAL CH340`)
- **Tool:** `esptool v5.7.0` (`c:\projects\TickedOff\.venv`)

## 2. Security Information Check

Command executed:

```powershell
.\.venv\Scripts\python.exe -m esptool --chip esp32 --port COM3 --baud 115200 --before default-reset --after hard-reset get-security-info
```

Result:

```text
ERROR: A fatal error occurred: Failed to get security info (result was FF00: Command not implemented)
```

> **Note:** The `GET_SECURITY_INFO` ROM command is not implemented on the original `ESP32` (`ESP32-D0WD`) silicon; it applies to newer Espressif chips (ESP32-S2/S3/C3, etc.). On `ESP32`, read-only eFuse security flags (Flash Encryption / Secure Boot) can be inspected with `espefuse summary` if needed.

## 3. Factory Flash Backup Procedure

1. Created `backups\` directory (and added `backups/` to `.gitignore` so binary backups are never committed to Git).
2. Read the complete 4 MB SPI flash (`0x0` to `0x400000`):

```powershell
.\.venv\Scripts\python.exe -m esptool --chip esp32 --port COM3 --baud 460800 --before default-reset --after hard-reset read-flash 0x0 0x400000 c:\projects\TickedOff\backups\tc001_factory_original.bin
```

3. `esptool` output summary:
   - Connected at `115200` baud, loaded RAM-only stub flasher, switched to `460800` baud.
   - `Read 4194304 bytes from 0x00000000 in 100.9 seconds (332.4 kbit/s) to 'c:\projects\TickedOff\backups\tc001_factory_original.bin'.`
   - `Hard resetting via RTS pin...` (exit code `0`).

## 4. Verification & Checksum

Verified with PowerShell (`Get-Item` and `Get-FileHash -Algorithm SHA256`):

| Field | Value |
| --- | --- |
| **Backup File** | `backups/tc001_factory_original.bin` |
| **Expected Size** | `4,194,304` bytes (`0x400000`) |
| **Actual Size** | `4,194,304` bytes (`4.00 MB`) |
| **SHA-256** | `DE43190C7482EE8845974AA0029BB6D9B83F7D722AC2890C32DF1D3FA98E6D7B` |
| **Git Status** | Excluded via `.gitignore` (`backups/`) |
