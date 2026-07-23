#pragma once
#include <ArduinoJson.h>
#include "DryerState.h"

// ── CommandParser ────────────────────────────────────────────────────
// Single shared implementation of "JSON command fields -> PendingCommand"
// used by both MqttManager (MQTT `command` topic) and HttpApiManager
// (local HTTP `/api/command`) — one command pipeline regardless of which
// transport it arrived over, so behavior can never drift between them.
namespace CommandParser {
    // Does NOT set cmd.hasCommand or clear/reset cmd first — callers own
    // that (MqttManager and HttpApiManager both write into the same
    // shared state.pending, so only the caller knows the right lifecycle).
    void applyCommand(const JsonDocument& doc, PendingCommand& cmd);
}
