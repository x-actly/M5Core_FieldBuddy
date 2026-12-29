<div align="center">

# FieldBuddy

**Leave the laptop at home — your M5Stack CoreS3 handles the field work.**

A pocket-sized FPV field companion for the **M5Stack CoreS3 / CoreS3 SE** (compatible with Betaflight / MSP).

[![Live Web-Flasher & Interactive Tour](https://img.shields.io/badge/Web--Flasher_%26_Live_Tour-Open_Now-38BDF8?style=for-the-badge&logo=googlechrome&logoColor=070B12)](https://x-actly.github.io/M5Core_FieldBuddy/)
[![Firmware](https://img.shields.io/badge/Firmware-v2.25.0-0C2D48?style=for-the-badge&labelColor=121820&color=38BDF8)](https://x-actly.github.io/M5Core_FieldBuddy/#flash)
[![Hardware](https://img.shields.io/badge/Hardware-M5Stack_CoreS3_SE-22C55E?style=for-the-badge&labelColor=121820)](https://openelab.de/products/m5stack-cores3-se)
[![Languages](https://img.shields.io/badge/Languages-EN_%7C_DE_%7C_ES_%7C_ZH-A78BFA?style=for-the-badge&labelColor=121820)](https://x-actly.github.io/M5Core_FieldBuddy/)

</div>

---

## Why FieldBuddy?

Many FPV drones don't have built-in Bluetooth. Out at the field, that usually means hauling a laptop or wrestling with dangling phone OTG adapters just to tweak a setting in Betaflight.

**FieldBuddy** turns an **M5Stack CoreS3** into a small, handy field companion: plug your quad in with a short USB-C cable and connect wirelessly from your phone over Bluetooth. Everyday tasks work straight from the CoreS3 touchscreen — put your receiver into **ELRS bind mode**, **warm up your GPS** before plugging in a flight pack, check **live FPV flight weather** before heading out, or pull **Blackbox logs** onto a MicroSD card right after landing.

Whenever you want to grab those logs for a **Betaflight Autotune** or your own **PID & rate tuning**, turn on the built-in **Web Interface** — FieldBuddy can either host its own Wi-Fi hotspot in the field or join your existing home/workshop Wi-Fi so you can download `.BBL` files wirelessly to your phone, tablet, or PC.

> **Try it before you flash:** The [FieldBuddy Web-Flasher](https://x-actly.github.io/M5Core_FieldBuddy/) includes an **interactive CoreS3 display tour** where you can click through the menus right in your browser.

---

## What It Does at the Field

| Screen / Feature | How you use it in practice |
| :--- | :--- |
| **Main Menu & Bridge** | Boots straight into the **Main Menu** (`Bridge`, `Blackbox`, `Weather`, `GPS`, `Wi-Fi`, `System` — with `Display & Idle`, `Audio`, `Telemetry` & `SD-Card` neatly grouped inside `System`). Inside **Bridge**, plug in your quad via USB-C and immediately see Betaflight version, board target, MCU chip, and live stats, with one-tap **`ELRS BIND`**, **`DIAGNOSE`**, and **`5V OTG OUT`** right at the bottom. |
| **One-Tap ELRS Bind** | Hit **`ELRS BIND`** right on the home screen to put SPI-ELRS or serial CRSF/ELRS receivers straight into bind mode (via official `MSP2_BETAFLIGHT_BIND`, no CLI or FC reboot needed) — with **live bind confirmation** once the radio link comes up. |
| **5V OTG Power** | No LiPo plugged into the quad yet? Toggle **`5V OTG OUT`** to power the flight controller directly from the CoreS3 battery. Always boots **OFF** and blocks itself if external 5V is detected. |
| **GPS Warm-Up** | Accessible straight from the Main Menu (showing live satellite counts whenever warm-up is running). Lock satellites before your flight pack or VTX heats up — tracks live and peak satellite counts (`Max`), HDOP, packets, altitude (only once a real 3D fix is locked), timer, and FC temperature, and keeps running in the background when you return to Bridge. In the **Web UI**, view a full **Betaflight-style satellite breakdown** (`MSP_GPSSVINFO`) with GNSS constellation badges (`GPS`, `Galileo`, `GLONASS`, `BeiDou`), per-satellite C/N0 signal bars (dBHz), lock/used status, coordinates, speed, and packet error stats. |
| **Flight Weather (Open-Meteo)** | Right in the Main Menu — shows weather icon, temperature, **FPV flight rating** (`FLY OK` / `WINDY` / `WARNING`), wind speed & compass direction, gusts, rain probability/precipitation, and a **3-hour forecast** (4-hour in the Web UI). Auto-updates every 20 minutes via free, keyless **Open-Meteo** when joined to Wi-Fi with internet and keeps the last reading cached offline. Send your flying spot from the **Web UI** via city/ZIP search, manual Lat/Lon, **one-click copy from your quad's GPS**, or browser location (saved in NVS). |
| **Blackbox → MicroSD** | Save your FC's onboard Dataflash directly to `/blackbox/BF_XXXX.BBL` without ever overwriting earlier flights, while keeping live FC temperature on screen. Transfer logs wirelessly via the Web UI for **Betaflight Autotune** or **rate & PID tuning**. |
| **Quad Diagnostics (Touchscreen & Web UI)** | 100% props-on-safe pre-flight suite right from Bridge (**`DIAGNOSE`**) and in the Web UI with 6 dedicated tools: **Pre-Flight Traffic Light & Arming Blockers** (`MSP_STATUS_EX` in plain text + sensor/LiPo/VTX Pit-Mode/Dataflash checks), **Live RC Stick & Betaflight Mode Monitor** (`MSP_RC` + `MSP_BOXIDS`), **Crash Check** (live artificial horizon, roll/pitch/yaw alignment & gyro rest-noise check), **1-Tap Accelerometer Calibration** (`MSP_ACC_CALIBRATION`), **PID & Rate Profile Viewer/Switcher** (1–3 / 1–4 saved without reboot), and a **UART & Setup Overview** (ESC protocol, PID loop rate, RX provider, and per-UART port map). |
| **Audio, Field Alerts & Buddy Voice** | Uses the CoreS3 SE's built-in 1 W speaker (`AW88298`) via a zero-blocking Core-0 sequencer with its own **Audio** settings menu on both touchscreen and Web UI (**Volume:** `OFF / LOW / MED / HIGH`, plus separate toggles for **Field Signals**, **Buddy Voice**, and **Touch Clicks**, plus 6 live preview buttons in the Web UI). Plays helpful acoustic cues for **GPS 3D-Fix & target sats**, **ELRS bind result**, **Blackbox done**, **Acc calibration**, **1–4 Betaflight-style PID/Rate profile pips**, FC/BLE connect, low battery, and OTA completion — plus WALL-E-style chirps for boot, shutdown, snooze wake, charging, and all 8 emotions (auto-muted in 3-min snooze). |
| **Desktop & Mobile Web UI** | Switch Wi-Fi live without rebooting: **OFF** (max battery), **Hotspot** (`FieldBuddy` / `fieldbuddy`, customizable → `http://192.168.4.1`), or **Join Wi-Fi** (scan & enter password right on the CoreS3 touchscreen → `http://fieldbuddy.local`). Mirrors every touchscreen control plus **Flight Weather**, **Live CoreS3 Resource Monitor** (CPU/loop load, RAM/Heap, PSRAM, Flash, ESP32-S3 die temp, VBAT/VBUS/OTG, Wi-Fi RSSI & uptime), **Eyes & Behavior** settings (7 eye designs, 6 colors, speed, icon/mood toggles, 180° display rotation, 5V OTG auto-off), clickable **fullscreen Emotions**, SD file downloads, and wireless **Web-OTA** firmware updates with synced animated flashing eyes. |
| **MicroSD & Live Diagnostics** | Automatic SPI clock fallback, on-device **FAT32 formatting** (with confirmation prompt), BLE-deferred SD flushing (zero SPI stalls during active Betaflight sessions), and rich diagnostics (**BLE HCI disconnect reasons**, last-8 MSP trace, USB transfer errors, VBUS/VBAT/heap/loop-stall metrics) saved to `/logs/bridge.log` and viewable live in the Web UI even without an SD card. Includes an automatic **Pause Wi-Fi during BLE session** toggle (default ON) to eliminate 2.4 GHz radio contention while tuning. |
| **Idle Mode, Weather Eyes & 3-Min Snooze** | Configurable right on the CoreS3 under **System → Display & Idle**. On the bench, FieldBuddy switches to expressive animated eyes (default **30 s**, configurable `10s / 30s / 60s / OFF`) with **7 switchable eye designs** (**Smooth**, **LED-Matrix**, **Analog-FPV CRT**, **Neon-Outline**, **FPV-HUD Camera Optics**, **Expressive Pupils (WALL-E)**, **Dot-Matrix**), **6 base colors**, and optional **live weather effects** (sunglasses on sunny days, falling raindrops, thunderstorm lightning, drifting snowflakes, and wind streaks across all 7 styles). Eyes reflect battery & charging state (happy green while charging via USB or wireless base, thoughtful in the Web UI when an FC is connected, yellow/orange-red warnings on low battery, and pulsing `%` + auto-dim at ≤ 5%), play a **battery-aware boot wink**, **sleepy snooze wake-up**, **animated firmware-flashing eyes** (eyes track progress with falling data sparks and celebrate with green sparkles before rebooting — synced across CoreS3, Web UI, and Web-Flasher), and clean **~1 s power-button** or Web UI shutdown, and support **8 interactive fullscreen emotions** (`6s / 15s / 30s / ∞`) from the Web UI. When **Wi-Fi is active**, animated color-coded Wi-Fi arcs appear above the eyes (**purple** = Hotspot, **green** = joined Wi-Fi, **amber** = connecting) while staying awake so the Web UI remains fast. Active **GPS Warm-Up** keeps the display awake. |

---

## Hardware Needed

* **M5Stack CoreS3 SE** (ESP32-S3, capacitive touchscreen, built-in battery, MicroSD slot, USB-C OTG) — available e.g. at **[OpenELAB (M5Stack CoreS3 SE)](https://openelab.de/products/m5stack-cores3-se)**
* A short **USB-C data cable** (not a charge-only cable) to connect to your flight controller
* Optional: a **MicroSD card** (FAT32 — can also be formatted directly on the CoreS3) for Blackbox logs and debug logs

---

## Install & Update

### Option 1: Install Directly in Your Browser (Recommended)
1. Open **[https://x-actly.github.io/M5Core_FieldBuddy/](https://x-actly.github.io/M5Core_FieldBuddy/)** in **Google Chrome** or **Microsoft Edge**.
2. Pick your preferred device language (**English, Deutsch, Español, 中文**) in the top bar — and optionally pre-configure your **Wi-Fi network** or a **custom Hotspot name & password** right in your browser (100% local, nothing sent to any server).
3. Connect the CoreS3 via USB-C and click **Connect & Flash CoreS3**.

> **Tip when re-flashing via USB:** Because the USB-C port runs in Host mode listening for your flight controller during normal use, hold the **side Reset button for ~2–3 seconds** until the **green LED** lights up (Download Mode) before clicking flash.

### Option 2: Wireless Update (Web-OTA)
Once FieldBuddy is installed, you don't even need a USB cable for future updates:
1. On the CoreS3, open **Menu → Wi-Fi** and enable **Hotspot** or join your **Wi-Fi**.
2. Open **`http://fieldbuddy.local`** (or the IP shown on screen) in your browser.
3. Under **Wi-Fi & OTA**, upload the versioned OTA binary (`docs/firmware/fieldbuddy-cores3-ota-v2.25.0.bin`, or download it directly from the [Web-Flasher](https://x-actly.github.io/M5Core_FieldBuddy/#flash)).

---

## Build From Source (PlatformIO)

```bash
pio run
```

This compiles the firmware and automatically generates all versioned Web-Flasher & Web-OTA artifacts inside `docs/firmware/`:
* `docs/firmware/fieldbuddy-cores3-merged-v<version>.bin` — full ESP32-S3 flash image (`0x0`)
* `docs/firmware/fieldbuddy-cores3-ota-v<version>.bin` — standalone app binary for wireless Web-OTA
* `docs/manifest_{en,de,es,zh}.json` — per-language ESP Web Tools manifests

To test the Web-Flasher locally on Windows:
```powershell
.\start_webflasher.ps1
```

---

<div align="center">
<sub>FieldBuddy is an independent open-source project for the M5Stack CoreS3, compatible with Betaflight / MSP flight controllers.<br>Not affiliated with or endorsed by Betaflight.</sub>
</div>
