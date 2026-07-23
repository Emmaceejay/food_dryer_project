#pragma once
#include <WebServer.h>
#include "DryerState.h"
#include "ConfigManager.h"

// ── HttpApiManager ───────────────────────────────────────────────────
// Local-network control endpoint — a low-latency alternative to MQTT for
// the app when it's on the same WiFi network as the device. NOT a
// replacement for MQTT: there is no local telemetry endpoint, and MQTT
// remains the only channel for remote (off-network) control. See
// CommandParser — both this and MqttManager funnel into the exact same
// PendingCommand, so behavior is identical regardless of transport.
//
// POST /api/command
//   Header:  X-Auth-Token: <ConfigManager::getAuthToken()>
//   Body:    same JSON schema as the MQTT `command` topic
//   Unauthenticated on purpose is NOT an option here — unlike MQTT (which
//   requires broker credentials just to reach the topic at all), this
//   listens on the open local network, so the auth token is mandatory.
class HttpApiManager {
public:
    void init(ConfigManager& cfg, DryerState* state);

    // Call every loop() — WebServer::handleClient() is non-blocking, it
    // returns immediately if there's no pending request.
    void update();

private:
    WebServer      _server{80};
    ConfigManager* _cfg   = nullptr;
    DryerState*    _state = nullptr;

    void handleCommand();
    void handleOptions();
    void sendCorsHeaders();
};
