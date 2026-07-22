#include "MqttManager.h"
#include "Config.h"
#include <ArduinoJson.h>

MqttManager* MqttManager::s_instance = nullptr;

// ── init ─────────────────────────────────────────────────────────────
void MqttManager::init(ConfigManager& cfg) {
    s_instance = this;
    _cfg       = &cfg;

    // Build device_id from MAC address (no colons)
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    _deviceId   = mac;
    _deviceName = String("Dryer_") + mac.substring(6);   // last 6 hex chars

    // Pre-build topic strings
    String base      = "devices/" + _deviceId;
    _topicStatus    = base + "/status";
    _topicAnnounce  = base + "/announce";
    _topicTelemetry = base + "/telemetry";
    _topicAlerts    = base + "/alerts";
    _topicCommand   = base + "/command";
    _topicConfig    = base + "/config";

    Serial.println("[MQTT] Device id: " + _deviceId);
    Serial.println("[MQTT] Device name: " + _deviceName);
    Serial.println("[MQTT] Broker: " + cfg.getMqttHost() + ":" + cfg.getMqttPort());

    // Without one of these, PubSubClient's internal transport pointer stays
    // NULL (its default constructor sets it so) and the first connect()
    // call dereferences it — a crash, not a graceful failure.
    //
    // setInsecure() skips server certificate validation (encrypts the
    // link but doesn't verify the broker's identity against a trusted CA).
    // Full validation would need the broker's CA cert embedded here AND an
    // NTP-synced clock (TLS cert-date checks fail without real time, and
    // this device has no RTC/NTP sync) — setInsecure() is the standard
    // pragmatic choice for a hobby ESP32 project; still real encryption
    // against passive eavesdropping, just not full server-identity proof.
    if (cfg.getMqttTls()) {
        _wifiClientSecure.setInsecure();
        _client.setClient(_wifiClientSecure);
        Serial.println("[MQTT] TLS enabled (certificate validation skipped — see MqttManager.cpp comment).");
    } else {
        _client.setClient(_wifiClient);
    }
    _client.setCallback(mqttCallback);
    _client.setBufferSize(MQTT_MAX_PACKET_SIZE);
    _client.setKeepAlive(MQTT_KEEPALIVE);
    _mqttHost = cfg.getMqttHost();
    _client.setServer(_mqttHost.c_str(), cfg.getMqttPort());

    _lastTelemetryMs  = 0;
    _lastReconnectMs  = 0;
    _prevAlertFlags   = ALERT_NONE;
}

