#include "CycleManager.h"
#include "Config.h"
#include "DryingProfiles.h"

// ── init ─────────────────────────────────────────────────────────────
void CycleManager::init(DryerState& state, ConfigManager& cfg) {
    ConfigManager::CycleCheckpoint cp = cfg.loadCycleCheckpoint();

    if (cp.valid && cp.cycleState == CycleState::RUNNING) {
        // Power was lost mid-cycle — put into INTERRUPTED state
        state.cycleState  = CycleState::INTERRUPTED;
        state.activeProfile = cp.profileId;
        state.targetTemp    = cp.targetTemp;
        state.elapsedSec    = cp.elapsedSec;
        state.batchId       = cp.batchId;
        state.alertFlags   |= ALERT_RESUMED_AFTER_RESTART;

        // Restore timing so elapsed accumulates from the checkpoint value
        // (we don't know exactly how long the power was out, so we trust
        //  the last checkpoint's elapsed_sec rather than guessing)
        _cycleStartMs  = millis() - (cp.elapsedSec * 1000UL);
        _totalPausedMs = 0;
        _pausedAtMs    = millis();   // treat as paused until resume command

        Serial.printf("[Cycle] Restart detected — restoring interrupted cycle: "
                      "profile=%s elapsed=%lus\n",
                      cp.profileId.c_str(), cp.elapsedSec);
        Serial.println("[Cycle] Heater stays OFF until operator sends 'resume' command.");
    } else {
        state.cycleState = CycleState::IDLE;
        cfg.clearCycleCheckpoint();
    }

    _lastCheckpointMs = millis();
}

// ── update ────────────────────────────────────────────────────────────
void CycleManager::update(DryerState& state, ConfigManager& cfg) {
    if (state.cycleState != CycleState::RUNNING) return;

    state.elapsedSec = computeElapsedSec();

    // Estimate remaining time from the active profile's max duration.
    // This is informational only — operator must use visual/texture checks.
    unsigned long durationSec = (unsigned long)
        BUILTIN_PROFILES[0].durationMaxHours * 3600UL;   // fallback

    for (uint8_t i = 0; i < BUILTIN_PROFILE_COUNT; i++) {
        if (state.activeProfile == BUILTIN_PROFILES[i].id) {
            durationSec = (unsigned long)BUILTIN_PROFILES[i].durationMaxHours * 3600UL;
            break;
        }
    }
    state.estimatedRemSec =
        (state.elapsedSec < durationSec) ? (durationSec - state.elapsedSec) : 0;

    // ── Drying completion detection (sensor-based) ────────────────────
    // Runs on every sensor update. Returns true (and transitions to COMPLETED)
    // when ΔAH has held below the profile threshold for 30 minutes.
    // This path can complete the cycle before the timer reaches zero.
    if (checkDryingComplete(state, cfg)) return;

    // ── Time-based auto-complete (safety net) ────────────────────────
    // Only fires if the sensor-based detection never triggered — e.g., if
    // one DHT22 fails mid-batch.  The operator should not rely on this alone.
    if (state.estimatedRemSec == 0) {
        Serial.println("[Cycle] Max duration reached — completing cycle.");
        complete(state, cfg);
        return;
    }

    // Periodic checkpoint save
    if (millis() - _lastCheckpointMs >= INTERVAL_CHECKPOINT_MS) {
        cfg.saveCycleCheckpoint(state);
        _lastCheckpointMs = millis();
    }
}

