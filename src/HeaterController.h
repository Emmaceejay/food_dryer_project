#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── HeaterController ─────────────────────────────────────────────────
// Controls the relay/SSR that switches the 12 V DC heater.
//
// TWO-GATE DESIGN (key safety invariant):
//   _controlEnabled   — SafetyMonitor permission gate. Only SafetyMonitor
//                        calls setControlEnabled(). Setting this false cuts
//                        the heater immediately, regardless of what the
//                        hysteresis controller wants.
//   _targetOn         — Hysteresis output: "would like heater on".
//
//   Actual GPIO HIGH only when:  _controlEnabled == true  AND
//                                _targetOn         == true AND
//                                !state.heaterForceOff
//
// There is intentionally NO public "force heater on" method.
// If a manual heat boost is ever needed it must be implemented as
// "heat until safety limit" so SafetyMonitor's gate still applies.
//
// DEPENDENCY RULE: HeaterController MUST NOT #include any WiFi or MQTT
// header. If that ever happens it means safety logic is leaking into
// the network layer — fix it before committing.

class HeaterController {
public:
    void init();
    void update(DryerState& state);

    // Called only by SafetyMonitor
    void setControlEnabled(bool enabled);

    // Called by main loop() hysteresis evaluation
    void setTargetState(bool wantOn);

    bool isControlEnabled() const { return _controlEnabled; }
    bool isActuallyOn()     const { return _actualOn; }

private:
    bool _controlEnabled = true;
    bool _targetOn       = false;
    bool _actualOn       = false;

    // Duty-cycle rolling window
    unsigned long _dutyWindowStartMs = 0;
    unsigned long _onTimeAccumMs     = 0;
    unsigned long _heaterOnSinceMs   = 0;

    void driveGpio(bool on, DryerState& state);
    void updateDutyCycle(DryerState& state);
};
