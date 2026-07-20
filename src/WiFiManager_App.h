#pragma once
#include <Arduino.h>

// ── WiFiManager_App ───────────────────────────────────────────────────
// Minimal WiFi connection manager. Connects to the network defined at
// compile time (WIFI_SSID / WIFI_PASSWORD in Config.h) — no captive
// portal, no runtime reconfiguration. To change networks, edit those
// constants and reflash.

class WiFiManager_App {
public:
    // Blocks until connected.
    void init();

    // Call every loop() — retries the connection on a backoff timer if
    // it drops. Never blocks.
    void update();

    bool isConnected() const;
    int8_t rssi() const;

private:
    unsigned long _lastReconnectAttemptMs = 0;
};
