// ╔══════════════════════════════════════════════════════════════════════╗
// ║  Food Dryer Firmware — main.cpp                                      ║
// ║  PlatformIO / ESP32 Arduino framework                                ║
// ║                                                                      ║
// ║  Concurrency model: single non-blocking loop() + millis() timers.   ║
// ║  No FreeRTOS tasks. PubSubClient is synchronous — all MQTT I/O      ║
// ║  happens inside client.loop() called from loop(). Commands written  ║
// ║  into state.pending by the callback are consumed here each cycle.   ║
// ║                                                                      ║
// ║  DEPENDENCY RULE enforced by compiler:                              ║
// ║    SafetyMonitor and HeaterController MUST NOT #include any         ║
// ║    WiFi or MQTT header. If they do, fix before committing.          ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <Arduino.h>
#include "Config.h"
#include "DryerState.h"

#include "StatusLed.h"
#include "BuzzerManager.h"
#include "ButtonManager.h"
#include "SensorManager.h"
#include "FanController.h"
#include "HeaterController.h"
#include "SafetyMonitor.h"
#include "DryingProfileManager.h"
#include "ConfigManager.h"
#include "CycleManager.h"
#include "WiFiManager_App.h"
#include "MqttManager.h"
#include "HttpApiManager.h"

// ── Global state ──────────────────────────────────────────────────────
static DryerState         state;

// ── Module instances ──────────────────────────────────────────────────
static StatusLed          statusLed;
static BuzzerManager      buzzer;
static ButtonManager      buttons;
static SensorManager      sensors;
static FanController      fans;
static HeaterController   heater;
static SafetyMonitor      safety;
static DryingProfileManager profiles;
static ConfigManager      config;
static CycleManager       cycle;
static WiFiManager_App    wifi;
static MqttManager        mqtt;
static HttpApiManager     httpApi;

// ── Deferred command-confirmation publish ──────────────────────────────
// Set by processCommand(), consumed one loop() iteration later — see its
// comment for why this can't just publish immediately.
static bool pendingCommandConfirm = false;

// ── Battery ADC ────────────────────────────────────────────────────────
static unsigned long lastBatReadMs           = 0;
static uint8_t       lowBatteryDebounceCount = 0;
static bool          batteryChargingLatched  = false;
static uint8_t       chargeStateDebounceCount = 0;

// What updateBatteryVoltage() would like the buzzer alarm to be, absent
// any sensor fault. Only one alarm can play at a time, and sensor faults
// take priority — see updateAlarmPattern(), which arbitrates between this
// and state.alertFlags every loop() iteration.
static BuzzerAlarm   desiredBatteryAlarm     = BuzzerAlarm::NONE;

// State-of-charge lookup for a 12V lead-acid pack, resting-voltage curve
// (25°C, no load/charge current). The pack is read here while it may be
// under load or actively charging, not truly at rest, so treat the
// result as an indicative estimate for the operator, not a precision
// fuel gauge — voltage-only SoC has no better alternative without a
// coulomb counter, and this is the standard approximation for the
// purpose (matches common 12V lead-acid SoC references).
struct SocPoint { float voltage; uint8_t pct; };
static const SocPoint SOC_CURVE[] = {
    { 12.70f, 100 }, { 12.50f, 90 }, { 12.42f, 80 }, { 12.32f, 70 }, { 12.20f, 60 },
    { 12.06f,  50 }, { 11.90f, 40 }, { 11.75f, 30 }, { 11.58f, 20 }, { 11.31f, 10 },
    { 10.50f,   0 },
};
static constexpr uint8_t SOC_CURVE_LEN = sizeof(SOC_CURVE) / sizeof(SOC_CURVE[0]);

static uint8_t batteryVoltageToPct(float v) {
    if (v >= SOC_CURVE[0].voltage) return 100;
    if (v <= SOC_CURVE[SOC_CURVE_LEN - 1].voltage) return 0;
    for (uint8_t i = 0; i < SOC_CURVE_LEN - 1; i++) {
        const SocPoint& hi = SOC_CURVE[i];
        const SocPoint& lo = SOC_CURVE[i + 1];
        if (v <= hi.voltage && v >= lo.voltage) {
            float frac = (v - lo.voltage) / (hi.voltage - lo.voltage);
            return (uint8_t)(lo.pct + frac * (hi.pct - lo.pct) + 0.5f);
        }
    }
    return 0;   // unreachable — bounds already handled above
}