// ── update ─────────────────────────────────────────────────────────────
void MqttManager::update(DryerState& state, ConfigManager& cfg) {
    if (!_client.connected()) {
        // Falling edge: log once, with how long the session lasted, WiFi's
        // own state at the moment of loss, and current/lowest-ever free
        // heap — distinguishes the broker/network dropping us (WiFi fine,
        // heap fine) from a memory-exhaustion-triggered TLS failure (heap
        // critically low or minFreeHeap shows it dipped hard at some
        // point). rc()=-3 (MQTT_CONNECTION_LOST) means the underlying
        // TLS/TCP socket was already reported closed; rc()=-4
        // (MQTT_CONNECTION_TIMEOUT) means our own keepalive ping went
        // unanswered.
        if (_wasConnected) {
            unsigned long sessionSec = (millis() - _connectedSinceMs) / 1000UL;
            Serial.printf("[MQTT] Connection lost after %lus — rc=%d, WiFi status=%d RSSI=%d dBm, "
                          "freeHeap=%u minFreeHeap=%u\n",
                          sessionSec, _client.state(), (int)WiFi.status(), WiFi.RSSI(),
                          (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap());
            _wasConnected     = false;
            _connectedSinceMs = 0;
        }

        unsigned long now = millis();
        if (now - _lastReconnectMs >= INTERVAL_MQTT_RECONNECT) {
            _lastReconnectMs = now;
            if (reconnect(cfg)) {
                publishAnnounce(state);
                publishTelemetry(state);
            }
        }
        state.mqttConnected = false;
        state.wifiRssi      = WiFi.RSSI();
        return;
    }

    if (!_wasConnected) {
        _wasConnected     = true;
        _connectedSinceMs = millis();
    }

    state.mqttConnected = true;
    state.wifiRssi      = WiFi.RSSI();
    _client.loop();   // process inbound messages (writes into state.pending)

    // ── Periodic telemetry ────────────────────────────────────────────
    // Only while a batch is actually active (running or paused) — saves
    // quota/bandwidth the rest of the time, since nothing worth polling
    // for is changing while idle. The app still sees the correct final
    // state: every state-changing command already forces an immediate
    // publish (see processCommand() in main.cpp), so the last message
    // before this stops is always accurate, just not repeated further.
    // Safety alerts (below) are NOT gated by this — a sensor fault still
    // needs to be reported whether or not a cycle is running.
    unsigned long now = millis();
    bool cycleActive = (state.cycleState == CycleState::RUNNING ||
                        state.cycleState == CycleState::PAUSED);
    if (cycleActive && (now - _lastTelemetryMs >= INTERVAL_TELEMETRY_MS)) {
        publishTelemetry(state);
        _lastTelemetryMs = now;
    }

    // ── On-change telemetry (rate-capped) ────────────────────────────
    bool alertChange = (state.alertFlags != _prevAlertFlags);
    if (alertChange && (now - _lastOnChangeTriggerMs >= INTERVAL_TELEMETRY_CHANGE_MS)) {
        // Publish individual alert events for new flags raised/cleared
        for (uint8_t bit = 1; bit != 0; bit <<= 1) {
            bool wasSet = (_prevAlertFlags & bit) != 0;
            bool isSet  = (state.alertFlags & bit) != 0;
            if (isSet && !wasSet) publishAlert(state, bit, true);
            if (!isSet && wasSet) publishAlert(state, bit, false);
        }
        publishTelemetry(state);
        _lastOnChangeTriggerMs = now;
        _prevAlertFlags = state.alertFlags;
    }
}

// ── publishTelemetry ──────────────────────────────────────────────────
// Retained: a client that connects/subscribes between our ~30s publishes
// (e.g. the app opening the dashboard) gets the last-known state
// immediately instead of a blank screen for up to 30s. The app cross-
// references the retained `status` LWT to tell live data from a stale
// snapshot left behind by a device that's now offline.
void MqttManager::publishTelemetry(const DryerState& state) {
    static char buf[MQTT_MAX_PACKET_SIZE];
    buildTelemetryJson(state, buf, sizeof(buf));
    _client.publish(_topicTelemetry.c_str(), buf, true);
}

// ── publishAlert ──────────────────────────────────────────────────────
void MqttManager::publishAlert(const DryerState& state, uint8_t alertBit, bool raised) {
    const char* alertName = "unknown";
    switch (alertBit) {
        case ALERT_OVERTEMP:              alertName = "overtemp_cutoff";       break;
        case ALERT_SENSOR_FAULT_CHAMBER:  alertName = "sensor_fault_chamber";  break;
        case ALERT_SENSOR_FAULT_INLET:    alertName = "sensor_fault_inlet";    break;
        case ALERT_RESUMED_AFTER_RESTART: alertName = "resumed_after_restart"; break;
        case ALERT_DRY_COMPLETE:          alertName = "dry_complete";           break;
    }

    JsonDocument doc;
    doc["ts"]             = millis() / 1000;
    doc["alert"]          = alertName;
    doc["state"]          = raised ? "raised" : "cleared";
    doc["heater_disabled"]= !state.heaterControlEnabled;

    char buf[256];
    serializeJson(doc, buf, sizeof(buf));
    _client.publish(_topicAlerts.c_str(), buf, false);
    Serial.printf("[MQTT] Alert %s → %s\n", alertName, raised ? "RAISED" : "cleared");
}

// ── Private ───────────────────────────────────────────────────────────

bool MqttManager::reconnect(ConfigManager& cfg) {
    String clientId = _deviceName + "_" + String((uint32_t)millis(), HEX);

    // LWT: "offline" retained — fires if we disconnect uncleanly
    bool ok = _client.connect(
        clientId.c_str(),
        cfg.getMqttUser().isEmpty() ? nullptr : cfg.getMqttUser().c_str(),
        cfg.getMqttPass().isEmpty() ? nullptr : cfg.getMqttPass().c_str(),
        _topicStatus.c_str(),    // willTopic
        1,                        // willQos
        true,                     // willRetain
        "offline"                 // willMessage
    );

    if (!ok) {
        Serial.printf("[MQTT] Connect failed, rc=%d. Retry in %lus\n",
                      _client.state(), INTERVAL_MQTT_RECONNECT / 1000UL);
        return false;
    }

    // Publish "online" status (retained)
    _client.publish(_topicStatus.c_str(), "online", true);

    // Subscribe to inbound topics
    _client.subscribe(_topicCommand.c_str(), 1);
    _client.subscribe(_topicConfig.c_str(),  1);

    Serial.printf("[MQTT] Connected. Subscribed to command + config topics. freeHeap=%u\n",
                  (unsigned)ESP.getFreeHeap());
    return true;
}

void MqttManager::publishAnnounce(const DryerState& state) {
    JsonDocument doc;
    doc["device_id"]   = _deviceId;
    doc["name"]        = _deviceName;
    doc["device_type"] = DEVICE_TYPE;
    doc["firmware"]    = FIRMWARE_VERSION;
    doc["local_ip"]    = WiFi.localIP().toString();
    doc["status"]      = "online";

    doc["fan_wiring"] = "relay";

    JsonArray caps = doc["capabilities"].to<JsonArray>();
    caps.add("dual_temp_humidity_sensor");
    caps.add("exhaust_fan_relay");
    caps.add("dual_heater_channels");
    caps.add("heat_phase_boost_maintain");
    caps.add("battery_voltage_sensor");
    caps.add("drying_profiles");
    caps.add("cycle_management");
    caps.add("drying_complete_detection");   // ΔAH-based sensor completion

    char buf[512];
    serializeJson(doc, buf, sizeof(buf));
    _client.publish(_topicAnnounce.c_str(), buf, true);   // retained
    Serial.println("[MQTT] Announce published (retained).");
}

void MqttManager::buildTelemetryJson(const DryerState& state, char* buf, size_t len) const {
    JsonDocument doc;
    doc["ts"]                    = millis() / 1000;
    // ArduinoJson v7 serialises NaN as null — assign directly; no special case needed
    doc["temp_inlet"]       = state.tempInlet;
    doc["humidity_inlet"]   = state.humidityInlet;
    doc["temp_chamber"]     = state.tempChamber;
    doc["humidity_chamber"] = state.humidityChamber;
    doc["fan1_speed_pct"]        = state.fan1SpeedPct;
    doc["heater1_on"]            = state.heater1On;
    doc["heater1_duty_pct"]      = state.heater1DutyPct;
    doc["heater2_on"]            = state.heater2On;
    doc["heater2_duty_pct"]      = state.heater2DutyPct;
    doc["heat_phase"]            = heatPhaseStr(state.heatPhase);
    doc["heater_mode"]           = heaterModeStr(state.heaterMode);
    doc["target_temp"]           = state.targetTemp;
    doc["active_profile"]        = state.activeProfile;
    doc["cycle_state"]           = cycleStateStr(state.cycleState);
    doc["elapsed_sec"]           = state.elapsedSec;
    doc["estimated_remaining_sec"] = state.estimatedRemSec;
    doc["wifi_rssi"]             = state.wifiRssi;

    if (state.batteryVoltage > 0.0f) {
        doc["battery_voltage"]  = state.batteryVoltage;
        doc["battery_pct"]      = state.batteryPct;
        doc["battery_charging"] = state.batteryCharging;
    }

    // Drying completion fields (NaN serialises as JSON null via ArduinoJson v7)
    doc["moisture_delta_gm3"] = state.moistureDeltaGm3;
    doc["dry_progress_pct"]   = state.dryProgressPct;
    doc["dry_done_threshold_gm3"] = state.dryDoneThresholdGm3;

    // alerts_active: human-readable array for direct app rendering
    JsonArray active = doc["alerts_active"].to<JsonArray>();
    if (state.alertFlags & ALERT_OVERTEMP)              active.add("overtemp_cutoff");
    if (state.alertFlags & ALERT_SENSOR_FAULT_CHAMBER)  active.add("sensor_fault_chamber");
    if (state.alertFlags & ALERT_SENSOR_FAULT_INLET)    active.add("sensor_fault_inlet");
    if (state.alertFlags & ALERT_RESUMED_AFTER_RESTART) active.add("resumed_after_restart");
    if (state.alertFlags & ALERT_DRY_COMPLETE)          active.add("dry_complete");

    serializeJson(doc, buf, len);
}

// ── Static MQTT callback ───────────────────────────────────────────────
void MqttManager::mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (s_instance) s_instance->handleMessage(topic, payload, length);
}

