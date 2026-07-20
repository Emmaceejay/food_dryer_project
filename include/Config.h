#pragma once

// ╔══════════════════════════════════════════════════════════════════╗
// ║  Config.h — Compile-time constants for the Food Dryer firmware  ║
// ║  Edit this file to match your physical wiring before flashing.  ║
// ╚══════════════════════════════════════════════════════════════════╝

// ── Fan wiring ───────────────────────────────────────────────────────
// 2-wire DC exhaust fan, switched fully on/off by relay — full speed or
// off, no speed variation, no RPM feedback, no PWM anywhere in this
// build. See FanController.cpp.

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

// Exhaust fan relay control pin. This is the single, separate exhaust
// fan that runs continuously through the cycle — it is NOT part of
// either heater+fan combo unit below.
#define PIN_FAN1_CTRL         5    // Exhaust fan relay control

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

// Battery voltage divider: R1=100kΩ (high side), R2=27kΩ (low side)
// → V_pin = V_bat × 27/(100+27) ≈ V_bat / 4.704
// Do NOT connect 12 V directly to this pin.
#define PIN_BATTERY_SENSE    35    // Input-only ADC1 pin

#define PIN_STATUS_LED        2    // Onboard LED on most ESP32 devkits (active HIGH)
#define PIN_FACTORY_RESET     0    // Onboard BOOT button (active LOW, internal pull-up)

// ── Safety thresholds ────────────────────────────────────────────────
// Firmware overtemp cutoff — the only hard temperature ceiling in this
// build (no physical thermal fuse backing it up; see SafetyMonitor.h).
#define OVERTEMP_CUTOFF_C       85.0f   // °C — hard cutoff, latches until ack'd
#define OVERTEMP_RECOVERY_MARGIN 5.0f   // °C — chamber must drop target+margin before ack clears
#define SENSOR_FAULT_THRESHOLD   3      // consecutive DHT22 failures → fault alert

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
// Background telemetry cadence — the main bandwidth cost (a few hundred
// bytes/message), unlike MQTT keepalive pings (2 bytes each). Any command
// from the app still gets an immediate out-of-band publish (see
// processCommand() in main.cpp), so this only governs the idle/steady-
// state rate, not responsiveness.
#define INTERVAL_TELEMETRY_MS   60000UL    // MQTT telemetry publish cadence
#define INTERVAL_MQTT_RECONNECT  5000UL    // Retry delay if broker drops
#define INTERVAL_DUTY_WINDOW_MS 600000UL   // 10-min window for duty% rolling avg
#define INTERVAL_CHECKPOINT_MS  300000UL   // 5-min cycle checkpoint save
#define INTERVAL_BATSENSE_MS     5000UL    // Battery ADC read cadence
#define INTERVAL_TELEMETRY_CHANGE_MS 5000UL // Min gap between on-change publishes
                                            // (e.g. a flapping alert) — caps burst
                                            // rate independent of the steady cadence above

// ── Factory reset ────────────────────────────────────────────────────
#define FACTORY_RESET_HOLD_MS   5000UL    // Hold BOOT button this long to wipe creds

// ── Device identity ──────────────────────────────────────────────────
#define DEVICE_TYPE       "food_dryer"
#define FIRMWARE_VERSION  "0.1.0"

// ── WiFi + MQTT credentials ──────────────────────────────────────────
// WIFI_SSID/PASSWORD and MQTT_DEFAULT_HOST/PORT/TLS/USER/PASS all live in
// Secrets.h (gitignored, real values — see Secrets.h.example for the
// committed template). MQTT_DEFAULT_* are only the initial defaults; the
// app can switch broker at runtime via a config-topic command.
#include "Secrets.h"

// ── Battery ADC ──────────────────────────────────────────────────────
// V_bat = analogReadMilliVolts(PIN_BATTERY_SENSE) × VBAT_DIVIDER_RATIO / 1000.0
#define VBAT_DIVIDER_RATIO  4.704f   // (R1+R2)/R2 = 127/27 ≈ 4.704

// ── Custom profile storage ───────────────────────────────────────────
#define MAX_CUSTOM_PROFILES  5
