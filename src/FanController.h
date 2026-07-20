#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── FanController ────────────────────────────────────────────────────
// The single, separate exhaust fan — 2-wire DC, switched fully on/off
// by relay. No speed variation, no RPM feedback: fan speed is binary,
// 0% = relay open (off), any % > 0 = relay closed (on).
//
// Note: the two heater+fan combo units (see HeaterController) each have
// their own integrated fan wired to their own heater relay — those are not
// controlled through this class. This class only controls the single,
// separate exhaust fan that runs continuously through the drying cycle.

class FanController {
public:
    void init();
    void update(DryerState& state);

    // Set speed 0-100%. Relay: 0% = off, any value > 0% = on.
    void setFan1Speed(uint8_t pct);

private:
    uint8_t _fan1Pct = 0;
};