// ── State transitions ─────────────────────────────────────────────────
void CycleManager::start(DryerState& state, ConfigManager& cfg) {
    if (state.cycleState == CycleState::RUNNING) return;

    _cycleStartMs     = millis();
    _pausedAtMs       = 0;
    _totalPausedMs    = 0;
    _lastCheckpointMs = millis();

    // Reset drying completion detection for fresh batch
    _dryDoneStartMs        = 0;
    _peakDeltaAH           = 0.0f;
    _dryDoneThresholdGm3   = state.dryDoneThresholdGm3;  // set by DryingProfileManager

    state.cycleState        = CycleState::RUNNING;
    state.elapsedSec        = 0;
    state.estimatedRemSec   = 0;
    state.batchId           = generateBatchId(state.activeProfile);
    state.alertFlags       &= ~(ALERT_RESUMED_AFTER_RESTART | ALERT_DRY_COMPLETE);
    state.moistureDeltaGm3  = NAN;
    state.dryProgressPct    = 0;
    state.heatPhase         = HeatPhase::BOOST;   // fresh batch — both heaters ramp together

    cfg.setLastProfileId(state.activeProfile);
    cfg.saveCycleCheckpoint(state);

    Serial.printf("[Cycle] Started — profile=%s batch=%s dryThreshold=%.2f g/m³\n",
                  state.activeProfile.c_str(), state.batchId.c_str(),
                  _dryDoneThresholdGm3);
}

void CycleManager::pause(DryerState& state, ConfigManager& cfg) {
    if (state.cycleState != CycleState::RUNNING) return;
    _pausedAtMs    = millis();
    state.cycleState = CycleState::PAUSED;
    cfg.saveCycleCheckpoint(state);
    Serial.println("[Cycle] Paused at " + String(state.elapsedSec) + " s elapsed.");
}

void CycleManager::resume(DryerState& state, ConfigManager& cfg) {
    if (state.cycleState != CycleState::PAUSED &&
        state.cycleState != CycleState::INTERRUPTED) return;

    if (_pausedAtMs > 0) {
        _totalPausedMs += (millis() - _pausedAtMs);
        _pausedAtMs = 0;
    }
    if (state.cycleState == CycleState::INTERRUPTED) {
        // Coming back from power-loss recovery — reset the timing anchor
        _cycleStartMs  = millis() - (state.elapsedSec * 1000UL);
        _totalPausedMs = 0;
    }

    // Reset completion timer — food may have cooled and reabsorbed moisture
    // during the pause. Require a fresh 30-min hold after resuming.
    _dryDoneStartMs = 0;

    state.cycleState  = CycleState::RUNNING;
    state.heatPhase    = HeatPhase::BOOST;   // chamber may have cooled while paused/interrupted — re-ramp
    state.alertFlags &= ~ALERT_RESUMED_AFTER_RESTART;
    cfg.saveCycleCheckpoint(state);
    Serial.println("[Cycle] Resumed at " + String(state.elapsedSec) + " s elapsed.");
}

void CycleManager::stop(DryerState& state, ConfigManager& cfg) {
    if (state.cycleState == CycleState::IDLE) return;

    state.cycleState      = CycleState::STOPPED;
    state.estimatedRemSec = 0;
    state.dryProgressPct  = 0;
    cfg.clearCycleCheckpoint();
    Serial.println("[Cycle] Stopped. Batch: " + state.batchId);
}

void CycleManager::complete(DryerState& state, ConfigManager& cfg) {
    state.cycleState      = CycleState::COMPLETED;
    state.estimatedRemSec = 0;
    state.dryProgressPct  = 100;
    cfg.clearCycleCheckpoint();
    Serial.println("[Cycle] COMPLETED. Batch: " + state.batchId);
}

// ── absoluteHumidity ──────────────────────────────────────────────────
// Converts temperature (°C) + relative humidity (%) to absolute humidity
// in grams of water vapour per cubic metre of air (g/m³).
//
// Derivation:
//   svp = 6.112 × exp(17.67 × T / (T + 243.5))   [hPa, Magnus formula]
//   avp = svp × (RH / 100)                         [actual vapour pressure, hPa]
//   AH  = avp × 216.7 / (T + 273.15)              [g/m³]
//         where 216.7 = Mw_water × 1000 / R
//         = 18.015 g/mol × 100 Pa/hPa / 8.314 J/(mol·K)
//
// Both sensors must be checked for NAN before calling this function.
float CycleManager::absoluteHumidity(float tempC, float rhPct) {
    float svp = 6.112f * expf((17.67f * tempC) / (tempC + 243.5f));  // hPa
    float avp = svp * (rhPct / 100.0f);                               // hPa
    return (avp * 216.7f) / (tempC + 273.15f);                        // g/m³
}

