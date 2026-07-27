#include "BuzzerManager.h"
#include "Config.h"

// Step arrays: alternating ON/OFF durations in ms, index 0 is always ON.
static const uint16_t STEPS_CONFIRM[] = { 80 };
static const uint16_t STEPS_REJECT[]  = { 70, 70, 70 };

// Alarm patterns: N quick beeps followed by a long OFF tail (last
// element) that sets the overall repeat period. Beep count, duration and
// period are all varied per pattern so each condition has its own
// recognisable "signature" — see the urgency ordering in BuzzerManager.h.
static const uint16_t STEPS_ALARM_WARN[]    = { 70, 70, 70, 70, 70, 59650 };                // 3x70ms beeps, 60s period
static const uint16_t STEPS_ALARM_CRIT[]    = { 70, 70, 70, 70, 70, 14650 };                // 3x70ms beeps, 15s period
static const uint16_t STEPS_ALARM_INLET[]   = { 150, 150, 150, 150, 150, 19250 };           // 3x150ms beeps, 20s period
static const uint16_t STEPS_ALARM_CHAMBER[] = { 100, 60, 100, 60, 100, 60, 100, 7420 };     // 4x100ms rapid beeps, 8s period

struct AlarmSteps {
    const uint16_t* steps;
    uint8_t         count;
};

static AlarmSteps alarmSteps(BuzzerAlarm pattern) {
    switch (pattern) {
        case BuzzerAlarm::LOW_BATTERY_CRIT:
            return { STEPS_ALARM_CRIT, sizeof(STEPS_ALARM_CRIT) / sizeof(uint16_t) };
        case BuzzerAlarm::SENSOR_FAULT_INLET:
            return { STEPS_ALARM_INLET, sizeof(STEPS_ALARM_INLET) / sizeof(uint16_t) };
        case BuzzerAlarm::SENSOR_FAULT_CHAMBER:
            return { STEPS_ALARM_CHAMBER, sizeof(STEPS_ALARM_CHAMBER) / sizeof(uint16_t) };
        case BuzzerAlarm::NONE:
            return { nullptr, 0 };
        case BuzzerAlarm::LOW_BATTERY_WARN:
        default:
            return { STEPS_ALARM_WARN, sizeof(STEPS_ALARM_WARN) / sizeof(uint16_t) };
    }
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
    _alarm = pattern;
    AlarmSteps s     = alarmSteps(pattern);
    _alarmSteps      = s.steps;
    _alarmStepCount  = s.count;
    _alarmStepIndex  = 0;
    _alarmLastMs     = millis();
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

    if (now - _alarmLastMs >= _alarmSteps[_alarmStepIndex]) {
        _alarmLastMs    = now;
        _alarmStepIndex = (_alarmStepIndex + 1) % _alarmStepCount;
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
