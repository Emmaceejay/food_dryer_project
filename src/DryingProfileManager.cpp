#include "DryingProfileManager.h"
#include "Config.h"
#include <Preferences.h>
#include <ArduinoJson.h>

// Preferences namespace for custom profiles
static constexpr char PREFS_NS[] = "profiles";

// Per-slot keys: "p0_json", "p1_json", … , "p4_json"
static String slotKey(uint8_t slot) {
    return String("p") + slot + "_json";
}

// ── init ─────────────────────────────────────────────────────────────
void DryingProfileManager::init() {
    // Default active profile: first built-in (fruit)
    _active = BUILTIN_PROFILES[0];
    loadCustomFromPrefs();
    Serial.printf("[Profile] Initialised. %u built-in, %u custom profiles.\n",
                  BUILTIN_PROFILE_COUNT, _customCount);
}

// ── selectProfile ─────────────────────────────────────────────────────
bool DryingProfileManager::selectProfile(const String& id, DryerState& state, FanController& fans) {
    DryingProfile found;
    bool ok = findBuiltIn(id, found) || findCustom(id, found);
    if (!ok) {
        Serial.println("[Profile] Unknown profile id: " + id);
        return false;
    }
    _active = found;
    state.targetTemp              = found.targetTemp;
    state.activeProfile           = String(found.id);
    state.dryDoneThresholdGm3     = found.dryDoneThresholdGm3;

    // Apply default fan speeds for auto mode
    if (state.fan1Mode == FanMode::AUTO) fans.setFan1Speed(found.fan1DefaultPct);
    if (state.fan2Mode == FanMode::AUTO) fans.setFan2Speed(found.fan2DefaultPct);

    Serial.printf("[Profile] Active: %s (%.1f°C, fan1=%u%%, fan2=%u%%, dryThreshold=%.2f g/m³)\n",
                  found.label, found.targetTemp,
                  found.fan1DefaultPct, found.fan2DefaultPct,
                  found.dryDoneThresholdGm3);
    return true;
}

// ── pushCustomProfile ────────────────────────────────────────────────
bool DryingProfileManager::pushCustomProfile(const String& jsonStr, String& errorOut) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        errorOut = String("JSON parse error: ") + err.c_str();
        return false;
    }

    const char* id    = doc["id"]    | "";
    const char* label = doc["label"] | "";
    float targetTemp  = doc["target_temp"] | -999.0f;

    if (strlen(id) == 0 || strlen(label) == 0 || targetTemp < -100.0f) {
        errorOut = "Missing required fields: id, label, target_temp";
        return false;
    }

    // Slot validation: only "custom_0" … "custom_4" are accepted
    int slot = -1;
    for (int i = 0; i < MAX_CUSTOM_PROFILES; i++) {
        if (String("custom_") + i == String(id)) { slot = i; break; }
    }
    if (slot < 0) {
        errorOut = "id must be 'custom_0' to 'custom_" + String(MAX_CUSTOM_PROFILES - 1) + "'";
        return false;
    }

    // Temperature ceiling (global sanity cap)
    if (targetTemp > PROFILE_MAX_TEMP) {
        errorOut = String("target_temp ") + targetTemp +
                   "°C exceeds maximum " + PROFILE_MAX_TEMP + "°C";
        return false;
    }

    // Determine effective minimum temperature.
    // If the app supplies a food_category, use its floor; otherwise use 35°C.
    float minTemp = 35.0f;
    const char* category = doc["food_category"] | "";
    if (strcmp(category, "meat") == 0 || strcmp(category, "fish") == 0) {
        minTemp = 60.0f;   // FOOD SAFETY hard floor for meat/fish
    }
    if (targetTemp < minTemp) {
        errorOut = String("target_temp ") + targetTemp +
                   "°C is below the minimum " + minTemp +
                   "°C for category '" + category + "'";
        return false;
    }

    uint8_t fan1Pct = (uint8_t)constrain((int)doc["fan1_speed_pct"] | 70, 0, 100);
    uint8_t fan2Pct = (uint8_t)constrain((int)doc["fan2_speed_pct"] | 60, 0, 100);
    uint16_t durMin = (uint16_t)(doc["duration_hours_min"] | 4);
    uint16_t durMax = (uint16_t)(doc["duration_hours_max"] | 12);

    // Build a heap-allocated DryingProfile.
    // We need to persist the id/label strings — copy them into static storage.
    static char customIds[MAX_CUSTOM_PROFILES][16];
    static char customLabels[MAX_CUSTOM_PROFILES][48];
    strlcpy(customIds[slot],    id,    sizeof(customIds[slot]));
    strlcpy(customLabels[slot], label, sizeof(customLabels[slot]));

    // Optional: app may supply a dry_done_threshold_gm3 field; fall back to 1.5 g/m³
    float dryThresh = doc["dry_done_threshold_gm3"] | 1.5f;
    dryThresh = constrain(dryThresh, 0.3f, 5.0f);   // sanity clamp

    _custom[slot] = {
        customIds[slot],
        customLabels[slot],
        targetTemp,
        "decreasing",   // humidity behaviour is always decreasing for a dryer
        durMin,
        durMax,
        fan1Pct,
        fan2Pct,
        false,          // isBuiltIn
        minTemp,
        dryThresh
    };

    // Track how many custom slots are used
    if ((uint8_t)slot >= _customCount) _customCount = (uint8_t)slot + 1;

    saveCustomToPrefs();
    Serial.printf("[Profile] Custom profile saved: slot=%d id=%s temp=%.1f°C\n",
                  slot, id, targetTemp);
    return true;
}

