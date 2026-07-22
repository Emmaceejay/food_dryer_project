#pragma once
#include <Arduino.h>

// ╔══════════════════════════════════════════════════════════════════╗
// ║  DryerState.h — Shared state struct, enums, and alert flags     ║
// ║                                                                  ║
// ║  ONE global DryerState instance is owned by main.cpp and        ║
// ║  passed by reference into every module's update() call.         ║
// ║  All modules read/write through it; there is no cross-module    ║
// ║  coupling beyond this shared struct and the module headers.      ║
// ╚══════════════════════════════════════════════════════════════════╝

// ── Alert flag bitmask ───────────────────────────────────────────────
// SafetyMonitor aggregates all conditions into alertFlags.
// Individual bits can be OR'd together when multiple alerts are active.
#define ALERT_NONE                   0x00
#define ALERT_OVERTEMP               0x01   // Chamber ≥ OVERTEMP_CUTOFF_C
#define ALERT_SENSOR_FAULT_CHAMBER   0x02   // Chamber DHT22 failed N reads
#define ALERT_SENSOR_FAULT_INLET     0x04   // Inlet DHT22 failed N reads
                                            // 0x08 — reserved, was ALERT_FAN_STALL_FAN1 (requires
                                            // RPM/tach sensing, which requires PWM fan wiring —
                                            // this build has neither, relay-only fan control)
                                            // 0x10 — reserved, was ALERT_FAN_STALL_FAN2 (fan2
                                            // hardware removed; heater+fan combo units no longer
                                            // have an independently monitorable fan channel)
#define ALERT_RESUMED_AFTER_RESTART  0x20   // Informational: power-loss recovery
                                            // 0x40 — reserved, was ALERT_THERMAL_FUSE_TRIPPED
                                            // (no physical thermal fuse in this build)
#define ALERT_DRY_COMPLETE           0x80   // Informational: ΔAH held below profile threshold —
                                            // batch is done. Does NOT cut the heater; cycle
                                            // transitions to COMPLETED which stops heating.

// ── Cycle state machine ──────────────────────────────────────────────
enum class CycleState : uint8_t {
    IDLE        = 0,
    RUNNING     = 1,
    PAUSED      = 2,
    COMPLETED   = 3,
    STOPPED     = 4,
    INTERRUPTED = 5    // Set on restart if was RUNNING; requires manual resume
};

inline const char* cycleStateStr(CycleState s) {
    switch (s) {
        case CycleState::IDLE:        return "idle";
        case CycleState::RUNNING:     return "running";
        case CycleState::PAUSED:      return "paused";
        case CycleState::COMPLETED:   return "completed";
        case CycleState::STOPPED:     return "stopped";
        case CycleState::INTERRUPTED: return "interrupted";
        default:                      return "unknown";
    }
}

// ── Fan mode ──────────────────────────────────────────────────────────
enum class FanMode : uint8_t {
    AUTO   = 0,   // Firmware drives speed from active profile defaults
    MANUAL = 1    // App-commanded speed; stays until profile change or reboot
};

// ── Heat phase (dual heater+fan combo unit state machine) ────────────
// See main.cpp evaluateHeatPhase(). BOOST = both units on (fast ramp, or
// recovering because the power-saver unit alone couldn't hold the band).
// MAINTAIN = only the power-saver unit runs, cycling within the hysteresis
// band, once the chamber has reached target temperature.
enum class HeatPhase : uint8_t {
    BOOST    = 0,
    MAINTAIN = 1
};

inline const char* heatPhaseStr(HeatPhase p) {
    return p == HeatPhase::BOOST ? "boost" : "maintain";
}

// ── Heater mode (user-selectable phase lock) ─────────────────────────
// AUTO: existing hysteresis state machine picks BOOST/MAINTAIN by temp
//       (see main.cpp evaluateHeatPhase()) — the default.
// BOOST: phase pinned to BOOST — both heater+fan units always run
//        together whenever heat is called for ("fast heating and drying").
//        Still cycles on/off within the target+hysteresis band and is
//        still fully subject to the SafetyMonitor gate — this locks
//        which channels heat uses, it cannot bypass any safety check.
// POWER_SAVER: phase pinned to MAINTAIN — only the power-saver unit ever
//              runs, boost never engages, even during initial ramp
//              ("slow and power conservative", useful on battery/solar).
enum class HeaterMode : uint8_t {
    AUTO        = 0,
    BOOST       = 1,
    POWER_SAVER = 2
};