// Debounced low-battery buzzer warning — see Config.h for the thresholds.
// Requires BATTERY_LOW_DEBOUNCE_READS consecutive low samples before
// alarming (filters heater-relay inrush sag on the sense line), but
// recovers as soon as a single reading clears the threshold+margin —
// fail-safe toward silence rather than toward a stuck alarm.
static void updateBatteryVoltage() {
    if (millis() - lastBatReadMs < INTERVAL_BATSENSE_MS) return;
    lastBatReadMs = millis();

    // A single analogReadMilliVolts() sample is noisy enough on its own
    // (ESP32 ADC1 ± a few hundred mV) to swing the computed pack voltage
    // by several hundred mV between reads — enough to intermittently dip
    // under BATTERY_LOW_VOLTAGE_V even while the pack is actually resting
    // steady. Average a burst of samples to smooth that out before the
    // low-battery decision below ever sees the value.
    uint32_t mVSum = 0;
    for (uint8_t i = 0; i < BATTERY_ADC_SAMPLES; i++) {
        mVSum += analogReadMilliVolts(PIN_BATTERY_SENSE);
    }
    uint32_t mV = mVSum / BATTERY_ADC_SAMPLES;
    state.batteryVoltage = (float)mV * VBAT_DIVIDER_RATIO / 1000.0f;
    state.batteryPct     = batteryVoltageToPct(state.batteryVoltage);

    // Charging heuristic — see Config.h's BATTERY_CHARGING_ENTER_V comment
    // for why this is voltage-only. Debounced symmetrically in both
    // directions; a sample that agrees with the CURRENT state (or falls
    // in the hysteresis gap) resets the counter rather than advancing it.
    bool enterCharging = state.batteryVoltage >= BATTERY_CHARGING_ENTER_V;
    bool exitCharging  = state.batteryVoltage <= BATTERY_CHARGING_EXIT_V;
    if (!batteryChargingLatched && enterCharging) {
        if (++chargeStateDebounceCount >= BATTERY_CHARGE_DEBOUNCE_READS) {
            batteryChargingLatched  = true;
            chargeStateDebounceCount = 0;
        }
    } else if (batteryChargingLatched && exitCharging) {
        if (++chargeStateDebounceCount >= BATTERY_CHARGE_DEBOUNCE_READS) {
            batteryChargingLatched  = false;
            chargeStateDebounceCount = 0;
        }
    } else {
        chargeStateDebounceCount = 0;
    }
    state.batteryCharging = batteryChargingLatched;

    bool low = state.batteryVoltage > 0.0f && state.batteryVoltage < BATTERY_LOW_VOLTAGE_V;
    if (low) {
        if (lowBatteryDebounceCount < BATTERY_LOW_DEBOUNCE_READS) lowBatteryDebounceCount++;
    } else {
        lowBatteryDebounceCount = 0;
    }

    if (lowBatteryDebounceCount >= BATTERY_LOW_DEBOUNCE_READS) {
        desiredBatteryAlarm = state.batteryVoltage < BATTERY_CRITICAL_VOLTAGE_V
                                   ? BuzzerAlarm::LOW_BATTERY_CRIT
                                   : BuzzerAlarm::LOW_BATTERY_WARN;
    } else if (state.batteryVoltage <= 0.0f ||
               state.batteryVoltage >= BATTERY_LOW_VOLTAGE_V + BATTERY_RECOVERY_MARGIN_V) {
        desiredBatteryAlarm = BuzzerAlarm::NONE;
    }
}

// Picks which alarm the buzzer should play this iteration. Only one alarm
// can be active at a time (see BuzzerManager), so sensor faults — which
// are safety-relevant — always win over the battery warning, and chamber
// (heater-cutting) wins over inlet. See BuzzerManager.h for why each
// pattern is deliberately distinct.
static void updateAlarmPattern() {
    if (state.alertFlags & ALERT_SENSOR_FAULT_CHAMBER) {
        buzzer.setAlarm(BuzzerAlarm::SENSOR_FAULT_CHAMBER);
    } else if (state.alertFlags & ALERT_SENSOR_FAULT_INLET) {
        buzzer.setAlarm(BuzzerAlarm::SENSOR_FAULT_INLET);
    } else {
        buzzer.setAlarm(desiredBatteryAlarm);
    }
}

