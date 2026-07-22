#include "BuzzerManager.h"
#include "Config.h"

// Step arrays: alternating ON/OFF durations in ms, index 0 is always ON.
static const uint16_t STEPS_CONFIRM[] = { 80 };
static const uint16_t STEPS_REJECT[]  = { 70, 70, 70 };

// Alarm patterns: 3 quick beeps (indices 0,2,4) then a long OFF tail
// (index 5) that sets the overall repeat period.
static constexpr uint8_t ALARM_STEP_COUNT = 6;
static const uint16_t STEPS_ALARM_WARN[ALARM_STEP_COUNT] = { 70, 70, 70, 70, 70, 59650 };   // 60 s period
static const uint16_t STEPS_ALARM_CRIT[ALARM_STEP_COUNT] = { 70, 70, 70, 70, 70, 14650 };   // 15 s period

static const uint16_t* alarmSteps(BuzzerAlarm pattern) {
    return (pattern == BuzzerAlarm::LOW_BATTERY_CRIT) ? STEPS_ALARM_CRIT : STEPS_ALARM_WARN;
}

void BuzzerManager::init() {
    pinMode(PIN_BUZZER, OUTPUT);
    setOutput(false);
}

void BuzzerManager::setOutput(bool on) {
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void BuzzerManager::beep(BuzzerBeep pattern) {
    if (pattern == BuzzerBeep::REJECT) {
        _oneShotSteps = STEPS_REJECT;
        _oneShotCount = sizeof(STEPS_REJECT) / sizeof(STEPS_REJECT[0]);
    } else {
        _oneShotSteps = STEPS_CONFIRM;
        _oneShotCount = sizeof(STEPS_CONFIRM) / sizeof(STEPS_CONFIRM[0]);
    }
    _oneShotIndex  = 0;
    _oneShotActive = true;
    _oneShotLastMs = millis();
    setOutput(true);   // index 0 is always ON by convention
}

void BuzzerManager::setAlarm(BuzzerAlarm pattern) {
    if (_alarm == pattern) return;
    _alarm          = pattern;
    _alarmStepIndex = 0;
    _alarmLastMs    = millis();
    // Reflect the change immediately unless a one-shot beep currently owns
    // the output — update() will pick the alarm back up once that finishes.
    if (!_oneShotActive) setOutput(pattern != BuzzerAlarm::NONE);
}

void BuzzerManager::update() {
    unsigned long now = millis();

    if (_oneShotActive) {
        if (now - _oneShotLastMs >= _oneShotSteps[_oneShotIndex]) {
            _oneShotLastMs = now;
            _oneShotIndex++;
            if (_oneShotIndex >= _oneShotCount) {
                _oneShotActive = false;
                setOutput(false);
                // Resume the alarm cleanly from "now" rather than wherever
                // it would have been mid-interval had it kept running.
                _alarmStepIndex = 0;
                _alarmLastMs    = now;
            } else {
                setOutput(_oneShotIndex % 2 == 0);   // even index = ON
            }
        }
        return;   // one-shot owns the buzzer output this tick regardless
    }

    if (_alarm == BuzzerAlarm::NONE) return;

    const uint16_t* steps = alarmSteps(_alarm);
    if (now - _alarmLastMs >= steps[_alarmStepIndex]) {
        _alarmLastMs    = now;
        _alarmStepIndex = (_alarmStepIndex + 1) % ALARM_STEP_COUNT;
        setOutput(_alarmStepIndex % 2 == 0);   // even index = ON
    }
}

void BuzzerManager::beepBlocking(uint16_t onMs, uint16_t offMs, uint8_t repeats) {
    for (uint8_t i = 0; i < repeats; i++) {
        setOutput(true);
        delay(onMs);
        setOutput(false);
        if (offMs && i + 1 < repeats) delay(offMs);
    }
}
