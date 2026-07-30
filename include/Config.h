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
// Silkscreen labels below are read directly off the physical board photo
// used for this build (30-pin ESP32-WROOM-32 DevKit) — STILL confirm
// against your own unit before wiring anything to the 12V relay/buzzer
// channels; board silkscreen varies enough between vendors that this
// shouldn't be trusted blindly even when read from a real photo.
//
// All pins below are deliberately grouped on the VIN side of the header:
//   VIN, 3V3, EN, VP(36), VN(39), D34, D35, D32, D33, D25, D26, D27,
//   D14, D12, D13, GND
// so most of the wiring harness routes to one side of the board. D12/D13
// are now claimed by the two control buttons (see PIN_BTN_START_PAUSE /
// PIN_BTN_STOP below) — PIN_STATUS_LED moved to D2, off this side of the
// header, to free D13 up for that. The only pin that couldn't move over
// at all is PIN_FACTORY_RESET, which isn't a header pin choice at all
// (see its note below).
#define PIN_DHT22_INLET       14    // Silkscreen D14 — DHT22 #1: inlet / ambient air (10kΩ pull-up to 3.3V).
                                    // Not D12: D12 is a boot-strapping pin (flash voltage select). An
                                    // external pull-up-to-3.3V sensor sitting on it risks selecting the
                                    // wrong flash voltage at boot, so a sensor was never put there.
                                    // D12 is reused below for a push-to-GND button instead — that's a
                                    // different (safe) case: no external pull-up fighting the strap,
                                    // and the ESP32's own default weak pull-down at boot already reads
                                    // LOW, which is the correct/matching flash-voltage selection for
                                    // this WROOM-32's 3.3V flash.
#define PIN_DHT22_CHAMBER    33    // Silkscreen D33 — DHT22 #2: chamber / exhaust air (10kΩ pull-up to 3.3V)

// Exhaust fan relay control pin. This is the single, separate exhaust
// fan that runs continuously through the cycle — it is NOT part of
// either heater+fan combo unit below.
#define PIN_FAN1_CTRL         26    // Silkscreen D26 — Exhaust fan relay control

// Heater relays: must match RELAY_ACTIVE_HIGH / RELAY_ACTIVE_LOW above.
// Each heater+fan combo unit's integrated fan is wired to the SAME relay as
// its heating element (single power line per unit) — there is no separate
// per-unit fan channel to control in firmware.
// Fixed roles (see main.cpp evaluateHeatPhase()): GPIO27 = power-saver unit,
// always the one running alone during MAINTAIN; GPIO25 = boost unit, only
// on during BOOST (initial ramp, or re-engaged if MAINTAIN can't hold band).
// The three relay pins (25, 26, 27) sit consecutively on the header, so
// all three relay wires land in one run.
#define PIN_HEATER_RELAY     27    // Silkscreen D27 — Power-saver heater+fan unit (left) relay control —
                                   // PROVISIONAL: confirm against board silkscreen before flashing.
#define PIN_HEATER2_RELAY    25    // Silkscreen D25 — Boost heater+fan unit (right) relay control —
                                   // PROVISIONAL: confirm against board silkscreen before flashing
                                   // (Design Doc §9/10 caveat).

// Battery voltage divider: R1=10kΩ (high side), R2=2kΩ (low side)
// → V_pin = V_bat × 2/(10+2) = V_bat / 6
// At 12V nominal: V_pin ≈ 2.0V. Safe up to V_bat ≈ 19.8V before the pin
// hits the ESP32's 3.3V limit — comfortable margin above a 12V lead-acid
// pack's ~14.4-14.8V charging peak.
// Do NOT connect 12 V directly to this pin.
#define PIN_BATTERY_SENSE    35    // Silkscreen D35 — Input-only ADC1 pin, on the VIN side already

// GPIO2 is a strapping pin (must read LOW/floating during boot for normal
// flash-boot mode) — driving an LED is a standard, safe use of it (it's
// the onboard-LED pin on many ESP32 DevKitC-style boards for exactly this
// reason); nothing here holds it at a fixed level during the boot sample
// window, so it doesn't conflict with strapping.
#define PIN_STATUS_LED         2    // Onboard LED on many ESP32 devkits (active HIGH)
 
// NOT on the VIN side: this GPIO is hard-wired to the onboard BOOT
// pushbutton's own trace, not a free header pin you can rewire — this
// build reads that same physical button, so there's nothing to move.
#define PIN_FACTORY_RESET     0    // Onboard BOOT button (active LOW, internal pull-up)

// Buzzer: TMB12A12, a bare 2-pin 12V magnetic transducer — self-drive
// (has its own internal oscillator, so steady DC in = continuous tone;
// no PWM/tone() signal needed, plain digitalWrite on/off is enough).
// UNLIKE a 3-pin buzzer breakout module, it has no driver transistor
// built in and is rated 12V — the 3.3V GPIO CANNOT drive it directly.
// Wire it exactly like a heater/fan relay channel: GPIO -> transistor
// (or logic-level MOSFET) base/gate -> switches the buzzer's 12V supply,
// with a flyback diode across the buzzer coil. Never connect the buzzer
// directly across a GPIO pin.
#define PIN_BUZZER            32    // Silkscreen D32

