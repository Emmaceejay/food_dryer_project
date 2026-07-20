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
#include "SensorManager.h"
#include "FanController.h"
#include "HeaterController.h"
#include "SafetyMonitor.h"
#include "DryingProfileManager.h"
#include "ConfigManager.h"
#include "CycleManager.h"
#include "WiFiManager_App.h"
#include "MqttManager.h"

// ── Global state ──────────────────────────────────────────────────────
static DryerState         state;

// ── Module instances ──────────────────────────────────────────────────
static StatusLed          statusLed;
static SensorManager      sensors;
static FanController      fans;
static HeaterController   heater;
static SafetyMonitor      safety;
static DryingProfileManager profiles;
static ConfigManager      config;
static CycleManager       cycle;
static WiFiManager_App    wifi;
static MqttManager        mqtt;

// ── Deferred command-confirmation publish ──────────────────────────────
// Set by processCommand(), consumed one loop() iteration later — see its
// comment for why this can't just publish immediately.
static bool pendingCommandConfirm = false;

// ── Battery ADC ────────────────────────────────────────────────────────
static unsigned long lastBatReadMs = 0;

static void updateBatteryVoltage() {
    if (millis() - lastBatReadMs < INTERVAL_BATSENSE_MS) return;
    lastBatReadMs = millis();
    uint32_t mV = analogReadMilliVolts(PIN_BATTERY_SENSE);
    state.batteryVoltage = (float)mV * VBAT_DIVIDER_RATIO / 1000.0f;
}

// ── Factory reset (hold BOOT button) ───────────────────────────────────
static unsigned long bootButtonPressedMs = 0;
static bool          bootButtonHeld      = false;

static void checkFactoryReset() {
    bool pressed = (digitalRead(PIN_FACTORY_RESET) == LOW);   // active LOW
    if (pressed) {
        if (!bootButtonHeld) {
            bootButtonHeld      = true;
            bootButtonPressedMs = millis();
        } else if (millis() - bootButtonPressedMs >= FACTORY_RESET_HOLD_MS) {
            Serial.println("[Main] !! FACTORY RESET triggered — wiping config.");
            config.factoryReset();
            delay(300);
            ESP.restart();
        }
    } else {
        bootButtonHeld = false;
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

    // ── cycle_action ─────────────────────────────────────────────────
    if (cmd.cycleAction == "start") {
        cycle.start(state, config);
    } else if (cmd.cycleAction == "pause") {
        cycle.pause(state, config);
    } else if (cmd.cycleAction == "resume") {
        cycle.resume(state, config);
    } else if (cmd.cycleAction == "stop") {
        cycle.stop(state, config);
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
        }
    }

    cmd.clear();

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
    wifi.init();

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
// ║    7. Commands from MQTT are applied                                 ║
// ║    8. WiFi/MQTT connectivity maintained                              ║
// ║    9. LED reflects overall state                                     ║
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

    // 7. Consume any pending MQTT command
    processCommand();

    // 8. Battery voltage sense (rate-capped, optional)
    updateBatteryVoltage();

    // 9. Factory reset check
    checkFactoryReset();

    // 10. WiFi / MQTT maintenance
    wifi.update();
    mqtt.update(state, config);

    // 11. Status LED
    updateLedPattern();
    statusLed.update();

    // Note: no delay() here — all modules use millis() for their own
    // timing, so loop() runs as fast as the hardware allows, which keeps
    // safety response latency to microseconds rather than milliseconds.
}
