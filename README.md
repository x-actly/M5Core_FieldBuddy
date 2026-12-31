<div align="center">

<a href="https://x-actly.github.io/M5Core_FieldBuddy/"><img src="docs/img/hero.gif" alt="FieldBuddy: leave the laptop at home, your CoreS3 handles the field work" width="100%"></a>

**A wireless Bluetooth bridge to Betaflight for your phone, tablet or laptop, and a pocket-sized FPV field companion.<br>Runs on the M5Stack CoreS3 / CoreS3 SE.**

[![Web-Flasher & Live Tour](https://img.shields.io/badge/Web--Flasher_%26_Live_Tour-Open_Now-38BDF8?style=for-the-badge&logo=googlechrome&logoColor=070B12)](https://x-actly.github.io/M5Core_FieldBuddy/)
[![Firmware](https://img.shields.io/badge/Firmware-v2.26.0-0C2D48?style=for-the-badge&labelColor=121820&color=38BDF8)](https://x-actly.github.io/M5Core_FieldBuddy/#flash)
[![Hardware](https://img.shields.io/badge/Hardware-M5Stack_CoreS3_SE-22C55E?style=for-the-badge&labelColor=121820)](https://openelab.de/products/m5stack-cores3-se)
[![Languages](https://img.shields.io/badge/Languages-EN_%7C_DE_%7C_ES_%7C_ZH-A78BFA?style=for-the-badge&labelColor=121820)](https://x-actly.github.io/M5Core_FieldBuddy/)

[Video](#watch-the-video) · [Bluetooth Bridge](#bluetooth-bridge-for-betaflight) · [Menus](#the-menus) · [Quad Diagnostics](#quad-diagnostics) · [Eyes](#a-buddy-with-personality) · [Web UI](#web-ui) · [Hardware](#hardware-needed) · [Install](#install--update) · [Help](#help--support) · [Build](#build-from-source-platformio)

</div>

---

## Why FieldBuddy?

Many FPV drones have no built-in Bluetooth. Changing one setting in Betaflight at the field then means carrying a laptop or fiddling with phone OTG adapters.

With **FieldBuddy**, you plug your quad into a CoreS3 with a short USB-C cable and open Betaflight on your phone, tablet or laptop over Bluetooth. Many everyday jobs don't even need the phone: bind your receiver, warm up the GPS, check the weather or save your Blackbox logs right on the touchscreen.

<table>
  <tr>
    <td width="33%"><img src="docs/img/photo-quad.jpg" alt="FieldBuddy connected to a small FPV quad by USB-C" width="100%"></td>
    <td width="33%"><img src="docs/img/photo-menu.jpg" alt="FieldBuddy on its stand showing the main menu" width="100%"></td>
    <td width="33%"><img src="docs/img/photo-desk.jpg" alt="FieldBuddy on its stand showing animated eyes" width="100%"></td>
  </tr>
  <tr>
    <td align="center"><strong>Connected to a quad</strong></td>
    <td align="center"><strong>Main menu</strong></td>
    <td align="center"><strong>Idle on the workbench</strong></td>
  </tr>
</table>

> **Try it before you flash:** the [interactive display tour](https://x-actly.github.io/M5Core_FieldBuddy/#tutorial) lets you click through the menus in your browser.

---

## Watch the Video

<div align="center">
<a href="https://www.youtube.com/watch?v=sbPad-Xm6a0"><img src="docs/img/video-play.jpg" alt="Watch on YouTube: Betaflight without a laptop, with FieldBuddy" width="80%"></a>
<br><sub>Plug in, connect by Bluetooth, use Betaflight wirelessly. About 90 seconds on YouTube.</sub>
</div>

---

## Bluetooth Bridge for Betaflight

FieldBuddy gives any quad with a USB port wireless access to Betaflight, even if its flight controller has no Bluetooth.

```mermaid
flowchart LR
    A["Quad<br>flight controller"] <-->|USB-C cable| B["FieldBuddy<br>CoreS3"]
    B <-->|Bluetooth LE| C["Betaflight App<br>phone, tablet or laptop"]
```

1. Plug your quad into FieldBuddy by USB-C and open **Bridge**. If no flight pack is connected, turn on **5V OTG OUT**.
2. Open the Betaflight App: the Android app, or [app.betaflight.com](https://app.betaflight.com) in a browser with Web Bluetooth such as Chrome or Edge.
3. Choose Bluetooth, pick **`FieldBuddy`** and connect. Now you can change settings as if the quad were plugged in directly.

While the app is connected, FieldBuddy leaves the flight controller to it: Quad Diagnostics and Blackbox saving on the device wait until you disconnect. Wi-Fi can pause automatically so it doesn't disturb the Bluetooth link.

---

## The Menus

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/img/screen-menu.png" alt="FieldBuddy main menu with six tiles" width="100%"><br>
      <strong>Main Menu</strong><br>
      FieldBuddy boots straight into it. Every tool is one tap away, and the tiles already show live values such as satellites and flight weather.
    </td>
    <td width="50%" valign="top">
      <img src="docs/img/screen-bridge.png" alt="Bridge screen with flight controller and Bluetooth status" width="100%"><br>
      <strong>Bridge</strong><br>
      Plug in your quad by USB-C and use Betaflight wirelessly from your phone, tablet or laptop. ELRS Bind, Quad Diagnose and 5V OTG power sit right at the bottom.
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/img/screen-gps.png" alt="GPS warm-up screen with satellites and HDOP" width="100%"><br>
      <strong>GPS Warm-Up</strong><br>
      Lock satellites before you plug in a flight pack. Keeps running in the background while you use other menus.
    </td>
    <td width="50%" valign="top">
      <img src="docs/img/screen-weather.png" alt="Flight weather screen with rating, wind and forecast" width="100%"><br>
      <strong>Flight Weather</strong><br>
      Wind, gusts, rain and a clear verdict: <code>FLY OK</code>, <code>WINDY</code> or <code>WARNING</code>. Free Open-Meteo data, no account needed.
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/img/screen-blackbox.png" alt="Blackbox download to MicroSD with progress bar" width="100%"><br>
      <strong>Blackbox to MicroSD</strong><br>
      Save your logs right after landing, without a laptop. Earlier flights are never overwritten, and you get a warning before erasing unsaved logs.
    </td>
    <td width="50%" valign="top">
      <img src="docs/img/screen-wifi.png" alt="Wi-Fi screen with off, hotspot and network modes" width="100%"><br>
      <strong>Wi-Fi</strong><br>
      Open a hotspot at the field or join your Wi-Fi at home. Switch at any time without a reboot.
    </td>
  </tr>
</table>

**Also on board:** `System` holds Display & Idle, Audio, Telemetry and SD-Card settings. The built-in speaker plays signals for GPS fix, ELRS bind, finished downloads and low battery.

---

## Quad Diagnostics

Find out why your quad won't arm, or whether it survived the last crash. The diagnostics never spin a motor, so your props can stay on.

<table>
  <tr>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag.png" alt="Quad Diagnose menu" width="100%"><br>
      <strong>Six tools in one place</strong><br>
      Open it from Bridge with <code>DIAGNOSE</code>.
    </td>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag-preflight.png" alt="Pre-flight check showing blocked arming" width="100%"><br>
      <strong>Pre-Flight Check</strong><br>
      Shows why your quad won’t arm, plus LiPo, VTX and flash status.
    </td>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag-rc.png" alt="Live RC channel bars" width="100%"><br>
      <strong>RC &amp; Modes</strong><br>
      Live stick positions and active Betaflight modes.
    </td>
  </tr>
  <tr>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag-gyro.png" alt="Artificial horizon and gyro noise" width="100%"><br>
      <strong>Crash Check</strong><br>
      Horizon, alignment and gyro noise after a hard landing.
    </td>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag-profiles.png" alt="PID and rate profile switcher" width="100%"><br>
      <strong>Profiles</strong><br>
      Switch PID and rate profiles without a reboot.
    </td>
    <td width="33%" valign="top">
      <img src="docs/img/screen-diag-uart.png" alt="UART overview" width="100%"><br>
      <strong>UART &amp; Setup</strong><br>
      See which UART does what, plus ESC protocol and loop rate.
    </td>
  </tr>
</table>

The sixth tool, **Acc Calibration**, works with one tap from the same menu.

---

## A Buddy with Personality

When idle, FieldBuddy turns into a pair of animated eyes. One look tells you how it's doing, and what the weather is like.

<img src="docs/img/eyes-moods.gif" alt="Animated eyes: ready, charging, quad connected, sunny, rain, snow, snooze and low battery" width="100%">

Choose from **7 eye designs** and **6 colors** under `System → Display & Idle`. The eyes even follow the progress of a firmware update.

<img src="docs/img/eyes-designs.gif" alt="The seven eye designs and the firmware update animation" width="100%">

---

## Web UI

Turn on Wi-Fi and open **`http://fieldbuddy.local`**. Download `.BBL` files for **Betaflight Autotune** or your own PID tuning, change settings on a bigger screen, or update the firmware wirelessly.

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/img/web-dashboard.png" alt="Web UI dashboard on desktop" width="100%"><br>
      <strong>Dashboard</strong><br>
      Live telemetry and quick actions.
    </td>
    <td width="50%" valign="top">
      <img src="docs/img/web-diagnostics.png" alt="Web UI quad diagnostics on desktop" width="100%"><br>
      <strong>Quad Diagnostics</strong><br>
      All six tools on one page.
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/img/web-gps.png" alt="Web UI satellite list on desktop" width="100%"><br>
      <strong>GPS Satellites</strong><br>
      Signal strength for every satellite.
    </td>
    <td width="50%" valign="top">
      <img src="docs/img/web-settings.png" alt="Web UI system settings on desktop" width="100%"><br>
      <strong>Display &amp; System</strong><br>
      Settings and a live resource monitor.
    </td>
  </tr>
</table>

It works just as well on your phone:

<table>
  <tr>
    <td width="25%" valign="top">
      <img src="docs/img/phone-dashboard.png" alt="Web UI dashboard on a phone" width="100%"><br>
      <strong>Dashboard</strong>
    </td>
    <td width="25%" valign="top">
      <img src="docs/img/phone-weather.png" alt="Web UI flight weather on a phone" width="100%"><br>
      <strong>Flight Weather</strong>
    </td>
    <td width="25%" valign="top">
      <img src="docs/img/phone-blackbox.png" alt="Web UI Blackbox page on a phone" width="100%"><br>
      <strong>Blackbox</strong>
    </td>
    <td width="25%" valign="top">
      <img src="docs/img/phone-gps.png" alt="Web UI GPS page on a phone" width="100%"><br>
      <strong>GPS</strong>
    </td>
  </tr>
</table>

<sub>The touchscreen supports English, German, Spanish and Chinese. The Web UI follows that setting in English or German. Except for the photos, all pictures on this page are rendered from the display tour and the Web UI with sample data.</sub>

---

## All Features in Detail

<details>
<summary><strong>Show the full feature list</strong></summary>

<br>

| Screen / Feature | How you use it in practice |
| :--- | :--- |
| **Main Menu & Bridge** | Boots straight into the **Main Menu** (`Bridge`, `Blackbox`, `Weather`, `GPS`, `Wi-Fi`, `System` — with `Display & Idle`, `Audio`, `Telemetry` & `SD-Card` neatly grouped inside `System`). Inside **Bridge**, plug in your quad via USB-C and immediately see Betaflight version, board target, MCU chip, and live stats, with one-tap **`ELRS BIND`**, **`DIAGNOSE`**, and **`5V OTG OUT`** right at the bottom. |
| **Bluetooth Bridge** | Connects the Betaflight App on a phone, tablet or laptop to your flight controller over Bluetooth LE (Nordic UART Service, MSP). No Bluetooth module on the quad needed. |
| **One-Tap ELRS Bind** | Hit **`ELRS BIND`** right on the home screen to put SPI-ELRS or serial CRSF/ELRS receivers straight into bind mode (via official `MSP2_BETAFLIGHT_BIND`, no CLI or FC reboot needed) — with **live bind confirmation** once the radio link comes up. |
| **5V OTG Power** | No LiPo plugged into the quad yet? Toggle **`5V OTG OUT`** to power the flight controller directly from the CoreS3 battery. Always boots **OFF** and blocks itself if external 5V is detected. |
| **GPS Warm-Up** | Accessible straight from the Main Menu (showing live satellite counts whenever warm-up is running). Lock satellites before your flight pack or VTX heats up — tracks live and peak satellite counts (`Max`), HDOP, packets, altitude (only once a real 3D fix is locked), timer, and FC temperature, and keeps running in the background when you return to Bridge. In the **Web UI**, view a full **Betaflight-style satellite breakdown** (`MSP_GPSSVINFO`) with GNSS constellation badges (`GPS`, `Galileo`, `GLONASS`, `BeiDou`), per-satellite C/N0 signal bars (dBHz), lock/used status, coordinates, speed, and packet error stats. |
| **Flight Weather (Open-Meteo)** | Right in the Main Menu — shows weather icon, temperature, **FPV flight rating** (`FLY OK` / `WINDY` / `WARNING`), wind speed & compass direction, gusts, rain probability/precipitation, and a **3-hour forecast** (4-hour in the Web UI). Auto-updates every 20 minutes via free, keyless **Open-Meteo** when joined to Wi-Fi with internet and keeps the last reading cached offline. Send your flying spot from the **Web UI** via city/ZIP search, manual Lat/Lon, **one-click copy from your quad's GPS**, or browser location (saved in NVS). |
| **Blackbox → MicroSD** | Save your FC's onboard Dataflash directly to `/blackbox/` without ever overwriting earlier flights, while keeping live FC temperature on screen. File names carry number, date and quad name, e.g. `BF_0013_2026-12-31_Pavo20.BBL`. Transfer logs wirelessly via the Web UI for **Betaflight Autotune** or **rate & PID tuning**. |
| **Quad Diagnostics (Touchscreen & Web UI)** | 100% props-on-safe pre-flight suite right from Bridge (**`DIAGNOSE`**) and in the Web UI with 6 dedicated tools: **Pre-Flight Traffic Light & Arming Blockers** (`MSP_STATUS_EX` in plain text + sensor/LiPo/VTX Pit-Mode/Dataflash checks), **Live RC Stick & Betaflight Mode Monitor** (`MSP_RC` + `MSP_BOXIDS`), **Crash Check** (live artificial horizon, roll/pitch/yaw alignment & gyro rest-noise check), **1-Tap Accelerometer Calibration** (`MSP_ACC_CALIBRATION`), **PID & Rate Profile Viewer/Switcher** (1–3 / 1–4 saved without reboot), and a **UART & Setup Overview** (ESC protocol, PID loop rate, RX provider, and per-UART port map). |
| **Audio, Field Alerts & Buddy Voice** | Uses the CoreS3 SE's built-in 1 W speaker (`AW88298`) via a zero-blocking Core-0 sequencer with its own **Audio** settings menu on both touchscreen and Web UI (**Volume:** `OFF / LOW / MED / HIGH`, plus separate toggles for **Field Signals**, **Buddy Voice**, and **Touch Clicks**, plus 6 live preview buttons in the Web UI). Plays helpful acoustic cues for **GPS 3D-Fix & target sats**, **ELRS bind result**, **Blackbox done**, **Acc calibration**, **1–4 Betaflight-style PID/Rate profile pips**, FC/BLE connect, low battery, and OTA completion — plus WALL-E-style chirps for boot, shutdown, snooze wake, charging, and all 8 emotions (auto-muted in 3-min snooze). |
| **Desktop & Mobile Web UI** | Switch Wi-Fi live without rebooting: **OFF** (max battery), **Hotspot** (`FieldBuddy` / `fieldbuddy`, customizable → `http://192.168.4.1`), or **Join Wi-Fi** (scan & enter password right on the CoreS3 touchscreen → `http://fieldbuddy.local`). Mirrors every touchscreen control plus **Flight Weather**, **Live CoreS3 Resource Monitor** (CPU/loop load, RAM/Heap, PSRAM, Flash, ESP32-S3 die temp, VBAT/VBUS/OTG, Wi-Fi RSSI & uptime), **Eyes & Behavior** settings (7 eye designs, 6 colors, speed, icon/mood toggles, 180° display rotation, 5V OTG auto-off), clickable **fullscreen Emotions**, SD file downloads, and wireless **Web-OTA** firmware updates with synced animated flashing eyes. |
| **MicroSD & Live Diagnostics** | Automatic SPI clock fallback, on-device **FAT32 formatting** (with confirmation prompt), BLE-deferred SD flushing (zero SPI stalls during active Betaflight sessions), and rich diagnostics (**BLE HCI disconnect reasons**, last-8 MSP trace, USB transfer errors, VBUS/VBAT/heap/loop-stall metrics) saved to `/logs/bridge.log` and viewable live in the Web UI even without an SD card. Includes an automatic **Pause Wi-Fi during BLE session** toggle (default ON) to eliminate 2.4 GHz radio contention while tuning. |
| **Idle Mode, Weather Eyes & 3-Min Snooze** | Configurable right on the CoreS3 under **System → Display & Idle**. On the bench, FieldBuddy switches to expressive animated eyes (default **30 s**, configurable `10s / 30s / 60s / OFF`) with **7 switchable eye designs** (**Smooth**, **LED-Matrix**, **Analog-FPV CRT**, **Neon-Outline**, **FPV-HUD Camera Optics**, **Expressive Pupils (WALL-E)**, **Dot-Matrix**), **6 base colors**, and optional **live weather effects** (sunglasses on sunny days, falling raindrops, thunderstorm lightning, drifting snowflakes, and wind streaks across all 7 styles). Eyes reflect battery & charging state (happy green while charging via USB or wireless base, thoughtful in the Web UI when an FC is connected, yellow/orange-red warnings on low battery, and pulsing `%` + auto-dim at ≤ 5%), play a **battery-aware boot wink**, **sleepy snooze wake-up**, **animated firmware-flashing eyes** (eyes track progress with falling data sparks and celebrate with green sparkles before rebooting — synced across CoreS3, Web UI, and Web-Flasher), and clean **~1 s power-button** or Web UI shutdown, and support **8 interactive fullscreen emotions** (`6s / 15s / 30s / ∞`) from the Web UI. When **Wi-Fi is active**, animated color-coded Wi-Fi arcs appear above the eyes (**purple** = Hotspot, **green** = joined Wi-Fi, **amber** = connecting) while staying awake so the Web UI remains fast. Active **GPS Warm-Up** keeps the display awake. |

</details>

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
4. When asked **“Erase device”**: leave it **unticked** for updates (keeps Wi-Fi, weather location & all settings), tick it for a first install or a fresh start.

> **Tip when re-flashing via USB:** Because the USB-C port runs in Host mode listening for your flight controller during normal use, hold the **side Reset button for ~2–3 seconds** until the **green LED** lights up (Download Mode) before clicking flash.

### Option 2: Wireless Update (Web-OTA)
Once FieldBuddy is installed, you don't even need a USB cable for future updates:
1. On the CoreS3, open **Menu → Wi-Fi** and enable **Hotspot** or join your **Wi-Fi**.
2. Open **`http://fieldbuddy.local`** (or the IP shown on screen) in your browser.
3. Under **Wi-Fi & OTA**, upload the versioned OTA binary (`docs/firmware/fieldbuddy-cores3-ota-v2.26.0.bin`, or download it directly from the [Web-Flasher](https://x-actly.github.io/M5Core_FieldBuddy/#flash)).

---

## Help & Support

* **Questions and setup help:** ask in [Discussions](https://github.com/x-actly/M5Core_FieldBuddy/discussions/categories/q-a)
* **Something is broken:** [report a bug](https://github.com/x-actly/M5Core_FieldBuddy/issues/new?template=bug_report.yml)
* **Ideas and feature requests:** share them under [Ideas](https://github.com/x-actly/M5Core_FieldBuddy/discussions/categories/ideas)

English and German are both welcome. Everything there is public, so remove Wi-Fi names and location coordinates from logs and screenshots first.

---

## Build From Source (PlatformIO)

```bash
pio run
```

This compiles the firmware and automatically generates all versioned Web-Flasher & Web-OTA artifacts inside `docs/firmware/`:
* `docs/firmware/fieldbuddy-cores3-merged-v<version>.bin` — full ESP32-S3 flash image (`0x0`, for manual flashing with esptool; **resets all settings**)
* `docs/firmware/fieldbuddy-cores3-{boot,otadata}-v<version>.bin` — small parts used by the Web-Flasher so USB updates keep your settings
* `docs/firmware/fieldbuddy-cores3-ota-v<version>.bin` — standalone app binary for wireless Web-OTA
* `docs/manifest_{en,de,es,zh}.json` — per-language ESP Web Tools manifests

To test the Web-Flasher locally on Windows:
```powershell
.\start_webflasher.ps1
```

To render the pictures in this README again after UI changes (needs Node 22+, Google Chrome and ffmpeg):
```bash
node scripts/gen_readme_images.mjs
```

---

## License

FieldBuddy is free software under the [GNU General Public License v3.0](LICENSE). You may use, change and share it. If you distribute a modified version, you must publish its source code under the same license.

The libraries and fonts it uses keep their own licenses, listed in [licenses/](licenses/README.md).

---

<div align="center">
<sub>FieldBuddy is an independent open-source project for the M5Stack CoreS3, compatible with Betaflight / MSP flight controllers.<br>Not affiliated with or endorsed by Betaflight.</sub>
</div>
