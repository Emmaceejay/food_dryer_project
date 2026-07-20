#include "WiFiManager_App.h"
#include "Config.h"
#include <WiFi.h>

static const char* wifiStatusStr(wl_status_t s) {
    switch (s) {
        case WL_IDLE_STATUS:     return "IDLE";
        case WL_NO_SSID_AVAIL:   return "NO_SSID_AVAIL — SSID not seen in scan (typo? 5GHz-only network? out of range?)";
        case WL_SCAN_COMPLETED:  return "SCAN_COMPLETED";
        case WL_CONNECTED:       return "CONNECTED";
        case WL_CONNECT_FAILED:  return "CONNECT_FAILED — usually a wrong password";
        case WL_CONNECTION_LOST: return "CONNECTION_LOST";
        case WL_DISCONNECTED:    return "DISCONNECTED";
        default:                 return "UNKNOWN";
    }
}

void WiFiManager_App::init() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.printf("[WiFi] Connecting to '%s'...\n", WIFI_SSID);
    unsigned long lastStatusMs = millis();
    while (WiFi.status() != WL_CONNECTED) {
        delay(250);
        Serial.print(".");
        if (millis() - lastStatusMs >= 5000) {
            lastStatusMs = millis();
            Serial.printf("\n[WiFi] Still not connected — status=%d (%s)\n",
                          (int)WiFi.status(), wifiStatusStr(WiFi.status()));
        }
    }
    Serial.println();
    Serial.println("[WiFi] Connected. IP: " + WiFi.localIP().toString()
                   + "  RSSI: " + WiFi.RSSI() + " dBm");
}

void WiFiManager_App::update() {
    if (WiFi.status() == WL_CONNECTED) return;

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
