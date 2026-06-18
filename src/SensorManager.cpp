#include "SensorManager.h"
#include "Config.h"
#include <DHT.h>

// DHT library objects — static to this translation unit
static DHT dhtInlet(PIN_DHT22_INLET,   DHT22);
static DHT dhtChamber(PIN_DHT22_CHAMBER, DHT22);

void SensorManager::init() {
    dhtInlet.begin();
    dhtChamber.begin();
    Serial.println("[Sensor] DHT22 sensors initialised (inlet=GPIO"
                   + String(PIN_DHT22_INLET) + ", chamber=GPIO"
                   + String(PIN_DHT22_CHAMBER) + ")");
}

void SensorManager::update(DryerState& state) {
    if (millis() - _lastReadMs < INTERVAL_SENSOR_MS) return;
    _lastReadMs = millis();

    // ── Inlet sensor (ambient / pre-chamber air) ─────────────────────
    float ti = dhtInlet.readTemperature();
    float hi = dhtInlet.readHumidity();

    if (!isnan(ti) && !isnan(hi)) {
        _lastTempInlet = ti;
        _lastHumInlet  = hi;
        _inletFails    = 0;
        state.alertFlags &= ~ALERT_SENSOR_FAULT_INLET;   // auto-clear on recovery
    } else {
        _inletFails = min((uint8_t)(_inletFails + 1), (uint8_t)10);
        Serial.printf("[Sensor] Inlet DHT22 read failed (%u/%u consecutive)\n",
                      _inletFails, SENSOR_FAULT_THRESHOLD);
        if (_inletFails >= SENSOR_FAULT_THRESHOLD) {
            state.alertFlags |= ALERT_SENSOR_FAULT_INLET;
        }
    }
    // Always publish last-good value to state (NAN until first good read)
    state.tempInlet    = _lastTempInlet;
    state.humidityInlet = _lastHumInlet;

    // ── Chamber sensor (safety-critical — gates heater control) ──────
    float tc = dhtChamber.readTemperature();
    float hc = dhtChamber.readHumidity();

    if (!isnan(tc) && !isnan(hc)) {
        _lastTempChamber = tc;
        _lastHumChamber  = hc;
        _chamberFails    = 0;
        state.alertFlags &= ~ALERT_SENSOR_FAULT_CHAMBER;  // auto-clear on recovery
    } else {
        _chamberFails = min((uint8_t)(_chamberFails + 1), (uint8_t)10);
        Serial.printf("[Sensor] Chamber DHT22 read failed (%u/%u consecutive)\n",
                      _chamberFails, SENSOR_FAULT_THRESHOLD);
        if (_chamberFails >= SENSOR_FAULT_THRESHOLD) {
            state.alertFlags |= ALERT_SENSOR_FAULT_CHAMBER;
            Serial.println("[Sensor] !! CHAMBER SENSOR FAULT — heater will be cut by SafetyMonitor");
        }
    }
    state.tempChamber     = _lastTempChamber;
    state.humidityChamber = _lastHumChamber;
}
