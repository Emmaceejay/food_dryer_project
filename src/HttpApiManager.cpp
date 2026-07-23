#include "HttpApiManager.h"
#include "CommandParser.h"
#include <ArduinoJson.h>

void HttpApiManager::init(ConfigManager& cfg, DryerState* state) {
    _cfg   = &cfg;
    _state = state;

    static const char* kHeaders[] = { "X-Auth-Token" };
    _server.collectHeaders(kHeaders, 1);

    _server.on("/api/command", HTTP_POST, [this]() { handleCommand(); });
    _server.on("/api/command", HTTP_OPTIONS, [this]() { handleOptions(); });
    _server.begin();

    Serial.println("[HTTP] Local control API listening on port 80 (POST /api/command)");
}

void HttpApiManager::update() {
    _server.handleClient();
}

void HttpApiManager::sendCorsHeaders() {
    // Wide open on purpose: this only ever runs on the local network, and
    // the auth token (not origin) is what actually gates control — see
    // handleCommand(). Restricting Access-Control-Allow-Origin wouldn't
    // add real security here, only friction if the app's origin changes.
    _server.sendHeader("Access-Control-Allow-Origin", "*");
    _server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    _server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Auth-Token");
}

void HttpApiManager::handleOptions() {
    // CORS preflight — browsers send this automatically before the real
    // POST because the request carries a custom header (X-Auth-Token).
    // No auth check here: this leg carries no body/credentials, only the
    // browser asking permission to send the follow-up request.
    sendCorsHeaders();
    _server.send(204);
}

void HttpApiManager::handleCommand() {
    sendCorsHeaders();

    if (!_cfg || !_state) {
        _server.send(503, "application/json", "{\"error\":\"not_ready\"}");
        return;
    }

    String token = _server.header("X-Auth-Token");
    if (token.isEmpty() || token != _cfg->getAuthToken()) {
        Serial.println("[HTTP] /api/command REJECTED — invalid or missing auth token");
        _server.send(401, "application/json", "{\"error\":\"unauthorized\"}");
        return;
    }

    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing_body\"}");
        return;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, _server.arg("plain"));
    if (err) {
        _server.send(400, "application/json", "{\"error\":\"bad_json\"}");
        return;
    }

    // Same shared pipeline MQTT commands go through — main loop() consumes
    // and clears state.pending exactly the same way regardless of source.
    CommandParser::applyCommand(doc, _state->pending);
    Serial.println("[HTTP] Command received and queued (local API).");
    _server.send(200, "application/json", "{\"ok\":true}");
}
