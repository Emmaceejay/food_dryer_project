#include "StatusLed.h"
#include "Config.h"

void StatusLed::init() {
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);
    _pattern      = LedPattern::SLOW_BLINK;
    _ledState     = false;
    _lastToggleMs = millis();
    _blinkCount   = 0;
}

void StatusLed::setPattern(LedPattern p) {
    if (_pattern == p) return;
    _pattern      = p;
    _lastToggleMs = millis();
    _blinkCount   = 0;
    // Immediately reflect solid patterns
    if (p == LedPattern::PORTAL_SOLID) {
        _ledState = true;
        digitalWrite(PIN_STATUS_LED, HIGH);
    } else if (p == LedPattern::OFF) {
        _ledState = false;
        digitalWrite(PIN_STATUS_LED, LOW);
    }
}

void StatusLed::update() {
    unsigned long now     = millis();
    unsigned long elapsed = now - _lastToggleMs;

    switch (_pattern) {
        case LedPattern::OFF:
        case LedPattern::PORTAL_SOLID:
            // State already set in setPattern(); nothing to do
            return;

        case LedPattern::SLOW_BLINK: {
            // 1 Hz — 500 ms on, 500 ms off
            if (elapsed >= 500UL) {
                _ledState = !_ledState;
                digitalWrite(PIN_STATUS_LED, _ledState ? HIGH : LOW);
                _lastToggleMs = now;
            }
            break;
        }

        case LedPattern::FAST_BLINK: {
            // 5 Hz — 100 ms on, 100 ms off
            if (elapsed >= 100UL) {
                _ledState = !_ledState;
                digitalWrite(PIN_STATUS_LED, _ledState ? HIGH : LOW);
                _lastToggleMs = now;
            }
            break;
        }

        case LedPattern::HEARTBEAT: {
            // Brief 80 ms flash every 3 s: ON for 80 ms then OFF for ~2920 ms
            if (_ledState && elapsed >= 80UL) {
                _ledState = false;
                digitalWrite(PIN_STATUS_LED, LOW);
                _lastToggleMs = now;
            } else if (!_ledState && elapsed >= 3000UL) {
                _ledState = true;
                digitalWrite(PIN_STATUS_LED, HIGH);
                _lastToggleMs = now;
            }
            break;
        }

        case LedPattern::DOUBLE_BLINK: {
            // Two 80 ms flashes separated by 100 ms gap, then 1800 ms off
            // Sequence: ON(80) OFF(100) ON(80) OFF(1800)
            static const uint16_t steps[] = { 80, 100, 80, 1800 };
            constexpr uint8_t     nSteps  = sizeof(steps) / sizeof(steps[0]);

            if (elapsed >= steps[_blinkCount]) {
                _lastToggleMs = now;
                _blinkCount   = (_blinkCount + 1) % nSteps;
                // Even steps = ON, odd steps = OFF
                _ledState = (_blinkCount % 2 == 0);
                digitalWrite(PIN_STATUS_LED, _ledState ? HIGH : LOW);
            }
            break;
        }
    }
}
