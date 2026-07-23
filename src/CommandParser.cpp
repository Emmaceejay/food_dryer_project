#include "CommandParser.h"

void CommandParser::applyCommand(const JsonDocument& doc, PendingCommand& cmd) {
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
}