// Physical local-control buttons — momentary push-to-GND, INPUT_PULLUP,
// active LOW (same convention as PIN_FACTORY_RESET above). Local-only
// basic cycle control; profile/target-temp/alert-ack remain app-only —
// see ButtonManager.h. D12/D13 sit adjacent to each other and to GND on
// this header (see the VIN-side pin list above), for one clean two-wire
// run. D12 is a boot-strapping pin (flash voltage select) — safe here
// because this is a plain push-to-GND button with no external pull-up
// fighting the ESP32's own default weak pull-down at boot (see the note
// by PIN_DHT22_INLET for why that distinction matters).
#define PIN_BTN_START_PAUSE   13    // Silkscreen D13 — short press: start/pause/resume (context-dependent)
#define PIN_BTN_STOP          12    // Silkscreen D12 — ~1s hold to confirm: stop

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

// ── BOOT button (GPIO0, PIN_FACTORY_RESET) — two-tier hold ────────────
// Short hold reopens the WiFi setup portal (reconfigure network only,
// refused mid-cycle — see WiFiManager_App::openPortal()); continuing to
// hold to the longer duration does a full factory reset instead. See
// main.cpp checkBootButton().
#define WIFI_SETUP_HOLD_MS      3000UL    // Hold BOOT button this long to open WiFi setup portal
#define FACTORY_RESET_HOLD_MS   5000UL    // Hold BOOT button this long to wipe creds
#define WIFI_PORTAL_TIMEOUT_S     180     // Setup AP stays up this long before giving up

// ── Physical control buttons (GPIO13/12) — independent of app control ──
// See ButtonManager.h. BUTTON_DEBOUNCE_MS filters contact bounce for the
// Start/Pause/Resume button (not hold-based — a normal-speed press).
// BUTTON_STOP_HOLD_MS mirrors the BOOT button's hold-duration pattern
// above, sized to prevent an accidental bump from stopping a multi-hour
// dry cycle.
#define BUTTON_DEBOUNCE_MS      40UL    // Contact-bounce settle time before a press counts as real
#define BUTTON_STOP_HOLD_MS   1000UL    // Hold Stop button this long to confirm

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
#define VBAT_DIVIDER_RATIO  6.0f   // (R1+R2)/R2 = 12/2 = 6.0 (10kΩ + 2kΩ)
#define BATTERY_ADC_SAMPLES   16   // Averaged per read — ESP32 ADC1 is noisy enough on a
                                   // single raw sample to swing the computed pack voltage
                                   // by several hundred mV, which can spuriously dip below
                                   // BATTERY_LOW_VOLTAGE_V even at a steady, healthy pack.

// ── Battery low-voltage buzzer warning ─────────────────────────────────
// 12V/100Ah lead-acid pack (see Design Doc "Power Supply"). These are
// advance-warning thresholds only — the firmware does NOT cut power
// itself; an external low-voltage-disconnect (LVD) or the solar charge
// controller is what actually protects the battery from a damaging deep
// discharge. The buzzer's job is just to give the operator audible
// notice before that cutoff fires, since by then WiFi/MQTT may already be
// unreachable. Tune both values to your pack/LVD's real setpoints.
#define BATTERY_LOW_VOLTAGE_V       11.5f   // V — warning tier: periodic reminder chirp
#define BATTERY_CRITICAL_VOLTAGE_V  10.8f   // V — critical tier: more frequent chirp (typical lead-acid LVD cutoff is ~10.5V)
#define BATTERY_RECOVERY_MARGIN_V    0.3f   // V above BATTERY_LOW_VOLTAGE_V required before the alarm clears (hysteresis)
#define BATTERY_LOW_DEBOUNCE_READS     3    // consecutive low ADC samples (INTERVAL_BATSENSE_MS apart) before alarming — filters heater-relay inrush sag

// ── Battery charging detection (heuristic) ─────────────────────────────
// This build has no wired status line from the solar charge controller —
// only the battery voltage divider above — so "charging" is inferred from
// voltage alone. A controller actively pushing current into a 12V
// lead-acid pack drives it well above its resting (no load, no charge
// current) voltage: bulk/absorption charging typically runs 13.2-14.8V,
// vs ≤12.8V resting even at 100% SoC. Sustained voltage above
// BATTERY_CHARGING_ENTER_V → probably charging; sustained below
// BATTERY_CHARGING_EXIT_V → probably not (the gap is hysteresis, and both
// still require BATTERY_CHARGE_DEBOUNCE_READS consecutive samples before
// flipping — a heater relay dropping load can also bump voltage briefly).
// This is inherently approximate. If your charge controller exposes a
// real digital "charging" status output, wire it to a spare GPIO (e.g.
// GPIO34, input-only, freed up — see Design Doc §10) and read that
// directly instead of relying on this heuristic.
#define BATTERY_CHARGING_ENTER_V      13.2f   // V — sustained above this → charging
#define BATTERY_CHARGING_EXIT_V       12.9f   // V — sustained below this → not charging
#define BATTERY_CHARGE_DEBOUNCE_READS    3    // consecutive samples each direction before flipping state

// ── Custom profile storage ───────────────────────────────────────────
#define MAX_CUSTOM_PROFILES  5
