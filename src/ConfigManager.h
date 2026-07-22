#pragma once
#include <Arduino.h>
#include "DryerState.h"

// ── ConfigManager ────────────────────────────────────────────────────
// Single point of access for all Preferences (NVS) reads/writes.
// No other module touches Preferences directly — changes to storage
// keys or namespaces only need to be made here.
//
// Namespaces:
//   "net"    — MQTT broker host, port, TLS, username, password
//   "dryer"  — power_restore_mode, last active profile id
//   "cycle"  — cycle checkpoint for restart recovery
//   "auth"   — 32-hex-char auth token (generated once at first boot)
//
// Note: WiFi credentials are managed by WiFiManager_App (tzapu/WiFiManager),
// not this class — they live in their own NVS storage outside the
// namespaces above. See WiFiManager_App::resetCredentials().

class ConfigManager {
public:
    void init();   // Load defaults if NVS is empty; generate auth token if needed

    // ── MQTT broker ───────────────────────────────────────────────────
    String getMqttHost()  const;
    int    getMqttPort()  const;
    bool   getMqttTls()   const;
    String getMqttUser()  const;
    String getMqttPass()  const;

    void setMqttHost(const String& host);
    void setMqttPort(int port);
    void setMqttTls(bool tls);
    void setMqttUser(const String& user);
    void setMqttPass(const String& pass);

    // ── Device ────────────────────────────────────────────────────────
    PowerRestoreMode getPowerRestoreMode() const;
    void             setPowerRestoreMode(PowerRestoreMode m);

    String getLastProfileId() const;
    void   setLastProfileId(const String& id);

    // ── Auth token ────────────────────────────────────────────────────
    // 32-character hex string generated once at first boot, printed to
    // serial at startup. Used to authenticate config commands.
    String getAuthToken() const;

    // ── Cycle checkpoint ──────────────────────────────────────────────
    struct CycleCheckpoint {
        CycleState    cycleState   = CycleState::IDLE;
        String        profileId    = "fruit";
        float         targetTemp   = 60.0f;
        unsigned long elapsedSec   = 0;
        String        batchId      = "";
        bool          valid        = false;
    };

    CycleCheckpoint loadCycleCheckpoint() const;
    void            saveCycleCheckpoint(const DryerState& state);
    void            clearCycleCheckpoint();

    // ── Factory reset ─────────────────────────────────────────────────
    // Wipes all namespaces managed by this class. Does NOT touch WiFi
    // credentials — call WiFiManager_App::resetCredentials() alongside
    // this for a full wipe (see main.cpp checkBootButton()).
    void factoryReset();

private:
    String _authToken;
    void generateAndSaveAuthToken();
};
