#pragma once

// ╔══════════════════════════════════════════════════════════════════╗
// ║  Secrets.h — Real WiFi + MQTT credentials. NOT committed to git. ║
// ║  See Secrets.h.example for the template new clones start from.  ║
// ╚══════════════════════════════════════════════════════════════════╝

// ── MQTT (private HiveMQ Cloud cluster) ─────────────────────────────
#define MQTT_DEFAULT_HOST  "ebcc0da5f0064096845e7234ab714b7b.s1.eu.hivemq.cloud"
#define MQTT_DEFAULT_PORT  8883
#define MQTT_DEFAULT_TLS   true
#define MQTT_DEFAULT_USER  "admin1"
#define MQTT_DEFAULT_PASS  "idontknow"

// ── Auth token ───────────────────────────────────────────────────────
// Gates the MQTT config topic and the local HTTP control API. Fixed here
// (rather than generated into NVS at first boot) so it survives the
// full-chip erase that happens before every upload — otherwise it would
// regenerate on every reflash, and app/.env's VITE_AUTH_TOKEN would need
// updating to match every single time. Copy this exact value into
// app/.env's VITE_AUTH_TOKEN once; it never needs to change again unless
// you deliberately rotate it here.
#define AUTH_TOKEN  "6dbced8a49aa24c4fc2a891fef03bf6f"
