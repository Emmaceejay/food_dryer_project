#include "HeaterController.h"
#include "Config.h"

void HeaterController::init() {
    _ch[0].pin = PIN_HEATER_RELAY;
    _ch[1].pin = PIN_HEATER2_RELAY;

    for (auto& c : _ch) {
        pinMode(c.pin, OUTPUT);
        digitalWrite(c.pin, RELAY_OFF_LEVEL);  // Heater OFF at boot — explicit safe default
        c.targetOn      = false;
        c.actualOn      = false;
        c.onSinceMs     = 0;
        c.onTimeAccumMs = 0;
    }

    _controlEnabled    = true;
    _dutyWindowStartMs = millis();
    Serial.println("[Heater] Relays initialised — GPIO" + String(PIN_HEATER_RELAY) +
                    " (power-saver) and GPIO" + String(PIN_HEATER2_RELAY) + " (boost) LOW (OFF)");
}

void HeaterController::setControlEnabled(bool enabled) {
    if (_controlEnabled == enabled) return;
    _controlEnabled = enabled;
    if (!enabled) {
        Serial.println("[Heater] SafetyMonitor GATE CLOSED — both heaters cut");
    } else {
        Serial.println("[Heater] SafetyMonitor gate re-opened");
    }
}

void HeaterController::setPowerSaverTarget(bool wantOn) {
    _ch[0].targetOn = wantOn;
}

void HeaterController::setBoostTarget(bool wantOn) {
    _ch[1].targetOn = wantOn;
}

void HeaterController::update(DryerState& state) {
    // Resolve desired output per channel: shared gate + no force-off, AND
    // this channel's own independent target.
    for (auto& c : _ch) {
        bool shouldBeOn = _controlEnabled && c.targetOn && !state.heaterForceOff;
        if (shouldBeOn != c.actualOn) {
            driveChannel(c, shouldBeOn, state);
        }
    }

    // Roll the shared duty-cycle window once per update
    unsigned long now = millis();
    unsigned long windowMs = now - _dutyWindowStartMs;
    if (windowMs >= INTERVAL_DUTY_WINDOW_MS) {
        _dutyWindowStartMs = now;
        for (auto& c : _ch) {
            c.onTimeAccumMs = 0;
            if (c.actualOn) c.onSinceMs = now;
        }
        windowMs = 1;   // avoid division by zero
    }

    updateDutyCycle(_ch[0], state.heater1DutyPct, now, windowMs);
    updateDutyCycle(_ch[1], state.heater2DutyPct, now, windowMs);

    // Keep state in sync
    state.heater1On             = _ch[0].actualOn;
    state.heater2On             = _ch[1].actualOn;
    state.heaterControlEnabled  = _controlEnabled;
}

void HeaterController::driveChannel(HeaterChannel& c, bool on, DryerState& state) {
    c.actualOn = on;
    digitalWrite(c.pin, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
    Serial.printf("[Heater] GPIO%d -> %s (target=%s control=%s forceOff=%s)\n",
                  c.pin,
                  on ? "ON" : "OFF",
                  c.targetOn ? "on" : "off",
                  _controlEnabled ? "enabled" : "DISABLED",
                  state.heaterForceOff ? "yes" : "no");

    if (on) {
        c.onSinceMs = millis();
    } else if (c.onSinceMs > 0) {
        // Accumulate on-time into rolling duty window
        c.onTimeAccumMs += (millis() - c.onSinceMs);
        c.onSinceMs = 0;
    }
}

void HeaterController::updateDutyCycle(HeaterChannel& c, uint8_t& outDutyPct, unsigned long now, unsigned long windowMs) {
    unsigned long liveOnTime = c.onTimeAccumMs;
    if (c.actualOn && c.onSinceMs > 0) {
        liveOnTime += (now - c.onSinceMs);
    }

    if (windowMs > 0) {
        outDutyPct = (uint8_t)((liveOnTime * 100UL) / windowMs);
    }
}
