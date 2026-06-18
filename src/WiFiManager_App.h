#pragma once
#include <Arduino.h>

// ── WiFiManager_App ───────────────────────────────────────────────────
// Thin wrapper around the tzapu WiFiManager library.
//
// First boot / factory-reset flow:
//   1. No saved WiFi credentials → starts a captive-portal AP named
//      "Dryer_XXXXXX" (last 6 MAC chars).
//   2. User connects their phone to that AP; browser auto-opens the
//      config page (captive portal).
//   3. User picks their home SSID, enters password → device reboots
//      onto the home network.
//   4. Auth token (from ConfigManager) is shown on the portal page
//      so the user can record it for the app's pairing screen.
//
// Subsequent boots:
//   WiFiManager auto-connects to saved credentials — the portal is
//   NOT re-triggered. Only a factory-reset (hold BOOT button) or
//   credential erase causes the portal to appear again.
//
// Runtime reconnection:
//   update() polls WiFi.status() and re-tries connection with the
//   saved credentials on a backoff timer. It does NOT re-open the
//   portal (that would interrupt an active drying cycle).

class WiFiManager_App {
public:
    // Call in setup() before MqttManager::init().
    // Blocks until connected or portal times out (see PORTAL_TIMEOUT_S).
    // authToken is displayed on the captive portal page.
    void init(const String& deviceName, const String& authToken);

    // Call every loop() — handles reconnect backoff.
    void update();

    bool isConnected() const;
    int8_t rssi() const;

    // Erase saved credentials and reboot into portal mode.
    // Call from the factory-reset handler.
    void eraseAndReboot();

private:
    unsigned long _lastReconnectAttemptMs = 0;
    static constexpr uint8_t PORTAL_TIMEOUT_S = 180;   // 3 min — then reboot into STA retry
};
