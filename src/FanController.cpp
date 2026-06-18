#include "FanController.h"
#include "Config.h"

// Singleton pointer for ISR access (4-wire backend only)
FanController* gFanController = nullptr;

// ════════════════════════════════════════════════════════════════════
//  RELAY backend  (FAN_WIRING_RELAY)
//  2-wire DC fan switched fully on/off via a relay.
//  Fan speed is binary: 0 % = relay open (off), any % > 0 = relay closed (on).
//  No RPM sensing. Fan stall is not detectable in firmware — the physical
//  thermal fuse in the heater power path is the sole hardware safety net
//  against loss-of-airflow events in this mode.
// ════════════════════════════════════════════════════════════════════
#ifdef FAN_WIRING_RELAY

void FanController::init() {
    gFanController = this;

    pinMode(PIN_FAN1_PWM, OUTPUT);
    digitalWrite(PIN_FAN1_PWM, RELAY_OFF_LEVEL);   // fan off at boot

    // PIN_FAN2_PWM is available if a second fan is added later
    pinMode(PIN_FAN2_PWM, OUTPUT);
    digitalWrite(PIN_FAN2_PWM, RELAY_OFF_LEVEL);

    _fan1Rpm = -1;
    _fan2Rpm = -1;
    Serial.printf("[Fan] Relay backend — GPIO%d (fan1 exhaust) LOW/OFF at boot\n",
                  PIN_FAN1_PWM);
}

void FanController::setFan1Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan1Pct = pct;
    digitalWrite(PIN_FAN1_PWM, (_fan1Pct > 0) ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

void FanController::setFan2Speed(uint8_t pct) {
    // Fan 2 not installed — stub kept so the rest of the firmware compiles
    // and a second fan can be added without code changes.
    pct = min(pct, (uint8_t)100);
    _fan2Pct = pct;
    digitalWrite(PIN_FAN2_PWM, (_fan2Pct > 0) ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

void FanController::update(DryerState& state) {
    // Relay fans: always report 0 or 100 (no partial speeds), no RPM
    state.fan1SpeedPct = (_fan1Pct > 0) ? 100 : 0;
    state.fan2SpeedPct = (_fan2Pct > 0) ? 100 : 0;
    state.fan1Rpm      = -1;
    state.fan2Rpm      = -1;
    // Stall flags cannot be set in relay mode — clear them defensively
    state.alertFlags  &= ~(ALERT_FAN_STALL_FAN1 | ALERT_FAN_STALL_FAN2);
}

#endif  // FAN_WIRING_RELAY


// ════════════════════════════════════════════════════════════════════
//  2-WIRE MOSFET backend  (FAN_WIRING_2PIN_MOSFET)
//  Variable speed via LEDC PWM → N-MOSFET low-side gate.
//  No RPM feedback.
// ════════════════════════════════════════════════════════════════════
#ifdef FAN_WIRING_2PIN_MOSFET

static uint8_t pctToDuty(uint8_t pct) {
    return (uint8_t)((uint32_t)pct * 255 / 100);
}

void FanController::init() {
    gFanController = this;
    ledcSetup(LEDC_CH_FAN1, LEDC_FREQ_2WIRE, LEDC_RESOLUTION);
    ledcSetup(LEDC_CH_FAN2, LEDC_FREQ_2WIRE, LEDC_RESOLUTION);
    ledcAttachPin(PIN_FAN1_PWM, LEDC_CH_FAN1);
    ledcAttachPin(PIN_FAN2_PWM, LEDC_CH_FAN2);
    ledcWrite(LEDC_CH_FAN1, 0);
    ledcWrite(LEDC_CH_FAN2, 0);
    _fan1Rpm = -1;
    _fan2Rpm = -1;
    Serial.println("[Fan] 2-wire MOSFET backend — LEDC PWM @ 1 kHz (no RPM feedback)");
}

void FanController::setFan1Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan1Pct = pct;
    ledcWrite(LEDC_CH_FAN1, pctToDuty(pct));
    _fan1StallStartMs = 0;
}

void FanController::setFan2Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan2Pct = pct;
    ledcWrite(LEDC_CH_FAN2, pctToDuty(pct));
    _fan2StallStartMs = 0;
}

void FanController::update(DryerState& state) {
    state.fan1SpeedPct = _fan1Pct;
    state.fan2SpeedPct = _fan2Pct;
    state.fan1Rpm      = -1;
    state.fan2Rpm      = -1;
}

#endif  // FAN_WIRING_2PIN_MOSFET


// ════════════════════════════════════════════════════════════════════
//  4-WIRE PWM+TACH backend  (FAN_WIRING_4PIN_PWM_TACH)
//  Variable speed (25 kHz) + RPM sensing via tach interrupt.
//  Full stall detection in SafetyMonitor.
// ════════════════════════════════════════════════════════════════════
#ifdef FAN_WIRING_4PIN_PWM_TACH

void FanController::init() {
    gFanController = this;
    ledcSetup(LEDC_CH_FAN1, LEDC_FREQ_4WIRE, LEDC_RESOLUTION);
    ledcSetup(LEDC_CH_FAN2, LEDC_FREQ_4WIRE, LEDC_RESOLUTION);
    ledcAttachPin(PIN_FAN1_PWM, LEDC_CH_FAN1);
    ledcAttachPin(PIN_FAN2_PWM, LEDC_CH_FAN2);
    ledcWrite(LEDC_CH_FAN1, 0);
    ledcWrite(LEDC_CH_FAN2, 0);

    pinMode(PIN_FAN1_TACH, INPUT);
    pinMode(PIN_FAN2_TACH, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIN_FAN1_TACH), fan1TachISR, FALLING);
    attachInterrupt(digitalPinToInterrupt(PIN_FAN2_TACH), fan2TachISR, FALLING);

    _lastRpmCalcMs = millis();
    _fan1Rpm = 0;
    _fan2Rpm = 0;
    Serial.println("[Fan] 4-wire PWM+tach backend — 25 kHz + RPM/stall detection");
}