// ── Boot button (BOOT / GPIO0) — two-tier hold ──────────────────────────
// WIFI_SETUP_HOLD_MS    -> wipe the saved SSID/password and reopen the
//                          WiFi setup portal fresh (refused while a cycle
//                          is RUNNING/PAUSED, since it blocks loop() for
//                          the portal's duration).
// FACTORY_RESET_HOLD_MS -> full config + WiFi credential wipe and reboot.
static unsigned long bootButtonPressedMs      = 0;
static bool          bootButtonHeld           = false;
static bool          wifiPortalFiredThisPress = false;

static void checkBootButton() {
    bool pressed = (digitalRead(PIN_FACTORY_RESET) == LOW);   // active LOW
    if (!pressed) {
        bootButtonHeld           = false;
        wifiPortalFiredThisPress = false;
        return;
    }

    if (!bootButtonHeld) {
        bootButtonHeld      = true;
        bootButtonPressedMs = millis();
        return;
    }

    unsigned long heldMs = millis() - bootButtonPressedMs;

    if (heldMs >= FACTORY_RESET_HOLD_MS) {
        Serial.println("[Main] !! FACTORY RESET triggered — wiping config.");
        // Blocking, not beep(): ESP.restart() below fires before loop()
        // ever comes back around to give the async player an update() call.
        buzzer.beepBlocking(500);   // one long warning beep — destructive action
        config.factoryReset();
        wifi.resetCredentials();
        delay(300);
        ESP.restart();
        return;
    }

    bool cycleIdle = (state.cycleState != CycleState::RUNNING &&
                       state.cycleState != CycleState::PAUSED);
    if (!wifiPortalFiredThisPress && cycleIdle && heldMs >= WIFI_SETUP_HOLD_MS) {
        wifiPortalFiredThisPress = true;
        Serial.println("[Main] WiFi reset triggered — wiping saved network, opening setup portal.");
        // Blocking, not beep(): openPortal() below blocks loop() itself
        // for the portal's duration, so the async player would never run.
        buzzer.beepBlocking(80, 80, 2);   // two short beeps — portal opening
        wifi.resetCredentials();          // wipe saved SSID/password first —
                                           // no fallback to the old network
        wifi.openPortal();   // blocks loop() until closed — safe: cycle is idle
    }
}

// ── Heat-phase state machine ──────────────────────────────────────────
// Runs every loop(); gate is cheap (float compare).
// HeaterController's two-gate design means SafetyMonitor still wins
// even if this function says "heat" — it cannot bypass the safety gate.
//
// BOOST: both heater+fan combo units run — fast initial ramp to target,
//        or recovery if the power-saver unit alone couldn't hold the band.
// MAINTAIN: only the power-saver unit runs, cycling within the hysteresis
//           band, once the chamber has reached target temperature.
//
// state.heaterMode (app-selectable, see processCommand()) can pin the
// phase instead of letting temperature drive it: BOOST locks fast/both-
// channel heating on; POWER_SAVER locks conservative single-channel
// heating on, never engaging boost even during the initial ramp. Either
// way the phase still only decides which channels WANT to be on — the
// SafetyMonitor gate and the target+hysteresis on/off band below are
// still fully in effect regardless of mode.
static void evaluateHeatPhase() {
    bool cycleActive = (state.cycleState == CycleState::RUNNING);
    if (!cycleActive || isnan(state.tempChamber)) {
        // No active cycle, or no valid chamber reading — defer to
        // SafetyMonitor which will have already cut heat if consecutive
        // sensor failures exceeded threshold.
        heater.setPowerSaverTarget(false);
        heater.setBoostTarget(false);
        return;
    }

    if (state.heaterMode == HeaterMode::BOOST) {
        state.heatPhase = HeatPhase::BOOST;
    } else if (state.heaterMode == HeaterMode::POWER_SAVER) {
        state.heatPhase = HeatPhase::MAINTAIN;
    } else if (state.heatPhase == HeatPhase::BOOST) {
        if (state.tempChamber >= state.targetTemp) {
            state.heatPhase = HeatPhase::MAINTAIN;
        }
    } else {   // MAINTAIN
        if (state.tempChamber < (state.targetTemp - HEATER_HYSTERESIS_C)) {
            state.heatPhase = HeatPhase::BOOST;
        }
    }

    if (state.heatPhase == HeatPhase::BOOST) {
        heater.setPowerSaverTarget(true);
        heater.setBoostTarget(true);
    } else {
        // Power-saver unit holds its own hysteresis band while alone
        bool wantOn = state.heater1On
            ? (state.tempChamber <= (state.targetTemp + HEATER_HYSTERESIS_C))
            : (state.tempChamber <  (state.targetTemp - HEATER_HYSTERESIS_C));
        heater.setPowerSaverTarget(wantOn);
        heater.setBoostTarget(false);
    }
}

