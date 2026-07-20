#pragma once
#include <Arduino.h>
#include "DryerState.h"
#include "HeaterController.h"
#include "FanController.h"

// ── SafetyMonitor ────────────────────────────────────────────────────
// The most important module. Runs every loop() iteration with no
// rate-limiting — cheap comparisons, immediate GPIO response.
//
// Responsibilities:
//  1. Overtemp hard cutoff (OVERTEMP_CUTOFF_C = 85°C)
//       Latched: heater stays cut until BOTH conditions clear:
//         (a) chamber temp ≤ targetTemp + OVERTEMP_RECOVERY_MARGIN
//         (b) explicit ack_alerts command from the app (or button reset)
//
//  2. Chamber sensor fault fail-safe
//       ≥ SENSOR_FAULT_THRESHOLD consecutive bad reads → cut heater.
//       Auto-clears when the sensor recovers (unlike overtemp).
//
//  3. Fan-stall detection (4-wire backend only)
//       Exhaust fan stalled while either heater channel is on → cut both
//       heaters immediately (single shared safety gate).
//
//  4. Hardware thermal-fuse sense (GPIO 34, optional)
//       Logs and flags when the physical fuse has tripped.
//
//  5. Hardware watchdog feed
//       If loop() ever hangs, the hardware WDT reboots the device —
//       cheaper first defence than the physical fuse for firmware bugs.
//       Armed by armWatchdog(), NOT init() — see that method's comment
//       for why the split matters.
//
// DEPENDENCY RULE: This file MUST NOT #include any WiFi or MQTT header.

class SafetyMonitor {
public:
    void init();

    // Arms the hardware task watchdog (see .cpp for the timeout value).
    // Call this ONLY once the caller is about to enter the real,
    // fast-cycling loop() — i.e. AFTER any blocking one-time setup work
    // (like the initial WiFi captive-portal connect) has finished. If
    // armed before a long blocking call, the watchdog has no way to be
    // fed during that call and will force-reboot the device on its own
    // timeout, independent of and much sooner than whatever timeout the
    // blocking call itself uses.
    void armWatchdog();

    // Call every loop() iteration — no rate-limiting needed
    void update(DryerState& state, HeaterController& heater, FanController& fans);

    bool isHeaterPermitted() const { return _heaterPermitted; }

    // Called from main loop when operator sends ack_alerts command.
    // Validates that temperature has actually recovered before clearing the latch.
    void operatorAckAlerts(DryerState& state, HeaterController& heater);

private:
    bool _heaterPermitted   = true;
    bool _overtempLatched   = false;
    bool _thermalFuseWasPulled = false;

    void checkOvertemp(DryerState& state, HeaterController& heater);
    void checkSensorFault(DryerState& state, HeaterController& heater);
    void checkFanStall(DryerState& state, HeaterController& heater, FanController& fans);
    void checkHardwareFuse(DryerState& state);
    void feedWatchdog();
    void cutHeater(HeaterController& heater, const char* reason);
    void permitHeater(HeaterController& heater);
};
