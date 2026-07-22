# Food Dryer Project

Solar-powered food dehydrator controller — ESP32 firmware + PWA control app.

Designed for drying fruits, vegetables, meat, and fish using an open-chamber, side-mounted
dual-heater airflow design with two DHT22 sensors for precise temperature control and
sensor-based drying completion detection.

---

## Repository Layout

```
food_dryer_project/
├── src/                                ESP32 firmware (PlatformIO/Arduino)
├── include/                            Firmware headers
├── platformio.ini                      PlatformIO build config (upesy_wroom, ESP32 Arduino)
├── Food_Dryer_Design_Document.html     Full design document with SVG diagrams
├── Food_Dryer_Build_Guide.html         Build, wiring, and commissioning guide
└── app/                                React + Vite PWA — MQTT/WebSocket control panel
                                         + IndexedDB history
```

---

## Hardware

| Component | Detail |
|---|---|
| MCU | ESP32 (uPesy WROOM DevKit) |
| Temp/Humidity | 2× DHT22 — inlet (GPIO14) + chamber (GPIO33) |
| Heating | Two independent 12V DC heater+fan combo units, each on its own relay: power-saver unit (GPIO27), boost unit (GPIO25) |
| Exhaust fan | 1× DC fan, 2-wire relay on/off (GPIO26) — no PWM/variable speed in this build |
| Power | 12V/100Ah battery + solar panel + 500W inverter |
| Buzzer | TMB12A12, 12V 2-pin self-drive transducer, switched via transistor stage (GPIO32) — confirms button/app actions, warns before low-battery shutdown |
| Safety | Firmware 85°C software cutoff (no physical thermal fuse in this build) |

---

## Firmware Architecture

Single non-blocking `loop()` with `millis()` timers — no FreeRTOS tasks.
All MQTT I/O runs synchronously via `PubSubClient` inside `client.loop()`.

### Modules

| Module | Purpose |
|---|---|
| `SensorManager` | Reads both DHT22s, tracks consecutive fault counts |
| `HeaterController` | Two independent relay channels (power-saver + boost) behind one shared SafetyMonitor gate; each channel's own target is driven by the BOOST/MAINTAIN heat-phase state machine |
| `SafetyMonitor` | Overtemp hard cutoff (85°C, latched), sensor-fault fail-safe — **zero WiFi/MQTT dependency** |
| `CycleManager` | State machine IDLE→RUNNING→PAUSED→COMPLETED/STOPPED, checkpoint save/restore, ΔAH drying completion |
| `DryingProfileManager` | Built-in presets (fruit/vegetable/meat/fish) + custom profiles via the app |
| `FanController` | Single exhaust fan, 2-wire relay only (on/off, no PWM anywhere in this build) |
| `MqttManager` | Telemetry, alerts, command/config subscriptions, LWT |
| `ConfigManager` | All NVS (Preferences.h) access centralised — no other module touches Preferences |
| `WiFiManager_App` | Compile-time WiFi credentials (`Config.h`), no captive portal, reconnect-with-backoff |

### Drying Completion Detection

Both DHT22s are converted from relative humidity (%) to **absolute humidity (g/m³)** using
the Magnus formula — necessary because the chamber runs at ~65°C while the inlet is ~25°C,
making direct RH% comparison meaningless.

```
ΔAH = AH_chamber − AH_inlet
```

When ΔAH drops below the profile-specific threshold and stays there for **30 continuous
minutes**, the cycle auto-completes and `ALERT_DRY_COMPLETE` is raised.

| Profile | Target Temp | Dry-Done Threshold |
|---|---|---|
| Fruit | 57.5°C | 2.0 g/m³ |
| Vegetable | 52.5°C | 1.5 g/m³ |
| Meat / Jerky | 65.0°C | 1.0 g/m³ |
| Fish | 68.0°C | 0.8 g/m³ |

### MQTT Topics

`device_id` = MAC address (no colons). Auto-name: `Dryer_{last6MacHex}`.

| Topic | Direction | Notes |
|---|---|---|
| `devices/{id}/status` | device → broker | `"online"` / LWT `"offline"`, retained |
| `devices/{id}/announce` | device → broker | Capabilities + firmware version, retained |
| `devices/{id}/telemetry` | device → broker | Full state every 60s while a cycle is active, + on command/alert change |
| `devices/{id}/alerts` | device → broker | Individual raised/cleared alert events |
| `devices/{id}/command` | app → device | Control commands |
| `devices/{id}/config` | app → device | Broker reconfiguration + custom profile push (auth-token gated) |

---

## Building the Firmware

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Open the project root in VS Code, or `cd` to this directory.
3. Build: `pio run`
4. Flash: `pio run --target upload`
5. Monitor: `pio device monitor --baud 115200`

**Current build stats (release):** RAM 14.8% · Flash 71.3%

---

## PWA App

The `app/` directory contains a React + Vite + TypeScript **Progressive Web App** — a single-
device control panel and history dashboard for the dryer. It is a pure client-side app: no
custom backend server. It uses:

- **MQTT:** `mqtt` (mqtt.js), connecting directly to the broker over WebSockets
  (`ws://`/`wss://`) from the browser — the firmware's raw-TCP MQTT connection is unaffected
  and unrelated.
- **Local history:** Dexie.js over IndexedDB — telemetry time-series, run (batch) history,
  alert history, and status log, all stored in the browser, no server-side database.
- **Charts:** recharts.
- **Installability:** `vite-plugin-pwa` (manifest + service worker, precaches the app shell
  only — live MQTT data is never cached).
- **Structure:** `mqtt/` (connection + typed/validated codec), `db/` (Dexie schema +
  repositories), `state/` (React Context per concern — connection, device), and
  `features/` (Dashboard, Report screens) — kept as separate concerns so the
  firmware and app never need to touch each other's code.

**One-time setup:** this app talks to exactly one dryer, configured at build time via
`app/.env` (copy from `app/.env.example`) — broker host/port/TLS/credentials and the
device's MAC-derived `device_id`. There is no in-app pairing screen or device picker.
The device's 32-character auth token (printed to serial at boot) is only needed for
`config`-topic actions like broker reconfiguration and custom-profile push.

Run it alongside the firmware during development:

```
cd app
npm install
npm run dev
```

`npm run build` produces a static `app/dist/` bundle, deployable to any static host.

---

## Safety Notes

- This build has **no physical thermal fuse** — the firmware's 85°C `SafetyMonitor`
  cutoff is the only hard temperature ceiling. Unlike a hardware fuse, it depends on
  the chamber DHT22 reading correctly and the firmware itself running; know that
  trade-off before leaving a batch unattended.
- `SafetyMonitor` and `HeaterController` have **zero dependency on WiFi or MQTT** by
  design. The device is safe to leave unattended with no network.
- Do not use meat/fish profiles in real operation until you have witnessed overtemp,
  sensor-fault, and power-restore behaviour firsthand with fruit first.
- Before sizing the solar panel, measure real heater duty cycle — the 40% figure in the
  design document is a planning placeholder.

---

## Design Document

`Food_Dryer_Design_Document.html` — open in any browser. Contains:
- Physical dimensions, tray layout, airflow path
- SVG diagrams: plan view, airflow circuit schematic, front cross-section
- Electrical schematic, BOM, MQTT schema reference, safety analysis

`Food_Dryer_Build_Guide.html` — the execution companion: bill of materials, electrical
wiring, firmware notes, commissioning checklist, known limitations.

---

## License

Private project. Not licensed for redistribution.
