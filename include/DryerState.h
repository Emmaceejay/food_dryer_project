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
#define ALERT_FAN_STALL_FAN1         0x08   // Fan1 stalled while commanded on (4-wire only)
#define ALERT_FAN_STALL_FAN2         0x10   // Fan2 stalled while commanded on (4-wire only)
#define ALERT_RESUMED_AFTER_RESTART  0x20   // Informational: power-loss recovery
#define ALERT_THERMAL_FUSE_TRIPPED   0x40   // Physical hardware fuse status (GPIO 34)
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
    int    fan2SpeedPct      = -1;
    bool   setFan1Auto       = false;
    bool   setFan2Auto       = false;
    bool   heaterForceOff    = false;   // true = force_off override
    bool   heaterAuto        = false;   // true = cancel force_off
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

    // Fan state
    uint8_t fan1SpeedPct   = 0;
    uint8_t fan2SpeedPct   = 0;
    int16_t fan1Rpm        = -1;    // -1 = RPM not available (2-wire backend)
    int16_t fan2Rpm        = -1;
    FanMode fan1Mode       = FanMode::AUTO;
    FanMode fan2Mode       = FanMode::AUTO;

    // Heater state
    bool    heaterOn            = false;
    uint8_t heaterDutyPct       = 0;    // rolling avg over INTERVAL_DUTY_WINDOW_MS
    bool    heaterForceOff      = false; // app-commanded force-off override
    bool    heaterControlEnabled = true; // SafetyMonitor permission gate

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

    // Power
    float batteryVoltage   = -1.0f;   // -1 = ADC sense not installed

    // Connectivity
    int8_t  wifiRssi       = 0;
    bool    mqttConnected  = false;

    // Alert bitmask (written by SafetyMonitor)
    uint8_t alertFlags     = ALERT_NONE;

    // Pending command from MQTT callback
    PendingCommand pending;
};
