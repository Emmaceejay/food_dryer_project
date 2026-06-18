#include "WiFiManager_App.h"
#include "Config.h"
#include <WiFiManager.h>   // tzapu/WiFiManager

static WiFiManager wm;

void WiFiManager_App::init(const String& deviceName, const String& authToken) {
    // Build the AP name: e.g. "Dryer_A1B2C3"
    String apName = String(AP_NAME_PREFIX) + deviceName;

    // Display the auth token on the captive portal page as a read-only param
    // so the user can see it without a serial terminal.
    WiFiManagerParameter tokenParam(
        "auth_token",
        "Device Auth Token (for the app pairing screen — read-only):",
        authToken.c_str(),
        40
    );
    wm.addParameter(&tokenParam);

    wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
    wm.setConnectTimeout(20);          // STA connect attempt timeout (s)
    wm.setSaveConnectTimeout(30);
    wm.setDebugOutput(false);          // silence WiFiManager's own serial noise

    Serial.printf("[WiFi] Connecting... AP fallback: '%s'\n", apName.c_str());

    bool connected = wm.autoConnect(apName.c_str());

    if (connected) {
        Serial.println("[WiFi] Connected. IP: " + WiFi.localIP().toString()
                       + "  RSSI: " + WiFi.RSSI() + " dBm");
    } else {
        // Portal timed out without a connection — reboot and try again
        Serial.println("[WiFi] Portal timeout or connect failed — rebooting.");
        delay(500);
        ESP.restart();
    }
}

void WiFiManager_App::update() {
    if (WiFi.status() == WL_CONNECTED) {
        _lastReconnectAttemptMs = 0;
        return;
    }

    // Back-off reconnect: try every INTERVAL_MQTT_RECONNECT ms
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

void WiFiManager_App::eraseAndReboot() {
    Serial.println("[WiFi] Erasing credentials and rebooting to portal mode...");
    wm.resetSettings();
    delay(300);
    ESP.restart();
}
