# FieldBuddy – Dein kleiner Helfer für FPV-Sessions (M5Stack CoreS3)

**FieldBuddy** verwandelt deinen **M5Stack CoreS3 / CoreS3 SE** in einen handlichen Begleiter für unterwegs. Viele FPV-Drohnen haben kein eigenes Bluetooth – statt am Flugfeld ständig einen Laptop mitzunehmen oder mit Kabeln am Smartphone zu hantieren, steckst du deinen Quad einfach per USB-C an den CoreS3 und verbindest dich kabellos per Bluetooth mit der Betaflight App.

Die wichtigsten Handgriffe erledigst du sogar direkt am Touchscreen:
- **Schneller Zugriff auf Betaflight per Bluetooth (`FieldBuddy`):** Drohne per USB-C anstecken, bei Bedarf ohne LiPo kurz über den CoreS3-Akku bestromen (`5V OTG`) und direkt vom Smartphone aus einstellen.
- **ELRS-Empfänger direkt binden:** Ein Tipp auf dem Startbildschirm schickt deinen Empfänger (SPI-ELRS oder serielles CRSF/ELRS) ohne CLI-Befehle in den Bind-Modus.
- **GPS am Boden vorwärmen:** Satelliten sammeln, bevor der Flugakku angesteckt wird – inkl. Live- & Maximal-Satellitenanzeige und FC-Temperatur. Läuft beim Zurückwechseln in die Bridge im Hintergrund weiter.
- **Blackbox auf MicroSD sichern & kabellos auswerten:** Zieh deine Blackbox-Logs nach dem Flug direkt auf die MicroSD-Karte (fortlaufend nummeriert als `/blackbox/BF_XXXX.BBL`, ohne alte Flüge zu überschreiben). Über das integrierte Webinterface holst du dir die Dateien danach kabellos auf Handy, Tablet oder PC – ideal für ein Betaflight Autotune oder eigenes Rate- und PID-Tuning.
- **Eigenes Webinterface (Desktop & Mobil):** Spannt unterwegs seinen eigenen WLAN-Hotspot (`FieldBuddy` / `fieldbuddy`) auf oder verbindet sich zu Hause mit deinem bestehenden WLAN (`http://fieldbuddy.local`). Darüber steuerst du alles wie am Touchscreen, lädst Blackbox- & Debug-Logs herunter und spielst Updates kabellos per Web-OTA ein.
- **Lebendiges Gesicht & 3-Minuten-Schlummermodus:** Im Leerlauf zeigt FieldBuddy akku-reaktive Augen (eisblau, fröhlich grün beim Laden, nachdenklich am FC im Web-UI, Warnung bei niedrigem Akku) und wechselt nach 3 Minuten Inaktivität automatisch in den sparsamen Schlummermodus (gedimmt, 80 MHz, Spar-BLE).
- **4 Sprachen:** Deutsch, Englisch, Spanisch und Chinesisch (live am Gerät und direkt im Web-Flasher wählbar).

---

## Hardware
- **M5Stack CoreS3 SE** (ESP32-S3, Touchscreen, MicroSD-Slot, USB-C OTG) – erhältlich z. B. bei [OpenELAB (M5Stack CoreS3 SE)](https://openelab.de/products/m5stack-cores3-se)
- Ein kurzes **USB-C-Datenkabel** (kein reines Ladekabel) zum Flight Controller sowie optional eine **MicroSD-Karte** (FAT32, auch direkt am Gerät formatierbar) für Blackbox-Logs.

## Installieren & Flashen

- **Direkt im Browser (inkl. interaktiver Menü-Tour):** `.\start_webflasher.ps1` ausführen, Sprache wählen und flashen (`docs/firmware/fieldbuddy-cores3-merged.bin`).
  *Hinweis beim erneuten USB-Flashen:* Vorher den seitlichen Reset-Knopf am CoreS3 ca. 2–3 Sekunden gedrückt halten, bis die grüne LED leuchtet.
- **Kabellos per Web-OTA:** Im CoreS3 unter **Menü → System → Wi-Fi Web-UI** Hotspot oder WLAN einschalten, `http://fieldbuddy.local` öffnen und `docs/firmware/fieldbuddy-cores3-ota.bin` hochladen.

### Selbst kompilieren (PlatformIO)
```bash
pio run
```
