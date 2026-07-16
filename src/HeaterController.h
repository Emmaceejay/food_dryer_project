#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── HeaterController ─────────────────────────────────────────────────
// Drives the relays/SSRs for the TWO independent 12V DC heater+fan combo
// units (each unit's integrated fan shares its unit's relay — there is no
// separate fan channel per unit). The two channels are targeted
// INDEPENDENTLY (see main.cpp's evaluateHeatPhase() BOOST/MAINTAIN state
// machine) but share a single safety gate.
//
// TWO-GATE DESIGN (key safety invariant), applied per channel:
//   _controlEnabled   — SafetyMonitor permission gate, SHARED across both
//                        channels. Only SafetyMonitor calls
//                        setControlEnabled(). Setting this false cuts BOTH
//                        heaters immediately, regardless of what the
//                        heat-phase state machine wants — overtemp/sensor
//                        fault/fan-stall are chamber-wide hazards, so there
//                        is no scenario where only one channel should be
//                        cut for safety.
//   targetOn          — Per-channel heat-phase output: "would like this
//                        heater on". Set independently via
//                        setPowerSaverTarget() / setBoostTarget().
//
//   Actual GPIO HIGH for a channel only when:  _controlEnabled == true AND
//                                               channel.targetOn == true AND
//                                               !state.heaterForceOff
//
// There is intentionally NO public "force heater on" method, for either
// channel. If a manual heat boost is ever needed it must be implemented as
// "heat until safety limit" so SafetyMonitor's gate still applies.
//
// DEPENDENCY RULE: HeaterController MUST NOT #include any WiFi or MQTT
// header. If that ever happens it means safety logic is leaking into
// the network layer — fix it before committing.

struct HeaterChannel {
    uint8_t       pin;
    bool          targetOn       = false;
    bool          actualOn       = false;
    unsigned long onSinceMs      = 0;
    unsigned long onTimeAccumMs  = 0;
};

class HeaterController {
public:
    void init();
    void update(DryerState& state);

    // Called only by SafetyMonitor — shared gate, cuts/permits both channels
    void setControlEnabled(bool enabled);

    // Called by main loop()'s heat-phase state machine
    void setPowerSaverTarget(bool wantOn);   // channel 0 — PIN_HEATER_RELAY
    void setBoostTarget(bool wantOn);        // channel 1 — PIN_HEATER2_RELAY

    bool isControlEnabled() const { return _controlEnabled; }
    bool isPowerSaverOn()   const { return _ch[0].actualOn; }
    bool isBoostOn()        const { return _ch[1].actualOn; }

private:
    bool _controlEnabled = true;
    HeaterChannel _ch[2];   // [0] = power-saver (GPIO23), [1] = boost (GPIO25)

    // Duty-cycle rolling window — shared window timing, per-channel accumulators
    unsigned long _dutyWindowStartMs = 0;

    void driveChannel(HeaterChannel& c, bool on, DryerState& state);
    void updateDutyCycle(HeaterChannel& c, uint8_t& outDutyPct, unsigned long now, unsigned long windowMs);
};
