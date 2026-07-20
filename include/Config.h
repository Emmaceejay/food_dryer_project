#pragma once

// ╔══════════════════════════════════════════════════════════════════╗
// ║  Config.h — Compile-time constants for the Food Dryer firmware  ║
// ║  Edit this file to match your physical wiring before flashing.  ║
// ╚══════════════════════════════════════════════════════════════════╝

// ── Fan wiring backend ───────────────────────────────────────────────
// Uncomment exactly ONE:
//
//   FAN_WIRING_RELAY         → 2-wire DC fans switched on/off by relay.
//                               Full speed or off — no speed variation.
//                               No RPM feedback. Simplest wiring.   ← ACTIVE
//
//   FAN_WIRING_2PIN_MOSFET   → 2-wire fans via N-MOSFET low-side switch.
//                               Variable speed via LEDC PWM. No RPM feedback.
//
//   FAN_WIRING_4PIN_PWM_TACH → 4-wire PC-style fans with 25 kHz PWM
//                               control + open-collector tach output.
//                               Variable speed + RPM stall detection.
// ─────────────────────────────────────────────────────────────────────
#define FAN_WIRING_RELAY
// #define FAN_WIRING_2PIN_MOSFET
// #define FAN_WIRING_4PIN_PWM_TACH

// ── Relay polarity — set to match your relay module ──────────────────
// ACTIVE_HIGH: GPIO HIGH → relay energised → fan/heater ON
//              Safe at boot (GPIOs default LOW → relay open).
// ACTIVE_LOW:  GPIO LOW  → relay energised → fan/heater ON
//              Common on cheap relay modules with transistor drivers.
//              If using ACTIVE_LOW, ensure setup() drives the pin HIGH
//              before anything else to avoid a brief turn-on at boot.
//
// IMPORTANT: keep fan relay polarity the SAME as heater relay polarity
// so a single relay module board can control all three channels.
// ─────────────────────────────────────────────────────────────────────
#define RELAY_ACTIVE_HIGH   // comment out and use RELAY_ACTIVE_LOW if needed
// #define RELAY_ACTIVE_LOW

#ifdef RELAY_ACTIVE_HIGH
  #define RELAY_ON_LEVEL  HIGH
  #define RELAY_OFF_LEVEL LOW
#else
  #define RELAY_ON_LEVEL  LOW
  #define RELAY_OFF_LEVEL HIGH
#endif

// ── GPIO pin assignments ─────────────────────────────────────────────
#define PIN_DHT22_INLET       4    // DHT22 #1: inlet / ambient air (10kΩ pull-up to 3.3V)
#define PIN_DHT22_CHAMBER    16    // DHT22 #2: chamber / exhaust air (10kΩ pull-up to 3.3V)

// Exhaust fan relay/PWM control pin (shared naming kept so FanController
// works with all three backends without changing pin numbers). This is the
// single, separate exhaust fan that runs continuously through the cycle —
// it is NOT part of either heater+fan combo unit below.
#define PIN_FAN1_PWM         17    // Exhaust fan control (or PWM if using MOSFET/4-wire)
#define PIN_FAN1_TACH         5    // Exhaust fan tach — unused in relay mode

// Heater relays: must match RELAY_ACTIVE_HIGH / RELAY_ACTIVE_LOW above.
// Each heater+fan combo unit's integrated fan is wired to the SAME relay as
// its heating element (single power line per unit) — there is no separate
// per-unit fan channel to control in firmware.
// Fixed roles (see main.cpp evaluateHeatPhase()): GPIO23 = power-saver unit,
// always the one running alone during MAINTAIN; GPIO25 = boost unit, only
// on during BOOST (initial ramp, or re-engaged if MAINTAIN can't hold band).
#define PIN_HEATER_RELAY     23    // Power-saver heater+fan unit (left) relay control
#define PIN_HEATER2_RELAY    25    // Boost heater+fan unit (right) relay control —
                                   // PROVISIONAL: confirm against board silkscreen
                                   // before flashing (Design Doc §9/10 caveat).

// Optional: wire the hardware thermal-fuse's status here so firmware
// can log when the physical fuse trips (the fuse still acts independently).
#define PIN_THERMAL_CUTOFF   34    // Input-only ADC1 pin; external pull-up required

// Battery voltage divider: R1=100kΩ (high side), R2=27kΩ (low side)
// → V_pin = V_bat × 27/(100+27) ≈ V_bat / 4.704
// Do NOT connect 12 V directly to this pin.
#define PIN_BATTERY_SENSE    35    // Input-only ADC1 pin

#define PIN_STATUS_LED        2    // Onboard LED on most ESP32 devkits (active HIGH)
#define PIN_FACTORY_RESET     0    // Onboard BOOT button (active LOW, internal pull-up)

// ── LEDC (PWM) channels and frequencies ─────────────────────────────
// Single channel — only the exhaust fan (PIN_FAN1_PWM) uses LEDC PWM.
#define LEDC_CH_FAN1          0
#define LEDC_RESOLUTION       8           // bits → duty 0-255
#define LEDC_FREQ_2WIRE    1000U          // Hz  — for 2-wire MOSFET fans
#define LEDC_FREQ_4WIRE   25000U          // Hz  — ATX 4-wire standard

