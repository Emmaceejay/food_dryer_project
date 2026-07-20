#include "SafetyMonitor.h"
#include "Config.h"
#include <esp_task_wdt.h>

// Watchdog timeout (seconds). If the main loop doesn't call
// esp_task_wdt_reset() within this window the device reboots.
static constexpr uint32_t WDT_TIMEOUT_S = 10;

void SafetyMonitor::init() {
    _heaterPermitted       = true;
    _overtempLatched       = false;

    Serial.println("[Safety] SafetyMonitor initialised.");
}

void SafetyMonitor::armWatchdog() {
    // Enable task watchdog for the current task (main loop). Deliberately
    // NOT done in init(): init() runs before the initial (blocking) WiFi
    // connect in setup(), which can legitimately block for a while without
    // ever returning to loop() — feedWatchdog() only runs from inside
    // update(), which is only called from loop(). Arming this early once
    // caused the device to hard-reboot every WDT_TIMEOUT_S seconds for as
    // long as that blocking wait lasted, since the watchdog had no chance
    // to be fed.
    esp_task_wdt_init(WDT_TIMEOUT_S, true);
    esp_task_wdt_add(nullptr);   // nullptr = current task

    Serial.println("[Safety] Watchdog armed. WDT timeout = "
                   + String(WDT_TIMEOUT_S) + " s");
}

void SafetyMonitor::update(DryerState& state, HeaterController& heater) {
    feedWatchdog();
    checkOvertemp(state, heater);
    checkSensorFault(state, heater);

    // If all faults cleared and no latch → permit heater
    bool anyFault = (state.alertFlags &
                     (ALERT_OVERTEMP | ALERT_SENSOR_FAULT_CHAMBER));
    if (!anyFault && !_overtempLatched && !_heaterPermitted) {
        permitHeater(heater);
    }
}

// ── Private ──────────────────────────────────────────────────────────

void SafetyMonitor::checkOvertemp(DryerState& state, HeaterController& heater) {
    if (isnan(state.tempChamber)) return;   // no data yet — let sensor-fault path handle it

    if (state.tempChamber >= OVERTEMP_CUTOFF_C) {
        if (!_overtempLatched) {
            _overtempLatched = true;
            state.alertFlags |= ALERT_OVERTEMP;
            Serial.printf("[Safety] !! OVERTEMP — chamber=%.1f°C  cutoff=%.1f°C\n",
                          state.tempChamber, (float)OVERTEMP_CUTOFF_C);
            cutHeater(heater, "OVERTEMP");
        }
        return;
    }

    // Below cutoff — check if latch can be released
    if (_overtempLatched) {
        float recoveryThreshold = state.targetTemp + OVERTEMP_RECOVERY_MARGIN;
        if (state.tempChamber <= recoveryThreshold) {
            // Temperature has recovered — still LATCHED until operator acks
            // (app sends ack_alerts, handled by main loop applying pending.ackAlerts)
            Serial.printf("[Safety] Chamber cooled (%.1f°C ≤ %.1f°C). "
                          "Waiting for operator ack to clear OVERTEMP latch.\n",
                          state.tempChamber, recoveryThreshold);
        }
    }
}

void SafetyMonitor::checkSensorFault(DryerState& state, HeaterController& heater) {
    bool chamberFault = (state.alertFlags & ALERT_SENSOR_FAULT_CHAMBER);

    if (chamberFault) {
        if (_heaterPermitted) {
            cutHeater(heater, "CHAMBER_SENSOR_FAULT");
        }
    } else {
        // Chamber sensor fault cleared (SensorManager auto-clears the flag on recovery)
        // Only re-permit if overtemp is also not latched
        if (!_heaterPermitted && !_overtempLatched) {
            Serial.println("[Safety] Chamber sensor recovered.");
        }
    }
}

void SafetyMonitor::feedWatchdog() {
    esp_task_wdt_reset();
}

void SafetyMonitor::cutHeater(HeaterController& heater, const char* reason) {
    _heaterPermitted = false;
    heater.setControlEnabled(false);
    Serial.printf("[Safety] Heater DISABLED — reason: %s\n", reason);
}

void SafetyMonitor::permitHeater(HeaterController& heater) {
    _heaterPermitted = true;
    heater.setControlEnabled(true);
    Serial.println("[Safety] Heater permission RESTORED");
}

// Called from main loop when the operator has acknowledged alerts
// (pending.ackAlerts == true, both conditions below must be met):
//   1. Temperature has dropped below targetTemp + OVERTEMP_RECOVERY_MARGIN
//   2. The operator has explicitly sent ack_alerts via the app
void SafetyMonitor::operatorAckAlerts(DryerState& state, HeaterController& heater) {
    if (!_overtempLatched) return;

    float recoveryThreshold = state.targetTemp + OVERTEMP_RECOVERY_MARGIN;
    if (state.tempChamber <= recoveryThreshold || isnan(state.tempChamber)) {
        _overtempLatched = false;
        state.alertFlags &= ~ALERT_OVERTEMP;
        Serial.println("[Safety] OVERTEMP latch cleared by operator ack.");
        // Re-permit heater if no other faults remain
        bool otherFaults = (state.alertFlags & ALERT_SENSOR_FAULT_CHAMBER);
        if (!otherFaults) {
            permitHeater(heater);
        }
    } else {
        Serial.printf("[Safety] Ack rejected — chamber still %.1f°C, need ≤ %.1f°C\n",
                      state.tempChamber, recoveryThreshold);
    }
}
