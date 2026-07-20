#include "WiFiManager_App.h"
#include "Config.h"
#include <WiFiManager.h>   // tzapu/WiFiManager

static WiFiManager wm;

void WiFiManager_App::init(const String& deviceName, const String& authToken) {
    // AP name: e.g. "Dryer_A1B2C3". deviceName (from MqttManager) already
    // carries the "Dryer_" prefix — don't add AP_NAME_PREFIX again here, or
    // the AP ends up named "Dryer_Dryer_A1B2C3". Stored (not just local)
    // because update() reuses it if the runtime portal needs to reopen later.
    _apName = deviceName;

    // Display the auth token on the captive portal page as a read-only param
    // so the user can see it without a serial terminal. `static`: WiFiManager
    // keeps a raw pointer to this object (wm.addParameter stores `&tokenParam`,
    // not a copy) and the runtime portal (see update()) can re-render it long
    // after init() returns, so it must outlive this function — a plain local
    // here would be a use-after-free the first time the portal reopens later.
    static WiFiManagerParameter tokenParam(
        "auth_token",
        "Device Auth Token (for the app pairing screen — read-only):",
        authToken.c_str(),
        40
    );
    wm.addParameter(&tokenParam);

    wm.setConfigPortalTimeout(WIFI_INITIAL_PORTAL_TIMEOUT_S);
    wm.setConnectTimeout(20);          // STA connect attempt timeout (s)
    wm.setSaveConnectTimeout(30);
    wm.setDebugOutput(false);          // silence WiFiManager's own serial noise

    Serial.printf("[WiFi] Connecting... AP fallback: '%s' (setup window: %us per attempt, no reboot on timeout)\n",
                  _apName.c_str(), (unsigned)WIFI_INITIAL_PORTAL_TIMEOUT_S);

    // Keep reopening the setup portal until the device actually connects —
    // deliberately NOT rebooting on timeout. At first boot / after a
    // credential erase, nothing else is running yet (no drying cycle is
    // possible), so simply giving the operator another
    // WIFI_INITIAL_PORTAL_TIMEOUT_S-second window costs nothing and never
    // strands them mid-setup with an unexplained restart — autoConnect()
    // also always retries the (still) saved credentials first on each
    // pass, so this doubles as a retry if the network was just slow to
    // come up.
    while (!wm.autoConnect(_apName.c_str())) {
        Serial.println("[WiFi] Setup window elapsed without a connection — reopening the portal...");
    }

    Serial.println("[WiFi] Connected. IP: " + WiFi.localIP().toString()
                   + "  RSSI: " + WiFi.RSSI() + " dBm");
}