// ── checkDryingComplete ────────────────────────────────────────────────
// Called every sensor tick while the cycle is RUNNING.
// Returns true if the cycle was just completed (caller must return from update()).
bool CycleManager::checkDryingComplete(DryerState& state, ConfigManager& cfg) {
    // Guard: need valid readings from both sensors to compute ΔAH
    if (isnan(state.tempInlet)    || isnan(state.humidityInlet)  ||
        isnan(state.tempChamber)  || isnan(state.humidityChamber)) {
        // Can't measure — leave moistureDeltaGm3 as NAN so the app shows "no data"
        return false;
    }

    float ahInlet   = absoluteHumidity(state.tempInlet,   state.humidityInlet);
    float ahChamber = absoluteHumidity(state.tempChamber, state.humidityChamber);

    // ΔAH: how much extra water vapour the food is contributing
    // Clamp to zero — transient sensor noise can briefly flip it slightly negative
    float delta = ahChamber - ahInlet;
    if (delta < 0.0f) delta = 0.0f;

    state.moistureDeltaGm3 = delta;

    // Track the peak ΔAH seen this batch for progress estimation.
    // Normally peaks in the first hour as food warms up; values below the
    // dry-done threshold never update the peak.
    if (delta > _peakDeltaAH) {
        _peakDeltaAH = delta;
    }

    // ── Progress estimate ─────────────────────────────────────────────
    // Linearly map ΔAH from [peak → threshold] to [0% → 99%].
    // The final 1 % (100 %) is only set when the cycle truly completes.
    if (_peakDeltaAH > _dryDoneThresholdGm3) {
        float range    = _peakDeltaAH - _dryDoneThresholdGm3;
        float dropped  = _peakDeltaAH - delta;
        float progress = (dropped / range) * 100.0f;
        if (progress < 0.0f)  progress = 0.0f;
        if (progress > 99.0f) progress = 99.0f;
        state.dryProgressPct = (uint8_t)progress;
    }

    // ── Sustained-threshold check ─────────────────────────────────────
    if (delta < _dryDoneThresholdGm3) {
        if (_dryDoneStartMs == 0) {
            // First tick below threshold — start the hold timer
            _dryDoneStartMs = millis();
            Serial.printf("[Cycle] ΔAH %.2f g/m³ < threshold %.2f — "
                          "completion hold timer started (need %lu min)\n",
                          delta, _dryDoneThresholdGm3,
                          DRY_COMPLETE_HOLD_MS / 60000UL);
        } else if (millis() - _dryDoneStartMs >= DRY_COMPLETE_HOLD_MS) {
            // Hold time satisfied — batch is done
            Serial.printf("[Cycle] Drying COMPLETE — ΔAH %.2f g/m³ held "
                          "below %.2f g/m³ for %lu min\n",
                          delta, _dryDoneThresholdGm3,
                          DRY_COMPLETE_HOLD_MS / 60000UL);
            state.alertFlags |= ALERT_DRY_COMPLETE;
            complete(state, cfg);
            return true;   // caller must return from update() immediately
        }
    } else {
        // ΔAH back above threshold — food is still releasing moisture,
        // or a transient burst of moisture just arrived (e.g. opening the door).
        // Reset the hold timer so we require a fresh uninterrupted hold.
        if (_dryDoneStartMs != 0) {
            Serial.printf("[Cycle] ΔAH %.2f g/m³ above threshold — "
                          "completion timer reset\n", delta);
            _dryDoneStartMs = 0;
        }
    }

    return false;
}

// ── Private helpers ────────────────────────────────────────────────────
unsigned long CycleManager::computeElapsedSec() const {
    unsigned long runningMs = (millis() - _cycleStartMs) - _totalPausedMs;
    return runningMs / 1000UL;
}

String CycleManager::generateBatchId(const String& profileId) {
    // Simple batch id: profile + last 4 hex digits of millis()
    char suffix[5];
    snprintf(suffix, sizeof(suffix), "%04lX", millis() & 0xFFFFUL);
    return profileId + "_" + String(suffix);
}
