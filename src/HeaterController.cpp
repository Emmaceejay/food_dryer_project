#include "HeaterController.h"
#include "Config.h"

void HeaterController::init() {
    pinMode(PIN_HEATER_RELAY, OUTPUT);
    digitalWrite(PIN_HEATER_RELAY, RELAY_OFF_LEVEL);  // Heater OFF at boot — explicit safe default
    _controlEnabled    = true;
    _targetOn          = false;
    _actualOn          = false;
    _dutyWindowStartMs = millis();
    _onTimeAccumMs     = 0;
    _heaterOnSinceMs   = 0;
    Serial.println("[Heater] Relay initialised — GPIO" + String(PIN_HEATER_RELAY) + " LOW (OFF)");
}

void HeaterController::setControlEnabled(bool enabled) {
    if (_controlEnabled == enabled) return;
    _controlEnabled = enabled;
    if (!enabled) {
        Serial.println("[Heater] SafetyMonitor GATE CLOSED — heater cut");
    } else {
        Serial.println("[Heater] SafetyMonitor gate re-opened");
    }
}

void HeaterController::setTargetState(bool wantOn) {
    _targetOn = wantOn;
}

void HeaterController::update(DryerState& state) {
    // Resolve desired output: both gates must be open AND no force-off
    bool shouldBeOn = _controlEnabled && _targetOn && !state.heaterForceOff;

    if (shouldBeOn != _actualOn) {
        driveGpio(shouldBeOn, state);
    }

    updateDutyCycle(state);

    // Keep state in sync
    state.heaterOn             = _actualOn;
    state.heaterControlEnabled = _controlEnabled;
}

void HeaterController::driveGpio(bool on, DryerState& state) {
    _actualOn = on;
    digitalWrite(PIN_HEATER_RELAY, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
    Serial.printf("[Heater] Relay → %s (target=%s control=%s forceOff=%s)\n",
                  on ? "ON" : "OFF",
                  _targetOn ? "on" : "off",
                  _controlEnabled ? "enabled" : "DISABLED",
                  state.heaterForceOff ? "yes" : "no");

    if (on) {
        _heaterOnSinceMs = millis();
    } else if (_heaterOnSinceMs > 0) {
        // Accumulate on-time into rolling duty window
        _onTimeAccumMs += (millis() - _heaterOnSinceMs);
        _heaterOnSinceMs = 0;
    }
}

void HeaterController::updateDutyCycle(DryerState& state) {
    unsigned long now = millis();

    // Add any current on-time to accumulator (without resetting the counter)
    unsigned long liveOnTime = _onTimeAccumMs;
    if (_actualOn && _heaterOnSinceMs > 0) {
        liveOnTime += (now - _heaterOnSinceMs);
    }

    // Roll the window
    unsigned long windowMs = now - _dutyWindowStartMs;
    if (windowMs >= INTERVAL_DUTY_WINDOW_MS) {
        // Reset window
        _dutyWindowStartMs = now;
        _onTimeAccumMs     = _actualOn ? 0 : 0;
        if (_actualOn) _heaterOnSinceMs = now;
        windowMs  = 1;   // avoid division by zero
        liveOnTime = 0;
    }

    if (windowMs > 0) {
        state.heaterDutyPct = (uint8_t)((liveOnTime * 100UL) / windowMs);
    }
}