// ── Fan auto mode ─────────────────────────────────────────────────────
// In AUTO mode, exhaust fan speed comes from the active profile.
// In MANUAL mode, the app has already called setFan1Speed via a command.
static void applyFanAutoMode() {
    const DryingProfile& active = profiles.getActiveProfile();
    if (state.fan1Mode == FanMode::AUTO && state.cycleState == CycleState::RUNNING) {
        fans.setFan1Speed(active.fan1DefaultPct);
    }
    // Fan off when not running (unless manually overridden)
    if (state.cycleState == CycleState::IDLE || state.cycleState == CycleState::STOPPED) {
        if (state.fan1Mode == FanMode::AUTO) fans.setFan1Speed(0);
    }
    // On pause: fan runs gently to prevent moisture reabsorption
    if (state.cycleState == CycleState::PAUSED) {
        if (state.fan1Mode == FanMode::AUTO) fans.setFan1Speed(30);
    }
}

// ── LED pattern selection ─────────────────────────────────────────────
static void updateLedPattern() {
    // Alerts always win
    if (state.alertFlags != ALERT_NONE && state.alertFlags != ALERT_RESUMED_AFTER_RESTART) {
        statusLed.setPattern(LedPattern::FAST_BLINK);
        return;
    }
    if (!wifi.isConnected() || !state.mqttConnected) {
        statusLed.setPattern(LedPattern::SLOW_BLINK);
        return;
    }
    if (state.cycleState == CycleState::RUNNING) {
        statusLed.setPattern(LedPattern::HEARTBEAT);
    } else {
        statusLed.setPattern(LedPattern::DOUBLE_BLINK);
    }
}

