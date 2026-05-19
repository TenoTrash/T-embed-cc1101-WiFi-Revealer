# WiFi-Revealer for LilyGo T-Embed CC1101

Port of [CardputerWiFiRevealer](https://github.com/TenoTrash/CardputerWiFiRevealer) by TenoTrash, adapted for the **LilyGo T-Embed CC1101** (ESP32-S3).

Scans nearby WiFi networks and cross-references them against a local potfile to reveal known passwords — all offline, on-device.

---

## Features

- 📡 WiFi network scanner with RSSI display
- 🔑 Offline password lookup from a local `.potfile` (wpa-sec format)
- 🟢 Cracked networks highlighted in green with dot indicator
- 📜 Scrollable list with auto-scrolling for long SSIDs
- 🖥️ Matrix-style splash screen on boot
- 🔄 Returns to [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) via long press

---

## Hardware

| Component | Details |
|---|---|
| Board | LilyGo T-Embed CC1101 |
| MCU | ESP32-S3 |
| Display | 1.9" IPS TFT ST7789V, 320×170 |
| Input | Rotary encoder + side button |
| Storage | microSD (FAT32, ≤32GB) |

---

## Controls

| Control | Action |
|---|---|
| Rotate encoder | Scroll up/down through network list |
| Press encoder | View credentials / go back |
| Hold side button 2s | Return to Launcher |

---

## Potfile Setup

Copy your potfile to the root of the microSD card as:

```
/wpa-sec.founds.potfile
```

Each line must follow the wpa-sec format:
```
BSSID:BSSID:SSID:PASSWORD
```

You can get your potfile from [wpa-sec.stanev.org](https://wpa-sec.stanev.org) after uploading captures.

> **SD Card requirements:** SanDisk recommended, FAT32 formatted, MBR partition scheme, max 32GB.

---

## Installation

This project is designed to be installed via **[bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)**.

### Build the binary

```bash
# Clone this repo and open in VS Code with PlatformIO
pio run
```

The binary will be at:
```
.pio/build/t_embed_cc1101/firmware.bin
```

### Install via Launcher

1. Flash [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) on your T-Embed CC1101
2. Copy `firmware.bin` to the SD card (rename it if you want, e.g. `WiFiRevealer.bin`)
3. From the Launcher, go to **SD → select the .bin → Install**
4. Done — Launcher stays as the bootloader and WiFi-Revealer is your installed app

---

## Building from source

**Requirements:**
- VS Code + PlatformIO extension
- Platform: `espressif32 @ 6.3.2` (Arduino-ESP32 2.0.14 — required for TFT_eSPI compatibility)

**Dependencies** (auto-installed by PlatformIO):
- `bodmer/TFT_eSPI @ ^2.5.43`

**TFT_eSPI configuration** is handled entirely via `build_flags` in `platformio.ini` — no manual file editing needed.

---

## Key differences from the original Cardputer version

| Aspect | M5 Cardputer (original) | T-Embed CC1101 (this port) |
|---|---|---|
| MCU | ESP32 | ESP32-S3 |
| Display library | M5GFX | TFT_eSPI |
| Input | Physical keyboard | Rotary encoder |
| Screen | 240×135 | 320×170 landscape |
| SD init | M5 internal | SPI manual (MOSI=9, MISO=10, SCLK=11, CS=13) |

---

## Credits

- Original project: [TenoTrash/CardputerWiFiRevealer](https://github.com/TenoTrash/CardputerWiFiRevealer)
- Launcher: [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)
- Ideas from: [7h30th3r0n3/Evil-M5Project](https://github.com/7h30th3r0n3/Evil-M5Project)

---

## License

MIT
