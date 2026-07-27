#include "ButtonManager.h"
#include "Config.h"

void ButtonManager::init() {
    pinMode(PIN_BTN_START_PAUSE, INPUT_PULLUP);
    pinMode(PIN_BTN_STOP, INPUT_PULLUP);
}

void ButtonManager::stageCycleAction(DryerState& state, const char* action) {
    if (!state.pending.cycleAction.isEmpty()) {
        // Something (MQTT/HTTP) already staged a command this tick —
        // never clobber it. See ButtonManager.h class comment.
        Serial.printf("[Buttons] '%s' dropped — a command is already pending this tick.\n", action);
        return;
    }
    state.pending.cycleAction = action;
    state.pending.hasCommand  = true;
    Serial.printf("[Buttons] cycle_action=%s\n", action);
}

void ButtonManager::update(DryerState& state) {
    // ── Start/Pause/Resume — debounced single press ───────────────────
    bool spPressed = (digitalRead(PIN_BTN_START_PAUSE) == LOW);   // active LOW
    if (!spPressed) {
        _spHeld  = false;
        _spFired = false;
    } else {
        if (!_spHeld) {
            _spHeld    = true;
            _spPressMs = millis();
        } else if (!_spFired && millis() - _spPressMs >= BUTTON_DEBOUNCE_MS) {
            _spFired = true;

            const char* action = nullptr;
            switch (state.cycleState) {
                case CycleState::IDLE:
                case CycleState::STOPPED:
                case CycleState::COMPLETED:
                    action = "start";
                    break;
                case CycleState::RUNNING:
                    action = "pause";
                    break;
                case CycleState::PAUSED:
                case CycleState::INTERRUPTED:
                    action = "resume";
                    break;
            }
            if (action) stageCycleAction(state, action);
        }
    }

    // ── Stop — hold ~1s to confirm ─────────────────────────────────────
    bool stopPressed = (digitalRead(PIN_BTN_STOP) == LOW);   // active LOW
    if (!stopPressed) {
        _stopHeld  = false;
        _stopFired = false;
    } else {
        if (!_stopHeld) {
            _stopHeld    = true;
            _stopPressMs = millis();
        } else if (!_stopFired && millis() - _stopPressMs >= BUTTON_STOP_HOLD_MS) {
            _stopFired = true;
            stageCycleAction(state, "stop");
        }
    }
}