void MqttManager::handleMessage(const char* topic, const byte* payload, unsigned int length) {
    if (String(topic) == _topicCommand) {
        parseCommand(payload, length);
    } else if (String(topic) == _topicConfig) {
        parseConfig(payload, length);
    }
}

void MqttManager::parseCommand(const byte* payload, unsigned int length) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.println("[MQTT] command parse error: " + String(err.c_str()));
        return;
    }

    // We write into the shared pending struct; main loop() reads and clears it
    // This is safe because PubSubClient's callback fires inside client.loop()
    // which is called from the main loop() — no concurrent access.
    // Access via the ConfigManager pointer held in MqttManager:
    // To reach state.pending we need the state ref — we capture it via s_instance,
    // but DryerState is not held here. Instead we write into a local struct
    // and the caller (update()) must pass it in. However our callback is static.
    // Solution: store a pointer to the DryerState in s_instance (see below).

    if (!_pendingState) return;
    PendingCommand& cmd = _pendingState->pending;

    // ArduinoJson v7: use doc["key"].isNull() to test key presence.
    // If a key is absent the JsonVariant is null; .as<T>() returns the zero value.
    if (!doc["set_target_temp"].isNull())
        cmd.setTargetTemp = doc["set_target_temp"].as<float>();

    if (!doc["set_profile"].isNull())
        cmd.setProfile = doc["set_profile"].as<String>();

    if (!doc["fan1_mode"].isNull()) {
        String mode = doc["fan1_mode"].as<String>();
        cmd.setFan1Auto = (mode == "auto");
        if (mode == "manual" && !doc["fan1_speed_pct"].isNull())
            cmd.fan1SpeedPct = doc["fan1_speed_pct"].as<int>();
    }

    if (!doc["heater_override"].isNull()) {
        String ov = doc["heater_override"].as<String>();
        cmd.heaterForceOff = (ov == "force_off");
        cmd.heaterAuto     = (ov == "auto");
    }

    if (!doc["heater_mode"].isNull())
        cmd.newHeaterMode = doc["heater_mode"].as<String>();

    if (!doc["cycle_action"].isNull())
        cmd.cycleAction = doc["cycle_action"].as<String>();

    if (!doc["ack_alerts"].isNull())
        cmd.ackAlerts = doc["ack_alerts"].as<bool>();

    cmd.hasCommand = true;
    Serial.println("[MQTT] Command received and queued.");
}