// ── Safety thresholds ────────────────────────────────────────────────
// Firmware overtemp cutoff (layer 2). Must be well below the
// physical thermal fuse trip point (layer 1, hardware).
#define OVERTEMP_CUTOFF_C       85.0f   // °C — hard cutoff, latches until ack'd
#define OVERTEMP_RECOVERY_MARGIN 5.0f   // °C — chamber must drop target+margin before ack clears
#define SENSOR_FAULT_THRESHOLD   3      // consecutive DHT22 failures → fault alert
#define FAN_STALL_TIMEOUT_MS  5000UL   // ms at 0 RPM (while commanded on) before stall alert

// ── Heater hysteresis band ───────────────────────────────────────────
// Heater ON when chamber < (target − BAND), OFF when > (target + BAND).
// ±1.5°C is wide enough to avoid relay chatter, tight enough for food safety.
// Serves double duty in the BOOST/MAINTAIN heat-phase state machine
// (see main.cpp evaluateHeatPhase()): (1) the trigger for MAINTAIN to fall
// back to BOOST when the power-saver unit alone can't hold target − BAND,
// and (2) the power-saver unit's own on/off band while in MAINTAIN.
#define HEATER_HYSTERESIS_C     1.5f   // °C

// ── Drying completion detection ───────────────────────────────────────
// ΔAH (absolute humidity difference inlet→chamber) must stay below the
// active profile's dryDoneThresholdGm3 for this long before the cycle is
// automatically marked COMPLETED.  30 minutes filters sensor noise and
// catches the slow final phase of drying without false-triggering.
#define DRY_COMPLETE_HOLD_MS   1800000UL   // 30 minutes continuous below threshold

// ── Timing intervals ─────────────────────────────────────────────────
#define INTERVAL_SENSOR_MS       2500UL    // DHT22 min ~2 s, use 2.5 s
#define INTERVAL_TELEMETRY_MS   30000UL    // MQTT telemetry publish cadence
#define INTERVAL_MQTT_RECONNECT  5000UL    // Retry delay if broker drops
#define INTERVAL_DUTY_WINDOW_MS 600000UL   // 10-min window for duty% rolling avg
#define INTERVAL_CHECKPOINT_MS  300000UL   // 5-min cycle checkpoint save
#define INTERVAL_BATSENSE_MS     5000UL    // Battery ADC read cadence
#define INTERVAL_TELEMETRY_CHANGE_MS 2000UL // Min gap between on-change publishes

// ── WiFi resilience ───────────────────────────────────────────────────
// First boot / after a credential erase (see WiFiManager_App::init()):
// the setup portal is offered in windows of WIFI_INITIAL_PORTAL_TIMEOUT_S
// seconds each. If nobody finishes configuring within one window, the
// portal simply REOPENS for another window — it never reboots the device
// on timeout (there is no drying cycle running yet at this point, so
// nothing is lost by just trying again indefinitely).
#define WIFI_INITIAL_PORTAL_TIMEOUT_S      180     // setup window per attempt at first boot

// Runtime (post-boot) loss of a previously-working network: if the
// previously-saved network can't be reached for this long (router
// replaced/renamed, moved out of range, extended outage), reopen the
// setup AP automatically so the dryer can be reconfigured without a
// physical BOOT-button reset. Runs as a NON-BLOCKING portal (WiFiManager
// setConfigPortalBlocking(false) + process() each loop()) so safety
// monitoring, sensors, and heater/fan control keep running normally —
// including mid-cycle — the whole time the portal is up.
//
// The portal itself has NO timeout (setConfigPortalTimeout(0) — see
// WiFiManager's own configPortalHasTimeout(), 0 disables it): once open,
// it stays open until someone actually submits new credentials through
// it, never silently disappearing after a few minutes.
//
// While it's open, WiFiManager_App also periodically — and without ever
// rebooting the device — briefly steps out of AP mode to retry the
// ORIGINAL saved credentials, in case that network has come back on its
// own (a transient outage that's already resolved shouldn't strand the
// dryer in setup mode forever). Skipped entirely whenever a phone is
// currently connected to the setup AP, so it can never interrupt someone
// mid-way through configuring.
#define WIFI_LOST_PORTAL_TRIGGER_MS        300000UL // 5 min of failed reconnects → open portal
#define WIFI_PORTAL_SELF_HEAL_INTERVAL_MS  600000UL // how often to retry the original network while the portal is open
#define WIFI_PORTAL_SELF_HEAL_GRACE_MS      15000UL // non-blocking grace window for that retry to succeed

// ── Factory reset ────────────────────────────────────────────────────
#define FACTORY_RESET_HOLD_MS   5000UL    // Hold BOOT button this long to wipe creds

// ── Device identity ──────────────────────────────────────────────────
#define DEVICE_TYPE       "food_dryer"
#define FIRMWARE_VERSION  "0.1.0"

// ── MQTT defaults (overridden at runtime via ConfigManager/Preferences) ─
// Use the HiveMQ public broker for development bring-up only.
// Switch to a private broker before any real food-safety use.
#define MQTT_DEFAULT_HOST  "broker.hivemq.com"
#define MQTT_DEFAULT_PORT  1883
#define MQTT_DEFAULT_TLS   false

// ── Battery ADC ──────────────────────────────────────────────────────
// V_bat = analogReadMilliVolts(PIN_BATTERY_SENSE) × VBAT_DIVIDER_RATIO / 1000.0
#define VBAT_DIVIDER_RATIO  4.704f   // (R1+R2)/R2 = 127/27 ≈ 4.704

// ── Custom profile storage ───────────────────────────────────────────
#define MAX_CUSTOM_PROFILES  5
