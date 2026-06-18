#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── FanController ────────────────────────────────────────────────────
// Abstracts both 2-wire and 4-wire fan wiring behind a common API.
// Backend selected at compile time via Config.h:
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
// Safety note: Fan 1 (intake / circulation) MUST be running whenever
// the heater is on. SafetyMonitor monitors its stall flag for this.

class FanController {
public:
    void init();
    void update(DryerState& state);

    // Set speed 0-100%.  Actual duty = (pct * 255) / 100 → 8-bit LEDC.
    void setFan1Speed(uint8_t pct);
    void setFan2Speed(uint8_t pct);

    int16_t getFan1Rpm() const { return _fan1Rpm; }
    int16_t getFan2Rpm() const { return _fan2Rpm; }
    bool    isFan1Stalled() const { return _fan1Stalled; }
    bool    isFan2Stalled() const { return _fan2Stalled; }

private:
    uint8_t _fan1Pct = 0;
    uint8_t _fan2Pct = 0;
    int16_t _fan1Rpm = -1;
    int16_t _fan2Rpm = -1;
    bool    _fan1Stalled = false;
    bool    _fan2Stalled = false;

    unsigned long _fan1StallStartMs = 0;
    unsigned long _fan2StallStartMs = 0;

#ifdef FAN_WIRING_4PIN_PWM_TACH
    // ── 4-wire backend — tach ISR pulse counters ──────────────────────
    // volatile: written in ISR, read in main loop
    volatile unsigned long _fan1PulseCount = 0;
    volatile unsigned long _fan2PulseCount = 0;
    unsigned long _lastRpmCalcMs = 0;

    // ISR functions must be static (no hidden 'this' pointer).
    // They access the singleton instance via gFanController.
    static void IRAM_ATTR fan1TachISR();
    static void IRAM_ATTR fan2TachISR();
    void calculateRpm();
#endif
};

// Global pointer used by the 4-wire tach ISRs.
// Defined and set in FanController.cpp.
extern FanController* gFanController;
