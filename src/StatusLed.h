#pragma once
#include <Arduino.h>

// ── Non-blocking LED blink state machine ─────────────────────────────
// Call init() once in setup(), then update() every loop iteration.
// Call setPattern() whenever device state changes.

enum class LedPattern : uint8_t {
    OFF            = 0,   // LED off (heater forced off / deep fault)
    SLOW_BLINK     = 1,   // 1 Hz  — connecting to WiFi / MQTT
    FAST_BLINK     = 2,   // 5 Hz  — active alert (overtemp, sensor fault, stall)
    HEARTBEAT      = 3,   // Brief single flash every 3 s — fully connected, running normally
    DOUBLE_BLINK   = 4,   // Two quick flashes every 2 s — connected, idle (no active cycle)
    PORTAL_SOLID   = 5    // Solid ON — captive portal / AP mode active
};

class StatusLed {
public:
    void init();
    void update();
    void setPattern(LedPattern p);
    LedPattern getPattern() const { return _pattern; }

private:
    LedPattern    _pattern     = LedPattern::SLOW_BLINK;
    bool          _ledState    = false;
    unsigned long _lastToggleMs = 0;
    uint8_t       _blinkCount  = 0;   // used for HEARTBEAT / DOUBLE_BLINK sequencing
};