void MqttManager::parseConfig(const byte* payload, unsigned int length) {
    if (!_cfg || !_pendingState) return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.println("[MQTT] config parse error: " + String(err.c_str()));
        return;
    }

    // Authenticate: config commands require a valid auth token
    const char* token = doc["auth_token"] | "";
    if (_cfg->getAuthToken() != String(token)) {
        Serial.println("[MQTT] config REJECTED — invalid auth token");
        return;
    }

    PendingCommand& cmd = _pendingState->pending;
    if (!doc["mqtt_host"].isNull())     cmd.newMqttHost = doc["mqtt_host"].as<String>();
    if (!doc["mqtt_port"].isNull())     cmd.newMqttPort = doc["mqtt_port"].as<int>();
    if (!doc["mqtt_use_tls"].isNull())  cmd.newMqttTls  = doc["mqtt_use_tls"].as<bool>();
    if (!doc["mqtt_user"].isNull())     cmd.newMqttUser = doc["mqtt_user"].as<String>();
    if (!doc["mqtt_pass"].isNull())     cmd.newMqttPass = doc["mqtt_pass"].as<String>();

    if (!doc["custom_profile"].isNull()) {
        String profileJson;
        serializeJson(doc["custom_profile"], profileJson);
        cmd.customProfileJson = profileJson;
    }

    cmd.hasCommand = true;
    Serial.println("[MQTT] Config command authenticated and queued.");
}

// Called by main.cpp once after init() to give the static MQTT callback
// a route back to the shared DryerState's pending-command slot.
void MqttManager::bindState(DryerState* state) {
    _pendingState = state;
}
