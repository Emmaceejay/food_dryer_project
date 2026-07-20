#pragma once

// ╔══════════════════════════════════════════════════════════════════╗
// ║  Secrets.h — Real WiFi + MQTT credentials. NOT committed to git. ║
// ║  See Secrets.h.example for the template new clones start from.  ║
// ╚══════════════════════════════════════════════════════════════════╝

// ── WiFi ─────────────────────────────────────────────────────────────
#define WIFI_SSID      "BHN-LOGISTICS"
#define WIFI_PASSWORD  "OFFICE24PHC"

// ── MQTT (private HiveMQ Cloud cluster) ─────────────────────────────
#define MQTT_DEFAULT_HOST  "ebcc0da5f0064096845e7234ab714b7b.s1.eu.hivemq.cloud"
#define MQTT_DEFAULT_PORT  8883
#define MQTT_DEFAULT_TLS   true
#define MQTT_DEFAULT_USER  "admin1"
#define MQTT_DEFAULT_PASS  "idontknow"