void WiFiManager_App::update() {
    if (WiFi.status() == WL_CONNECTED) {
        _lastReconnectAttemptMs = 0;
        _disconnectedSinceMs    = 0;
        _portalActive           = false;
        _selfHealChecking       = false;
        return;
    }

    // Mid-way through a brief, non-blocking background check of whether the
    // ORIGINAL saved network has come back — the setup AP is torn down for
    // this window (see below for why), no device reboot involved either way.
    if (_selfHealChecking) {
        if (millis() - _selfHealStartedMs >= WIFI_PORTAL_SELF_HEAL_GRACE_MS) {
            // Didn't reconnect in time — give up on this attempt and reopen
            // the setup portal so the dryer stays reachable for reconfiguring.
            Serial.println("[WiFi] Original network still unreachable — reopening setup portal.");
            _selfHealChecking = false;
            wm.setConfigPortalBlocking(false);
            wm.setConfigPortalTimeout(0);
            wm.startConfigPortal(_apName.c_str());
            _portalActive = true;
        }
        // If it DOES connect within the grace window, the WL_CONNECTED
        // branch at the top of a later update() call catches it and resets
        // everything — nothing more to do here in that case.
        return;
    }

    // Runtime portal already open — just keep pumping it. Never blocks:
    // process() does one non-blocking pass of the DNS/HTTP handling and
    // returns immediately either way. The portal has no timeout (see
    // below) so it stays up indefinitely until someone actually submits
    // new credentials — it will not silently disappear and leave the
    // dryer unreachable again. The getConfigPortalActive() branch is a
    // defensive fallback only, in case the library ever stops the portal
    // for a reason other than a successful save (e.g. an internal abort);
    // it should not fire in normal operation.
    if (_portalActive) {
        if (wm.process()) {
            Serial.println("[WiFi] Reconfigured via runtime portal — connected.");
            _portalActive = false;
            _disconnectedSinceMs = 0;
            return;
        }
        if (!wm.getConfigPortalActive()) {
            Serial.println("[WiFi] Runtime portal stopped unexpectedly — resuming reconnect attempts.");
            _portalActive = false;
            _disconnectedSinceMs = millis();
            return;
        }

        // Portal genuinely still open. Periodically — without ever
        // rebooting the device — briefly step out of AP mode to search for
        // the ORIGINAL saved network, in case a transient outage has
        // already resolved itself; otherwise the dryer would stay stuck in
        // setup mode indefinitely even after the real problem is gone.
        // Skipped entirely while a phone is connected to the setup AP, so
        // this can never interrupt someone mid-way through reconfiguring.
        //
        // Note: wm.stopConfigPortal() below has one unavoidable ~1s
        // delay(1000) inside it (WiFiManager's own AP-teardown stability
        // workaround, not ours to remove without patching the vendored
        // library). That's a single bounded ~1s block, at most once every
        // WIFI_PORTAL_SELF_HEAL_INTERVAL_MS — safety/heater control resume
        // immediately after, nothing like the multi-minute blocking the
        // portal itself would otherwise cause.
        unsigned long now = millis();
        if (_lastSelfHealAttemptMs == 0) _lastSelfHealAttemptMs = now;   // stagger from portal-open time
        if (now - _lastSelfHealAttemptMs >= WIFI_PORTAL_SELF_HEAL_INTERVAL_MS) {
            _lastSelfHealAttemptMs = now;
            if (WiFi.softAPgetStationNum() > 0) {
                Serial.println("[WiFi] Skipping self-heal check — a client is on the setup AP right now.");
            } else {
                Serial.println("[WiFi] Briefly checking whether the original network is back...");
                wm.stopConfigPortal();
                WiFi.mode(WIFI_STA);
                WiFi.begin();               // non-blocking — reuses the SDK-persisted saved credentials
                _selfHealChecking  = true;
                _selfHealStartedMs = now;
                _portalActive      = false; // portal is down for this window; isPortalActive() still
                                             // reports true via _selfHealChecking, see header comment
            }
        }
        return;
    }

    unsigned long now = millis();
    if (_disconnectedSinceMs == 0) _disconnectedSinceMs = now;

    // Known network unreachable for too long — reopen the setup portal so
    // the dryer can be reconfigured without a physical BOOT-button reset.
    // Non-blocking: safety monitoring, sensors, and heater/fan control
    // keep running normally the whole time this portal is open, including
    // through an active drying cycle. No timeout (0 = disabled, see
    // WiFiManager's configPortalHasTimeout()) — it stays open until a new
    // network is actually configured through it, not just for a brief
    // window the operator might miss.
    if (now - _disconnectedSinceMs >= WIFI_LOST_PORTAL_TRIGGER_MS) {
        Serial.println("[WiFi] Known network unreachable for too long — opening setup portal (non-blocking, stays open until reconfigured).");
        wm.setConfigPortalBlocking(false);
        wm.setConfigPortalTimeout(0);
        wm.startConfigPortal(_apName.c_str());
        _portalActive = true;
        _lastSelfHealAttemptMs = 0;   // stagger the first self-heal check from THIS portal-open moment
        return;
    }

    // Back-off reconnect: try every INTERVAL_MQTT_RECONNECT ms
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
