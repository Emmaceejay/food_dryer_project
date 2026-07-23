#include "ConfigManager.h"
#include "Config.h"
#include <Preferences.h>

// ── Namespace keys ────────────────────────────────────────────────────
static constexpr char NS_NET[]   = "net";
static constexpr char NS_DRYER[] = "dryer";
static constexpr char NS_CYCLE[] = "cycle";

// ── init ──────────────────────────────────────────────────────────────
void ConfigManager::init() {
    Serial.println("[Config] Auth token: " + getAuthToken());
    Serial.println("[Config] MQTT broker: " + getMqttHost() + ":" + getMqttPort());
}

// ── MQTT broker ───────────────────────────────────────────────────────
String ConfigManager::getMqttHost() const {
    Preferences p; p.begin(NS_NET, true);
    String v = p.getString("host", MQTT_DEFAULT_HOST);
    p.end(); return v;
}
int ConfigManager::getMqttPort() const {
    Preferences p; p.begin(NS_NET, true);
    int v = p.getInt("port", MQTT_DEFAULT_PORT);
    p.end(); return v;
}
bool ConfigManager::getMqttTls() const {
    Preferences p; p.begin(NS_NET, true);
    bool v = p.getBool("tls", MQTT_DEFAULT_TLS);
    p.end(); return v;
}
String ConfigManager::getMqttUser() const {
    Preferences p; p.begin(NS_NET, true);
    String v = p.getString("user", MQTT_DEFAULT_USER);
    p.end(); return v;
}
String ConfigManager::getMqttPass() const {
    Preferences p; p.begin(NS_NET, true);
    String v = p.getString("pass", MQTT_DEFAULT_PASS);
    p.end(); return v;
}
void ConfigManager::setMqttHost(const String& host) {
    Preferences p; p.begin(NS_NET, false); p.putString("host", host); p.end();
}
void ConfigManager::setMqttPort(int port) {
    Preferences p; p.begin(NS_NET, false); p.putInt("port", port); p.end();
}
void ConfigManager::setMqttTls(bool tls) {
    Preferences p; p.begin(NS_NET, false); p.putBool("tls", tls); p.end();
}
void ConfigManager::setMqttUser(const String& user) {
    Preferences p; p.begin(NS_NET, false); p.putString("user", user); p.end();
}
void ConfigManager::setMqttPass(const String& pass) {
    Preferences p; p.begin(NS_NET, false); p.putString("pass", pass); p.end();
}

// ── Device config ─────────────────────────────────────────────────────
PowerRestoreMode ConfigManager::getPowerRestoreMode() const {
    Preferences p; p.begin(NS_DRYER, true);
    uint8_t v = p.getUChar("restore_mode", (uint8_t)PowerRestoreMode::REQUIRE_RESUME);
    p.end();
    return (PowerRestoreMode)v;
}
void ConfigManager::setPowerRestoreMode(PowerRestoreMode m) {
    Preferences p; p.begin(NS_DRYER, false);
    p.putUChar("restore_mode", (uint8_t)m);
    p.end();
}
String ConfigManager::getLastProfileId() const {
    Preferences p; p.begin(NS_DRYER, true);
    String v = p.getString("last_profile", "fruit");
    p.end(); return v;
}
void ConfigManager::setLastProfileId(const String& id) {
    Preferences p; p.begin(NS_DRYER, false);
    p.putString("last_profile", id);
    p.end();
}

// ── Auth token ────────────────────────────────────────────────────────
String ConfigManager::getAuthToken() const {
    return String(AUTH_TOKEN);
}

// ── Cycle checkpoint ──────────────────────────────────────────────────
ConfigManager::CycleCheckpoint ConfigManager::loadCycleCheckpoint() const {
    CycleCheckpoint cp;
    Preferences p;
    if (!p.begin(NS_CYCLE, true)) return cp;

    if (!p.isKey("state")) { p.end(); return cp; }

    cp.cycleState  = (CycleState)p.getUChar("state", (uint8_t)CycleState::IDLE);
    cp.profileId   = p.getString("profile", "fruit");
    cp.targetTemp  = p.getFloat("target_temp", 60.0f);
    cp.elapsedSec  = (unsigned long)p.getULong("elapsed_s", 0);
    cp.batchId     = p.getString("batch_id", "");
    cp.valid       = true;
    p.end();
    return cp;
}

void ConfigManager::saveCycleCheckpoint(const DryerState& state) {
    Preferences p;
    if (!p.begin(NS_CYCLE, false)) return;
    p.putUChar("state",      (uint8_t)state.cycleState);
    p.putString("profile",   state.activeProfile);
    p.putFloat("target_temp", state.targetTemp);
    p.putULong("elapsed_s",  state.elapsedSec);
    p.putString("batch_id",  state.batchId);
    p.end();
}

void ConfigManager::clearCycleCheckpoint() {
    Preferences p;
    if (!p.begin(NS_CYCLE, false)) return;
    p.clear();
    p.end();
}

// ── Factory reset ─────────────────────────────────────────────────────
void ConfigManager::factoryReset() {
    auto wipe = [](const char* ns) {
        Preferences p; p.begin(ns, false); p.clear(); p.end();
    };
    wipe(NS_NET);
    wipe(NS_DRYER);
    wipe(NS_CYCLE);
    // No NS_AUTH to wipe — the auth token is a compile-time constant now
    // (Secrets.h), not stored in NVS at all.
    Serial.println("[Config] NVS namespaces wiped.");
}
