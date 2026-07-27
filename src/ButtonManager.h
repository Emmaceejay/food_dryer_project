#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── Physical local-control buttons ───────────────────────────────────
// Two momentary push-to-GND buttons (PIN_BTN_START_PAUSE, PIN_BTN_STOP —
// see Config.h), independent of WiFi/MQTT/HTTP. Basic control only:
// profile/target-temp/alert-ack stay app-only.
//
// Both buttons stage a command into state.pending exactly like MQTT/HTTP
// do (see CommandParser) — processCommand() in main.cpp then validates
// and applies it the same way regardless of source, so accept/reject
// rules and the confirm/reject beep are inherited for free.
//
// Call init() once in setup(), update(state) every loop() iteration.

class ButtonManager {
public:
    void init();
    void update(DryerState& state);

private:
    // Start/Pause/Resume: debounced single press (not hold-based — a
    // normal-speed control). _spFired latches so one physical press
    // stages exactly one command, however long the button stays held.
    bool          _spHeld    = false;
    bool          _spFired   = false;
    unsigned long _spPressMs = 0;

    // Stop: hold-to-confirm, same shape as main.cpp's checkBootButton()
    // hold-tier pattern. _stopFired latches so it fires once per hold,
    // not repeatedly while held past the threshold.
    bool          _stopHeld    = false;
    bool          _stopFired   = false;
    unsigned long _stopPressMs = 0;

    void stageCycleAction(DryerState& state, const char* action);
};
