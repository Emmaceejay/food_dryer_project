#pragma once
#include <Arduino.h>
#include "DryerState.h"
#include "HeaterController.h"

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
//  3. Hardware watchdog feed
//       If loop() ever hangs, the hardware WDT reboots the device.
//       Armed by armWatchdog(), NOT init() — see that method's comment
//       for why the split matters.
//
// No exhaust-fan-stall detection: that requires RPM/tach sensing, which
// requires PWM fan wiring — this build has neither (relay-only fan
// control, see FanController).
//
// No physical thermal fuse backs this up in this build — OVERTEMP_CUTOFF_C
// (85°C, firmware-only) is the sole hard temperature ceiling. It depends on
// the chamber DHT22 reading correctly and the firmware itself running; the
// watchdog covers the latter (a hung loop() reboots), but there is no
// hardware-independent cutoff if the sensor reads wrong while the chamber
// is actually overheating.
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
    void update(DryerState& state, HeaterController& heater);

    bool isHeaterPermitted() const { return _heaterPermitted; }

    // Called from main loop when operator sends ack_alerts command.
    // Validates that temperature has actually recovered before clearing the latch.
    void operatorAckAlerts(DryerState& state, HeaterController& heater);

private:
    bool _heaterPermitted   = true;
    bool _overtempLatched   = false;

    void checkOvertemp(DryerState& state, HeaterController& heater);
    void checkSensorFault(DryerState& state, HeaterController& heater);
    void feedWatchdog();
    void cutHeater(HeaterController& heater, const char* reason);
    void permitHeater(HeaterController& heater);
};