// ── Command processing ────────────────────────────────────────────────
// Consumes state.pending (written by MqttManager callback) and applies
// changes to state / modules.  Runs once per loop() iteration.
static void processCommand() {
    PendingCommand& cmd = state.pending;
    if (!cmd.hasCommand) return;

    // Set by either rejection branch below; decides which beep fires at
    // the end. A command that's partly valid, partly rejected still plays
    // REJECT — the operator should know something in it didn't apply.
    bool commandRejected = false;

    // ── cycle_action ─────────────────────────────────────────────────
    // A no-op transition (e.g. "start" while already RUNNING, "stop" while
    // IDLE) leaves cycleState unchanged — cycle.*() all guard silently
    // rather than erroring, so comparing before/after is how we detect
    // that here and play REJECT instead of a misleading CONFIRM.
    if (!cmd.cycleAction.isEmpty()) {
        CycleState before = state.cycleState;

        if (cmd.cycleAction == "start") {
            cycle.start(state, config);
        } else if (cmd.cycleAction == "pause") {
            cycle.pause(state, config);
        } else if (cmd.cycleAction == "resume") {
            cycle.resume(state, config);
        } else if (cmd.cycleAction == "stop") {
            cycle.stop(state, config);
        }

        if (state.cycleState == before) commandRejected = true;
    }

    // ── profile selection ─────────────────────────────────────────────
    if (!cmd.setProfile.isEmpty()) {
        Serial.println("[Main] Profile command received from app: '" + cmd.setProfile + "'");
        if (profiles.selectProfile(cmd.setProfile, state, fans)) {
            config.setLastProfileId(state.activeProfile);
            Serial.printf("[Main] Applied to MCU: target_temp=%.1f°C, dry_threshold=%.2f g/m3\n",
                          state.targetTemp, state.dryDoneThresholdGm3);
        } else {
            Serial.println("[Main] Profile command rejected — unknown id.");
            commandRejected = true;
        }
    }

    // ── target temperature override ───────────────────────────────────
    if (cmd.setTargetTemp > 0.0f) {
        state.targetTemp = cmd.setTargetTemp;
    }

    // ── fan control ───────────────────────────────────────────────────
    if (cmd.setFan1Auto) {
        state.fan1Mode = FanMode::AUTO;
    } else if (cmd.fan1SpeedPct >= 0) {
        state.fan1Mode = FanMode::MANUAL;
        fans.setFan1Speed((uint8_t)cmd.fan1SpeedPct);
    }

    // ── heater override ───────────────────────────────────────────────
    if (cmd.heaterForceOff)  state.heaterForceOff = true;
    if (cmd.heaterAuto)      state.heaterForceOff = false;

    // ── heater mode (phase lock) ────────────────────────────────────────
    if (cmd.newHeaterMode == "boost") {
        state.heaterMode = HeaterMode::BOOST;
    } else if (cmd.newHeaterMode == "power_saver") {
        state.heaterMode = HeaterMode::POWER_SAVER;
    } else if (cmd.newHeaterMode == "auto") {
        state.heaterMode = HeaterMode::AUTO;
    }

    // ── alert acknowledgement ─────────────────────────────────────────
    // SafetyMonitor validates that underlying condition has cleared
    // before honouring the ack (prevents premature latch release).
    // ALERT_DRY_COMPLETE is informational (not a safety latch) so it is
    // cleared here directly without condition checking.
    if (cmd.ackAlerts) {
        safety.operatorAckAlerts(state, heater);

        if (state.alertFlags & ALERT_DRY_COMPLETE) {
            state.alertFlags &= ~ALERT_DRY_COMPLETE;
            Serial.println("[Main] DRY_COMPLETE alert acknowledged and cleared.");
        }
    }

    // ── MQTT broker reconfiguration ───────────────────────────────────
    if (!cmd.newMqttHost.isEmpty()) {
        config.setMqttHost(cmd.newMqttHost);
        if (cmd.newMqttPort > 0)  config.setMqttPort(cmd.newMqttPort);
        if (cmd.newMqttTls)       config.setMqttTls(cmd.newMqttTls);
        if (!cmd.newMqttUser.isEmpty()) config.setMqttUser(cmd.newMqttUser);
        if (!cmd.newMqttPass.isEmpty()) config.setMqttPass(cmd.newMqttPass);
        Serial.println("[Main] Broker config updated — reconnecting...");
        // Disconnect; MqttManager.update() will reconnect with new config
    }

    // ── custom profile push ───────────────────────────────────────────
    if (!cmd.customProfileJson.isEmpty()) {
        String err;
        if (!profiles.pushCustomProfile(cmd.customProfileJson, err)) {
            Serial.println("[Main] Custom profile rejected: " + err);
            commandRejected = true;
        }
    }

    cmd.clear();
    buzzer.beep(commandRejected ? BuzzerBeep::REJECT : BuzzerBeep::CONFIRM);

    // Confirm the change once the actuators have actually caught up,
    // rather than publishing right here. evaluateHeatPhase()/fans.update()/
    // applyFanAutoMode() (steps 4-5) already ran EARLIER this same loop()
    // iteration, before this command was applied — publishing immediately
    // here would capture fan1_speed_pct/heater state from BEFORE the
    // change (e.g. a "stop" confirmation that still shows the fan running,
    // permanently, since telemetry no longer republishes once idle). The
    // flag is checked after step 5 on the NEXT iteration instead, once
    // those actuator functions have re-run against the new state.
    pendingCommandConfirm = true;
}