// ── listProfiles ──────────────────────────────────────────────────────
void DryingProfileManager::listProfiles(char* buf, size_t bufLen) const {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    for (uint8_t i = 0; i < BUILTIN_PROFILE_COUNT; i++) {
        JsonObject o = arr.add<JsonObject>();
        o["id"]    = BUILTIN_PROFILES[i].id;
        o["label"] = BUILTIN_PROFILES[i].label;
        o["built_in"] = true;
    }
    for (uint8_t i = 0; i < _customCount; i++) {
        JsonObject o = arr.add<JsonObject>();
        o["id"]    = _custom[i].id;
        o["label"] = _custom[i].label;
        o["built_in"] = false;
    }
    serializeJson(doc, buf, bufLen);
}

// ── Private helpers ───────────────────────────────────────────────────
bool DryingProfileManager::findBuiltIn(const String& id, DryingProfile& out) const {
    for (uint8_t i = 0; i < BUILTIN_PROFILE_COUNT; i++) {
        if (id == BUILTIN_PROFILES[i].id) {
            out = BUILTIN_PROFILES[i];
            return true;
        }
    }
    return false;
}

bool DryingProfileManager::findCustom(const String& id, DryingProfile& out) const {
    for (uint8_t i = 0; i < _customCount; i++) {
        if (id == String(_custom[i].id)) {
            out = _custom[i];
            return true;
        }
    }
    return false;
}

void DryingProfileManager::loadCustomFromPrefs() {
    Preferences prefs;
    if (!prefs.begin(PREFS_NS, true)) return;   // read-only

    _customCount = 0;
    for (uint8_t slot = 0; slot < MAX_CUSTOM_PROFILES; slot++) {
        String key = slotKey(slot);
        if (!prefs.isKey(key.c_str())) continue;

        String json = prefs.getString(key.c_str(), "");
        if (json.isEmpty()) continue;

        String err;
        // Re-use pushCustomProfile validation/parsing logic
        // (safe to call before _customCount is fully set up)
        if (!pushCustomProfile(json, err)) {
            Serial.println("[Profile] Failed to reload slot " + String(slot) + ": " + err);
        }
    }
    prefs.end();
    Serial.printf("[Profile] Loaded %u custom profile(s) from NVS.\n", _customCount);
}

void DryingProfileManager::saveCustomToPrefs() const {
    Preferences prefs;
    if (!prefs.begin(PREFS_NS, false)) return;   // read-write

    for (uint8_t slot = 0; slot < _customCount; slot++) {
        const DryingProfile& p = _custom[slot];

        JsonDocument doc;
        doc["id"]               = p.id;
        doc["label"]            = p.label;
        doc["target_temp"]      = p.targetTemp;
        doc["fan1_speed_pct"]   = p.fan1DefaultPct;
        doc["fan2_speed_pct"]   = p.fan2DefaultPct;
        doc["duration_hours_min"] = p.durationMinHours;
        doc["duration_hours_max"] = p.durationMaxHours;

        String json;
        serializeJson(doc, json);
        prefs.putString(slotKey(slot).c_str(), json);
    }
    prefs.end();
}
