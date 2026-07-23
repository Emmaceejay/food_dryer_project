#pragma once
#include <Arduino.h>

// ── WiFiManager_App ───────────────────────────────────────────────────
// WiFi connection manager built on tzapu/WiFiManager. Connects using
// previously saved credentials at boot; if none are saved (or the saved
// network can't be reached), opens a setup AP so the network can be
// configured from a phone/laptop instead of hardcoding SSID/password at
// compile time and reflashing.
//
// After boot, holding the BOOT button re-opens the setup portal on demand
// (see openPortal() and main.cpp's checkBootButton()) so the network can
// be changed without a factory reset or reflash. openPortal() blocks
// loop() for up to WIFI_PORTAL_TIMEOUT_S seconds, so main.cpp only calls
// it while the dryer is idle (no cycle running to lose safety coverage on).

class WiFiManager_App {
public:
    // Blocks until connected, or the setup window elapses (restarts and
    // retries in that case — see .cpp for why).
    void init(const String& apName);

    // Re-opens the setup portal on demand. Blocks loop() for up to
    // WIFI_PORTAL_TIMEOUT_S seconds — only call while idle.
    void openPortal();

    // Wipes saved WiFi credentials. Called from main.cpp alongside
    // ConfigManager::factoryReset() so a factory reset also clears WiFi.
    void resetCredentials();

    // Call every loop(). Non-blocking: just retries a dropped connection
    // on a backoff timer.
    void update();

    bool isConnected() const;
    int8_t rssi() const;

private:
    String        _apName;
    unsigned long _lastReconnectAttemptMs = 0;
    bool          _wasConnected = false;   // edge-detects reconnects in update() for logging
};