// ╔══════════════════════════════════════════════════════════════════════╗
// ║  setup()                                                             ║
// ╚══════════════════════════════════════════════════════════════════════╝
void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n\n[Main] Food Dryer Firmware " FIRMWARE_VERSION " — boot");

    // ── GPIO ─────────────────────────────────────────────────────────
    pinMode(PIN_FACTORY_RESET, INPUT_PULLUP);   // BOOT button, active LOW
    analogReadResolution(12);                    // 12-bit ADC on ESP32

    // ── Module init ───────────────────────────────────────────────────
    statusLed.init();
    statusLed.setPattern(LedPattern::SLOW_BLINK);
    buzzer.init();
    buttons.init();

    config.init();
    profiles.init();
    sensors.init();
    fans.init();
    heater.init();
    safety.init();

    // Restore last profile from NVS
    profiles.selectProfile(config.getLastProfileId(), state, fans);

    // Restore cycle checkpoint (may set state.cycleState = INTERRUPTED)
    cycle.init(state, config);

    // ── MQTT init (config only — no network I/O yet) ───────────────────
    // Computes device identity from the efuse MAC and prepares topic
    // strings/PubSubClient config; the actual broker connection happens
    // later in loop() once WiFi is up.
    mqtt.init(config);
    mqtt.bindState(&state);

    // ── WiFi (blocking until connected — see WiFiManager_App::init()) ──
    wifi.init(mqtt.deviceName());

    // ── Local HTTP control API (same-network fallback, see HttpApiManager.h) ──
    httpApi.init(config, &state);

    // Arm the hardware watchdog only now, AFTER the blocking initial WiFi
    // connect above has finished — see SafetyMonitor::armWatchdog() for
    // why arming it any earlier caused spurious reboots during setup.
    safety.armWatchdog();

    Serial.println("[Main] Setup complete. Entering control loop.");
    statusLed.setPattern(LedPattern::SLOW_BLINK);   // connecting to broker
}

// ╔══════════════════════════════════════════════════════════════════════╗
// ║  loop()                                                              ║
// ║                                                                      ║
// ║  Module call order is significant:                                   ║
// ║    1. Safety always runs first (no rate limit, cheapest check)       ║
// ║    2. Sensors update state (may set fault flags)                     ║
// ║    3. Safety re-evaluates after fresh sensor data                    ║
// ║    4. Heat-phase state machine sets each heater's target state        ║
// ║    5. Heater and fans drive GPIO                                     ║
// ║    6. Cycle tracks elapsed time and saves checkpoints                ║
// ║    7. Commands from MQTT/HTTP/buttons are applied                    ║
// ║    8. Battery voltage sensed; alarm arbitrated against sensor faults ║
// ║    9. Physical buttons and BOOT button read                          ║
// ║   10. WiFi/MQTT connectivity maintained                              ║
// ║   11. LED reflects overall state                                     ║
// ║   12. Buzzer plays any pending confirm/reject/alarm pattern          ║
// ╚══════════════════════════════════════════════════════════════════════╝
void loop() {
    // 1. Safety first — cheap comparisons, feeds WDT
    safety.update(state, heater);

    // 2. Read sensors (rate-capped; updates state.tempChamber etc.)
    sensors.update(state);

    // 3. Safety second pass — now has fresh sensor data
    safety.update(state, heater);

    // 4. Heat-phase state machine — tells HeaterController what each channel wants
    evaluateHeatPhase();

    // 5. Actuators — HeaterController resolves two-gate per channel, drives relays
    heater.update(state);
    fans.update(state);
    applyFanAutoMode();

    // 5b. Fire any command confirmation queued by LAST iteration's
    // processCommand() — deferred exactly one iteration so it publishes
    // only after the actuator calls above have re-run against the new
    // state (see processCommand()'s comment).
    if (pendingCommandConfirm) {
        pendingCommandConfirm = false;
        mqtt.publishTelemetry(state);
    }

    // 6. Cycle time tracking and checkpoint saves
    cycle.update(state, config);

    // 7. Consume any pending command (MQTT or local HTTP API — same queue)
    processCommand();

    // 8. Battery voltage sense (rate-capped, optional)
    updateBatteryVoltage();

    // 8b. Arbitrate which alarm the buzzer plays — sensor faults (fresh as
    // of step 3's safety re-check) outrank the battery warning.
    updateAlarmPattern();

    // 9. Physical control buttons — writes into state.pending; consumed by
    //    processCommand() on the NEXT iteration (same one-loop latency the
    //    MQTT/HTTP command paths already have).
    buttons.update(state);

    // 9b. Boot button check (WiFi setup portal / factory reset)
    checkBootButton();

    // 10. WiFi / MQTT / local HTTP API maintenance
    wifi.update();
    mqtt.update(state, config);
    httpApi.update();

    // 11. Status LED
    updateLedPattern();
    statusLed.update();

    // 12. Buzzer — advances any one-shot confirm/reject beep or the
    // repeating low-battery alarm set earlier this iteration.
    buzzer.update();

    // Note: no delay() here — all modules use millis() for their own
    // timing, so loop() runs as fast as the hardware allows, which keeps
    // safety response latency to microseconds rather than milliseconds.
}
