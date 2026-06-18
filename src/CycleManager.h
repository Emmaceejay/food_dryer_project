#pragma once
#include <Arduino.h>
#include "DryerState.h"
#include "ConfigManager.h"

// ── CycleManager ─────────────────────────────────────────────────────
// Manages the drying cycle state machine:
//
//   IDLE → RUNNING → PAUSED → RUNNING → COMPLETED / STOPPED
//   INTERRUPTED (set on boot if checkpoint shows RUNNING)
//
// Tracks elapsed time accurately across pauses.
// Persists a checkpoint every INTERVAL_CHECKPOINT_MS via ConfigManager
// so a mid-cycle power loss can be recovered.
//
// On boot with INTERRUPTED state, fans are resumed at profile-default
// speeds but heater STAYS OFF until the operator explicitly sends
// "cycle_action":"resume" — see plan Section 5, power-restore design.
//
// Drying completion detection
// ───────────────────────────
// Every sensor tick, CycleManager computes the absolute humidity (g/m³)
// of the inlet air and chamber air, then tracks:
//
//   ΔAH = AH_chamber − AH_inlet
//
// Why absolute humidity and not RH%?  The chamber is ~60–70 °C, the inlet
// is ambient (~25 °C).  Hot air holds far more water, so the same physical
// water content reads as much lower RH% at high temperature.  Comparing
// RH% directly across the two sensors gives a wildly wrong result.
// Converting both to g/m³ first puts them on the same scale.
//
// Completion criterion:
//   ΔAH < profile.dryDoneThresholdGm3 for DRY_COMPLETE_HOLD_MS (30 min)
//
// When the hold expires the cycle auto-completes (COMPLETED state) and
// ALERT_DRY_COMPLETE is raised in alertFlags for the app to notify the
// operator.  The heater stops because evaluateHysteresis() gates on
// cycleState == RUNNING — no special heater-cut path needed.

class CycleManager {
public:
    void init(DryerState& state, ConfigManager& cfg);
    void update(DryerState& state, ConfigManager& cfg);

    // Called from command handler in main.cpp
    void start(DryerState& state, ConfigManager& cfg);
    void pause(DryerState& state, ConfigManager& cfg);
    void resume(DryerState& state, ConfigManager& cfg);
    void stop(DryerState& state, ConfigManager& cfg);
    void complete(DryerState& state, ConfigManager& cfg);  // auto-called at end of estimated duration

private:
    unsigned long _cycleStartMs       = 0;
    unsigned long _pausedAtMs         = 0;
    unsigned long _totalPausedMs      = 0;
    unsigned long _lastCheckpointMs   = 0;

    // ── Drying completion detection ──────────────────────────────────
    unsigned long _dryDoneStartMs     = 0;      // millis() when ΔAH first dropped below threshold
                                                 // 0 = not yet below threshold
    float         _peakDeltaAH        = 0.0f;   // highest ΔAH seen this batch (for progress calc)
    float         _dryDoneThresholdGm3 = 1.5f;  // copied from active profile at start()

    // Returns AH in g/m³ from temperature (°C) and relative humidity (%)
    // Uses the Magnus approximation for saturation vapour pressure.
    static float absoluteHumidity(float tempC, float rhPct);

    // Run every sensor tick while RUNNING.  Returns true if the cycle
    // was just completed (caller must return immediately from update()).
    bool checkDryingComplete(DryerState& state, ConfigManager& cfg);

    static String generateBatchId(const String& profileId);
    unsigned long computeElapsedSec() const;
};