inline const char* heaterModeStr(HeaterMode m) {
    switch (m) {
        case HeaterMode::BOOST:       return "boost";
        case HeaterMode::POWER_SAVER: return "power_saver";
        default:                      return "auto";
    }
}

// ── Power-restore behaviour on restart mid-cycle ─────────────────────
enum class PowerRestoreMode : uint8_t {
    REQUIRE_RESUME = 0,   // Default: heater needs explicit "resume" command
    AUTO_RESUME    = 1    // User opt-in: heater resumes automatically
};

// ── Pending command ───────────────────────────────────────────────────
// Written by MqttManager's MQTT callback; consumed and cleared in loop().
// Keeping command parsing outside loop() ensures the main control path
// is never blocked by JSON parsing.
struct PendingCommand {
    bool hasCommand      = false;

    // command topic fields
    float  setTargetTemp     = -1.0f;   // <0 = not set
    String setProfile        = "";
    int    fan1SpeedPct      = -1;      // <0 = not set
    bool   setFan1Auto       = false;
    bool   heaterForceOff    = false;   // true = force_off override
    bool   heaterAuto        = false;   // true = cancel force_off
    String newHeaterMode     = "";      // "auto"|"boost"|"power_saver"
    String cycleAction       = "";      // "start"|"pause"|"resume"|"stop"
    bool   ackAlerts         = false;

    // config topic fields (auth-token validated by MqttManager before setting)
    String newMqttHost       = "";
    int    newMqttPort       = -1;
    bool   newMqttTls        = false;
    String newMqttUser       = "";
    String newMqttPass       = "";
    String customProfileJson = "";   // raw JSON for DryingProfileManager to parse

    void clear() { *this = PendingCommand{}; }
};

// ── Main shared state ────────────────────────────────────────────────
struct DryerState {
    // Sensor readings (NAN = no valid reading yet)
    float tempInlet        = NAN;
    float humidityInlet    = NAN;
    float tempChamber      = NAN;
    float humidityChamber  = NAN;

    // Fan state (single exhaust fan — heater+fan combo units' integrated
    // fans are not independently controlled, see HeaterController)
    uint8_t fan1SpeedPct   = 0;
    FanMode fan1Mode       = FanMode::AUTO;

    // Heater state — two independent channels, see HeaterController
    bool    heater1On           = false; // power-saver unit (GPIO27)
    bool    heater2On           = false; // boost unit (GPIO25)
    uint8_t heater1DutyPct      = 0;     // rolling avg over INTERVAL_DUTY_WINDOW_MS
    uint8_t heater2DutyPct      = 0;
    HeatPhase heatPhase         = HeatPhase::BOOST;
    HeaterMode heaterMode       = HeaterMode::AUTO;  // user-selected phase lock, see evaluateHeatPhase()
    bool    heaterForceOff      = false; // app-commanded force-off override, both channels
    bool    heaterControlEnabled = true; // SafetyMonitor permission gate, both channels

    // Control targets (written by DryingProfileManager or command handler)
    float   targetTemp     = 60.0f;
    String  activeProfile  = "fruit";

    // Cycle
    CycleState    cycleState          = CycleState::IDLE;
    unsigned long elapsedSec          = 0;
    unsigned long estimatedRemSec     = 0;
    String        batchId             = "";

    // Drying completion detection (written by CycleManager)
    float   moistureDeltaGm3    = NAN;    // AH_chamber − AH_inlet (g/m³); NAN until both sensors valid
    uint8_t dryProgressPct      = 0;      // 0 = high moisture / just started, 100 = batch done
    float   dryDoneThresholdGm3 = 1.5f;  // ΔAH threshold; written by DryingProfileManager on profile select

    // Power (see main.cpp updateBatteryVoltage() for the SoC curve lookup
    // and the charging heuristic)
    float   batteryVoltage  = -1.0f;   // -1 = ADC sense not installed
    uint8_t batteryPct      = 0;       // 0-100, voltage-derived SoC estimate; meaningful only once batteryVoltage > 0
    bool    batteryCharging = false;   // heuristic: sustained voltage well above resting-full — see Config.h

    // Connectivity
    int8_t  wifiRssi       = 0;
    bool    mqttConnected  = false;

    // Alert bitmask (written by SafetyMonitor)
    uint8_t alertFlags     = ALERT_NONE;

    // Pending command from MQTT callback
    PendingCommand pending;
};
