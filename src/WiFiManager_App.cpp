#include "WiFiManager_App.h"
#include "Config.h"
#include <WiFiManager.h>   // tzapu/WiFiManager

static WiFiManager wm;

void WiFiManager_App::init(const String& apName) {
    _apName = apName;

    wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
    wm.setConnectTimeout(20);          // STA connect attempt timeout (s)
    wm.setDebugOutput(false);          // silence WiFiManager's own serial noise

    Serial.printf("[WiFi] Connecting... AP fallback: '%s' (setup window: %us)\n",
                  _apName.c_str(), (unsigned)WIFI_PORTAL_TIMEOUT_S);

    // autoConnect() tries the saved network first, and only falls back to
    // the setup AP if that fails. If the setup window itself times out
    // with no credentials submitted, restart and try the whole thing
    // again rather than looping the portal indefinitely in place.
    if (!wm.autoConnect(_apName.c_str())) {
        Serial.println("[WiFi] Setup window elapsed without a connection — restarting.");
        delay(1000);
        ESP.restart();
    }

    _wasConnected = true;
    Serial.println("[WiFi] Connected to '" + WiFi.SSID() + "'. IP: " + WiFi.localIP().toString()
                   + "  RSSI: " + WiFi.RSSI() + " dBm");
}

void WiFiManager_App::openPortal() {
    Serial.printf("[WiFi] Setup portal requested — opening '%s' for %us\n",
                  _apName.c_str(), (unsigned)WIFI_PORTAL_TIMEOUT_S);

    wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
    if (wm.startConfigPortal(_apName.c_str())) {
        _wasConnected = true;
        Serial.println("[WiFi] Connected via setup portal to '" + WiFi.SSID() + "'. IP: "
                       + WiFi.localIP().toString() + "  RSSI: " + WiFi.RSSI() + " dBm");
    } else {
        Serial.println("[WiFi] Setup portal closed without a new connection.");
    }
}

void WiFiManager_App::resetCredentials() {
    wm.resetSettings();
    _wasConnected = false;
}

void WiFiManager_App::update() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!_wasConnected) {
            _wasConnected = true;
            Serial.println("[WiFi] Reconnected to '" + WiFi.SSID() + "'. IP: "
                           + WiFi.localIP().toString() + "  RSSI: " + WiFi.RSSI() + " dBm");
        }
        return;
    }
    _wasConnected = false;

    unsigned long now = millis();
    if (_lastReconnectAttemptMs == 0 ||
        now - _lastReconnectAttemptMs >= INTERVAL_MQTT_RECONNECT) {
        _lastReconnectAttemptMs = now;
        Serial.println("[WiFi] Disconnected — attempting reconnect...");
        WiFi.reconnect();
    }
}

bool WiFiManager_App::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

int8_t WiFiManager_App::rssi() const {
    return (int8_t)WiFi.RSSI();
}
