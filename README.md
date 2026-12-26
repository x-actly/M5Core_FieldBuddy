<div align="center">

# FieldBuddy

**Leave the laptop at home — your M5Stack CoreS3 handles the field work.**

A pocket-sized FPV field companion for the **M5Stack CoreS3 / CoreS3 SE** (compatible with Betaflight / MSP).

[![Live Web-Flasher & Interactive Tour](https://img.shields.io/badge/Web--Flasher_%26_Live_Tour-Open_Now-38BDF8?style=for-the-badge&logo=googlechrome&logoColor=070B12)](https://x-actly.github.io/M5Core_FieldBuddy/)
[![Firmware](https://img.shields.io/badge/Firmware-v2.14.1-0C2D48?style=for-the-badge&labelColor=121820&color=38BDF8)](https://x-actly.github.io/M5Core_FieldBuddy/#flash)
[![Hardware](https://img.shields.io/badge/Hardware-M5Stack_CoreS3_SE-22C55E?style=for-the-badge&labelColor=121820)](https://openelab.de/products/m5stack-cores3-se)
[![Languages](https://img.shields.io/badge/Languages-EN_%7C_DE_%7C_ES_%7C_ZH-A78BFA?style=for-the-badge&labelColor=121820)](https://x-actly.github.io/M5Core_FieldBuddy/)

</div>

---

## Why FieldBuddy?

Many FPV drones don't have built-in Bluetooth. Out at the field, that usually means hauling a laptop or wrestling with dangling phone OTG adapters just to tweak a setting in Betaflight.

**FieldBuddy** turns an **M5Stack CoreS3** into a small, handy field companion: plug your quad in with a short USB-C cable and connect wirelessly from your phone over Bluetooth. Everyday tasks work straight from the CoreS3 touchscreen — put your receiver into **ELRS bind mode**, **warm up your GPS** before plugging in a flight pack, or pull **Blackbox logs** onto a MicroSD card right after landing.

Whenever you want to grab those logs for a **Betaflight Autotune** or your own **PID & rate tuning**, turn on the built-in **Web Interface** — FieldBuddy can either host its own Wi-Fi hotspot in the field or join your existing home/workshop Wi-Fi so you can download `.BBL` files wirelessly to your phone, tablet, or PC.

> **Try it before you flash:** The [FieldBuddy Web-Flasher](https://x-actly.github.io/M5Core_FieldBuddy/) includes an **interactive CoreS3 display tour** where you can click through the menus right in your browser.

---

## What It Does at the Field

| Screen / Feature | How you use it in practice |
| :--- | :--- |
| **Bridge (Home Screen)** | Plug in your quad via USB-C and immediately see Betaflight version, board target, MCU chip, and live stats (FC temperature, LiPo voltage, CPU load, traffic). Connect your phone via Bluetooth to **`FieldBuddy`** — no cables hanging off your phone. |
| **One-Tap ELRS Bind** | Hit **`ELRS BIND`** right on the home screen to put SPI-ELRS or serial CRSF/ELRS receivers straight into bind mode (via official `MSP2_BETAFLIGHT_BIND`, no CLI or FC reboot needed) — with **live bind confirmation** once the radio link comes up. |
| **5V OTG Power** | No LiPo plugged into the quad yet? Toggle **`5V OTG OUT`** to power the flight controller directly from the CoreS3 battery. Always boots **OFF** and blocks itself if external 5V is detected. |
| **GPS Warm-Up** | Lock satellites before your flight pack or VTX heats up. Tracks live and peak satellite counts (`Max`), HDOP, packets, altitude (only once a real 3D fix is locked), timer, and FC temperature — and keeps running in the background when you return to Bridge. In the **Web UI**, view a full **Betaflight-style satellite breakdown** (`MSP_GPSSVINFO`) with GNSS constellation badges (`GPS`, `Galileo`, `GLONASS`, `BeiDou`), per-satellite C/N0 signal bars (dBHz), lock/used status, coordinates, speed, and packet error stats. |
| **Blackbox → MicroSD** | Save your FC's onboard Dataflash directly to `/blackbox/BF_XXXX.BBL` without ever overwriting earlier flights, while keeping live FC temperature on screen. Transfer logs wirelessly via the Web UI for **Betaflight Autotune** or **rate & PID tuning**. |
| **Desktop & Mobile Web UI** | Switch Wi-Fi live without rebooting: **OFF** (max battery), **Hotspot** (`FieldBuddy` / `fieldbuddy` → `http://192.168.4.1`), or **Join Wi-Fi** (scan & enter password right on the CoreS3 touchscreen → `http://fieldbuddy.local`). Mirrors every touchscreen control plus file downloads and wireless **Web-OTA** firmware updates. |
| **MicroSD & Debug Logs** | Automatic SPI clock fallback, on-device **FAT32 formatting** (with confirmation prompt), and optional `/logs/bridge.log` for troubleshooting. |
| **Idle Mode & 3-Min Snooze** | On the bench, FieldBuddy switches to expressive animated eyes (default **30 s**, configurable `10s / 30s / 60s / OFF`) that reflect its state (ice-blue when ready, happy green while charging via USB or wireless base, thoughtful in the Web UI when an FC is connected, yellow/red warnings on low battery, and pulsing `%` + auto-dim at ≤ 5%). Greets you on power-on with a **battery-aware wink**, wakes **sleepily** from 3-min snooze, and shuts down cleanly via **~1.5 s power-button hold** or the Web UI with a battery-adapted goodbye (cheerful nod-off when charged, heavy-eyed & exhausted when low on battery). When **Wi-Fi is active**, it switches to idle eyes using your configured timer with animated color-coded Wi-Fi arcs above the eyes (**purple** = Hotspot, **green** = joined Wi-Fi, **amber** = connecting) while staying awake so the Web UI remains fast. Active **GPS Warm-Up** keeps the display awake. |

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
1. On the CoreS3, open **Menu → System → Wi-Fi Web-UI** and enable **Hotspot** or join your **Wi-Fi**.
2. Open **`http://fieldbuddy.local`** (or the IP shown on screen) in your browser.
3. Under **Wi-Fi & OTA**, upload the versioned OTA binary (`docs/firmware/fieldbuddy-cores3-ota-v2.14.1.bin`, or download it directly from the [Web-Flasher](https://x-actly.github.io/M5Core_FieldBuddy/#flash)).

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