void FanController::setFan1Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan1Pct = pct;
    ledcWrite(LEDC_CH_FAN1, (uint8_t)((uint32_t)pct * 255 / 100));
    _fan1StallStartMs = 0;
}

void FanController::setFan2Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan2Pct = pct;
    ledcWrite(LEDC_CH_FAN2, (uint8_t)((uint32_t)pct * 255 / 100));
    _fan2StallStartMs = 0;
}

void FanController::update(DryerState& state) {
    calculateRpm();

    // Fan 1 stall (exhaust fan — critical when heater is on)
    if (_fan1Pct > 0 && _fan1Rpm == 0) {
        if (_fan1StallStartMs == 0) _fan1StallStartMs = millis();
        if (millis() - _fan1StallStartMs > FAN_STALL_TIMEOUT_MS) {
            _fan1Stalled = true;
            state.alertFlags |= ALERT_FAN_STALL_FAN1;
        }
    } else {
        _fan1StallStartMs = 0;
        if (_fan1Stalled) {
            _fan1Stalled = false;
            state.alertFlags &= ~ALERT_FAN_STALL_FAN1;
            Serial.println("[Fan] Fan1 stall cleared");
        }
    }

    // Fan 2 stall (lower severity)
    if (_fan2Pct > 0 && _fan2Rpm == 0) {
        if (_fan2StallStartMs == 0) _fan2StallStartMs = millis();
        if (millis() - _fan2StallStartMs > FAN_STALL_TIMEOUT_MS) {
            _fan2Stalled = true;
            state.alertFlags |= ALERT_FAN_STALL_FAN2;
        }
    } else {
        _fan2StallStartMs = 0;
        if (_fan2Stalled) {
            _fan2Stalled = false;
            state.alertFlags &= ~ALERT_FAN_STALL_FAN2;
            Serial.println("[Fan] Fan2 stall cleared");
        }
    }

    state.fan1SpeedPct = _fan1Pct;
    state.fan2SpeedPct = _fan2Pct;
    state.fan1Rpm      = _fan1Rpm;
    state.fan2Rpm      = _fan2Rpm;
}

void IRAM_ATTR FanController::fan1TachISR() {
    if (gFanController) gFanController->_fan1PulseCount++;
}
void IRAM_ATTR FanController::fan2TachISR() {
    if (gFanController) gFanController->_fan2PulseCount++;
}

void FanController::calculateRpm() {
    constexpr unsigned long CALC_INTERVAL_MS = 1000UL;
    unsigned long now = millis();
    if (now - _lastRpmCalcMs < CALC_INTERVAL_MS) return;
    float dt = (now - _lastRpmCalcMs) / 1000.0f;
    noInterrupts();
    unsigned long p1 = _fan1PulseCount; _fan1PulseCount = 0;
    unsigned long p2 = _fan2PulseCount; _fan2PulseCount = 0;
    interrupts();
    _fan1Rpm = (int16_t)((p1 / 2.0f / dt) * 60.0f);
    _fan2Rpm = (int16_t)((p2 / 2.0f / dt) * 60.0f);
    _lastRpmCalcMs = now;
}

#endif  // FAN_WIRING_4PIN_PWM_TACH
