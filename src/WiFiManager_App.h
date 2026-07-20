#pragma once
#include <Arduino.h>

// ── WiFiManager_App ───────────────────────────────────────────────────
// Thin wrapper around the tzapu WiFiManager library.
//
// First boot / factory-reset flow:
//   1. No saved WiFi credentials → starts a captive-portal AP named
//      "Dryer_XXXXXX" (last 6 MAC chars).
//   2. User connects their phone to that AP; browser auto-opens the
//      config page (captive portal).
//   3. User picks their home SSID, enters password → device connects
//      onto the home network.
//   4. Auth token (from ConfigManager) is shown on the portal page
//      so the user can record it for the app's pairing screen.
//
//   The portal is offered in WIFI_INITIAL_PORTAL_TIMEOUT_S-second windows
//   (see Config.h) — if nobody finishes within one window, it simply
//   REOPENS for another window rather than rebooting the device. Nothing
//   else is running at this point (no drying cycle is possible yet), so
//   retrying indefinitely costs nothing and never strands the operator
//   mid-setup with an unexplained restart.
//
// Subsequent boots:
//   WiFiManager auto-connects to saved credentials — the portal is
//   NOT re-triggered at boot. Only a factory-reset (hold BOOT button)
//   or credential erase re-opens it there.
//
// Runtime reconnection + auto re-provisioning:
//   update() polls WiFi.status() and re-tries connection with the
//   saved credentials on a backoff timer (every INTERVAL_MQTT_RECONNECT).
//   If the known network stays unreachable for WIFI_LOST_PORTAL_TRIGGER_MS
//   (see Config.h), update() automatically reopens the setup portal — in
//   NON-BLOCKING mode (setConfigPortalBlocking(false) + process()), so
//   this never stalls loop(): safety monitoring, sensors, and heater/fan
//   control keep running exactly as normal, including through an active
//   drying cycle, the whole time the portal is open.
//
//   The portal has NO timeout — it stays open until someone actually
//   submits new credentials through it, not just for a brief window that
//   could be missed. While it's open, update() also periodically (every
//   WIFI_PORTAL_SELF_HEAL_INTERVAL_MS) briefly steps out of AP mode —
//   WITHOUT ever rebooting the device — to retry the ORIGINAL saved
//   credentials in case that network has come back on its own, so a
//   transient outage that's already resolved doesn't strand the dryer in
//   setup mode indefinitely. That check is skipped whenever a phone is
//   currently connected to the setup AP (WiFi.softAPgetStationNum() > 0),
//   so it can never interrupt someone mid-way through configuring.

class WiFiManager_App {
public:
    // Call in setup() AFTER MqttManager::init() (deviceName should come from
    // mqtt.deviceName(), which is only populated once that's run — passing
    // it in before that returns an empty name and the AP falls back to a
    // placeholder).
    // Blocks until connected or portal times out (see PORTAL_TIMEOUT_S).
    // authToken is displayed on the captive portal page.
    void init(const String& deviceName, const String& authToken);

    // Call every loop() — handles reconnect backoff, the non-blocking
    // runtime portal, and its periodic background self-heal check. Never
    // blocks and never reboots the device.
    void update();

    bool isConnected() const;
    int8_t rssi() const;

    // True while the runtime (non-blocking) setup portal is open, i.e.
    // the device lost its known network and is waiting to be
    // reconfigured. Distinct from the initial blocking portal at boot,
    // which is over (one way or another) before update() is ever called.
    // Stays true through brief background self-heal checks too — from the
    // outside (e.g. the status LED) this is one continuous "in setup mode"
    // state, the self-heal mechanics are an internal implementation detail.
    bool isPortalActive() const { return _portalActive || _selfHealChecking; }

    // Erase saved credentials and reboot into portal mode.
    // Call from the factory-reset handler.
    void eraseAndReboot();

private:
    String        _apName;
    unsigned long _lastReconnectAttemptMs = 0;
    unsigned long _disconnectedSinceMs    = 0;   // 0 = currently connected
    bool          _portalActive           = false;

    // Background self-heal (see class comment above).
    bool          _selfHealChecking       = false;
    unsigned long _selfHealStartedMs      = 0;
    unsigned long _lastSelfHealAttemptMs  = 0;   // 0 = due immediately on next portal open
};
