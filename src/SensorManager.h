#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── SensorManager ────────────────────────────────────────────────────
// Owns both DHT22 instances and reads them on a ≥2.5 s cadence
// (DHT22 requires ≥2 s between samples).
//
// On a successful read  → updates state + clears the fault flag for that sensor.
// On a failed read      → increments the consecutive-failure counter.
//   Inlet  sensor fault : alert flagged but heater is NOT cut (inlet is
//                         used for differential telemetry, not the safety loop).
//   Chamber sensor fault: alert flagged AND heater permission is cut via
//                         state.heaterControlEnabled = false — SafetyMonitor
//                         re-evaluates this on the next call.
//
// The last-known good value is retained for telemetry display even when
// a read fails; NAN is only reported on boot until the first good read.
//
// IMPORTANT: SensorManager NEVER substitutes a fake/stale value into the
// control logic on failure — it only retains it for display and lets
// SafetyMonitor decide what to do with the fault flag.

class SensorManager {
public:
    void init();
    void update(DryerState& state);

    bool isInletHealthy()   const { return _inletFails   < 3; }
    bool isChamberHealthy() const { return _chamberFails < 3; }

private:
    unsigned long _lastReadMs   = 0;
    uint8_t       _inletFails   = 0;
    uint8_t       _chamberFails = 0;
    // Retained last-good values for telemetry display
    float _lastTempInlet    = NAN;
    float _lastHumInlet     = NAN;
    float _lastTempChamber  = NAN;
    float _lastHumChamber   = NAN;
};
