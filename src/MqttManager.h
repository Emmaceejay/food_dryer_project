#pragma once
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include "DryerState.h"
#include "ConfigManager.h"

// ── MqttManager ──────────────────────────────────────────────────────
// Wraps PubSubClient to implement the full topic schema from the plan.
//
// Topics (device_id = MAC address, e.g. "A1B2C3D4E5F6"):
//   devices/{id}/status    — "online" on connect; LWT "offline" (retained)
//   devices/{id}/announce  — capability JSON on connect (retained)
//   devices/{id}/telemetry — 30s + on-change state snapshot
//   devices/{id}/alerts    — raised/cleared alert events
//   devices/{id}/command   — inbound control commands (subscribed)
//   devices/{id}/config    — inbound broker reconfig / custom profiles (subscribed)
//
// Auth-token validation:
//   config topic payloads must include "auth_token" matching the stored
//   token (ConfigManager::getAuthToken) before any changes are applied.
//
// Command parsing writes into state.pending; the main loop() consumes
// and clears it. This keeps JSON parsing out of the hot control path.
//
// QoS note: PubSubClient publishes at QoS 0 on the wire despite the
// API accepting a QoS argument. Telemetry is naturally repeated every
// 30 s, which tolerates occasional drops. If QoS-1 command delivery
// proves necessary in practice, switch to arduino-mqtt or espMqttClient.

class MqttManager {
public:
    void init(ConfigManager& cfg);
    void update(DryerState& state, ConfigManager& cfg);

    // Publish a telemetry snapshot immediately (on-change path)
    void publishTelemetry(const DryerState& state);

    // Publish an alert event (raised or cleared)
    void publishAlert(const DryerState& state, uint8_t alertBit, bool raised);

    bool isConnected() { return _client.connected(); }   // PubSubClient::connected() is non-const

    // Human-readable device name, built from MAC at init()
    const String& deviceName() const { return _deviceName; }

    // Give MqttManager access to the global DryerState so the static MQTT
    // callback can write pending commands into it.
    // Call once in setup() after init(), passing &state.
    void bindState(DryerState* state);

private:
    WiFiClient    _wifiClient;
    PubSubClient  _client;
    ConfigManager* _cfg = nullptr;

    String _deviceId;      // raw MAC: "A1B2C3D4E5F6"
    String _deviceName;    // "Dryer_D4E5F6"

    // Pre-built topic strings (avoids repeated String concatenation)
    String _topicStatus;
    String _topicAnnounce;
    String _topicTelemetry;
    String _topicAlerts;
    String _topicCommand;
    String _topicConfig;

    unsigned long _lastTelemetryMs      = 0;
    unsigned long _lastReconnectMs      = 0;
    unsigned long _lastOnChangeTriggerMs = 0;
    uint8_t       _prevAlertFlags        = ALERT_NONE;
    DryerState*   _pendingState          = nullptr;   // set by bindState()

    bool reconnect(ConfigManager& cfg);
    void publishAnnounce(const DryerState& state);
    void buildTelemetryJson(const DryerState& state, char* buf, size_t len) const;

    // PubSubClient requires a static callback
    static void mqttCallback(char* topic, byte* payload, unsigned int length);
    static MqttManager* s_instance;

    void handleMessage(const char* topic, const byte* payload, unsigned int length);
    void parseCommand(const byte* payload, unsigned int length);
    void parseConfig(const byte* payload, unsigned int length);
};
