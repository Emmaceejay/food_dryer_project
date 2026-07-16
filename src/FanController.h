#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── FanController ────────────────────────────────────────────────────
// Abstracts the single exhaust fan behind a common API, for 2-wire and
// 4-wire fan wiring. Backend selected at compile time via Config.h:
//
//   FAN_WIRING_2PIN_MOSFET    (default)
//     Fan speed driven by a low-side N-MOSFET gate via ESP32 LEDC PWM
//     at ~1 kHz. No RPM feedback. getFanRpm() always returns -1.
//
//   FAN_WIRING_4PIN_PWM_TACH
//     Fan's built-in PWM control pin driven at 25 kHz (ATX standard).
//     Open-collector tach output (2 pulses/rev) read via GPIO interrupt.
//     getFanRpm() returns live RPM; stall detection is active.
//
// Note: the two heater+fan combo units (see HeaterController) each have
// their own integrated fan wired to their own heater relay — those are not
// controlled through this class. This class only controls the single,
// separate exhaust fan that runs continuously through the drying cycle.
//
// Safety note: the exhaust fan MUST be running whenever either heater is
// on. SafetyMonitor monitors its stall flag for this.

class FanController {
public:
    void init();
    void update(DryerState& state);

    // Set speed 0-100%.  Actual duty = (pct * 255) / 100 → 8-bit LEDC.
    void setFan1Speed(uint8_t pct);

    int16_t getFan1Rpm() const { return _fan1Rpm; }
    bool    isFan1Stalled() const { return _fan1Stalled; }

private:
    uint8_t _fan1Pct = 0;
    int16_t _fan1Rpm = -1;
    bool    _fan1Stalled = false;

    unsigned long _fan1StallStartMs = 0;

#ifdef FAN_WIRING_4PIN_PWM_TACH
    // ── 4-wire backend — tach ISR pulse counter ───────────────────────
    // volatile: written in ISR, read in main loop
    volatile unsigned long _fan1PulseCount = 0;
    unsigned long _lastRpmCalcMs = 0;

    // ISR functions must be static (no hidden 'this' pointer).
    // They access the singleton instance via gFanController.
    static void IRAM_ATTR fan1TachISR();
    void calculateRpm();
#endif
};

// Global pointer used by the 4-wire tach ISR.
// Defined and set in FanController.cpp.
extern FanController* gFanController;
