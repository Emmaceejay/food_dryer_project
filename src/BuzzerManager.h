#pragma once
#include <Arduino.h>

// ── Non-blocking buzzer sequencer ────────────────────────────────────
// Drives a TMB12A12 (12V, 2-pin, self-drive magnetic transducer — buzzes
// on steady DC via its own internal oscillator) switched through an
// external transistor stage, same as a relay channel — see Config.h's
// PIN_BUZZER comment for the wiring. Firmware-side this is just an on/off
// GPIO, identical in shape to StatusLed's blink patterns.
//
// Call init() once in setup(), update() every loop() iteration.
//
// Two independent kinds of feedback:
//   - beep(): a short one-shot pattern (command applied/rejected). A new
//     call always restarts the sequence — there is no queue, so a burst
//     of rapid commands just re-triggers the same short beep rather than
//     stacking up a backlog of them.
//   - setAlarm(): a persistent pattern that keeps repeating on its own
//     schedule until cleared (NONE) — used for the low-battery warning,
//     which needs to keep reminding the operator for as long as the
//     condition holds. A one-shot beep() temporarily takes over the
//     buzzer output; the alarm resumes its own timing right after.
//
// Boot-button actions (WiFi portal, factory reset in main.cpp) do NOT use
// this async API — both of those call sites already block loop() by
// design (see WiFiManager_App::openPortal() / the ESP.restart() path), so
// a queued pattern would never get an update() call to actually play. They
// call beepBlocking() directly instead — see that method's comment.

enum class BuzzerBeep : uint8_t {
    CONFIRM = 0,   // 1 short beep  — command applied
    REJECT  = 1,   // 2 short beeps — command/profile rejected
};

enum class BuzzerAlarm : uint8_t {
    NONE             = 0,
    LOW_BATTERY_WARN = 1,   // 3 short beeps, repeating every ~60 s
    LOW_BATTERY_CRIT = 2,   // 3 short beeps, repeating every ~15 s
};

class BuzzerManager {
public:
    void init();
    void update();

    void beep(BuzzerBeep pattern);
    void setAlarm(BuzzerAlarm pattern);

    // Blocking beep for the two boot-button call sites in main.cpp that
    // already block loop() by design (WiFi portal open, factory reset
    // restart) — see class comment above. Never call this anywhere else;
    // it stalls safety checks and the watchdog feed for its duration.
    void beepBlocking(uint16_t onMs, uint16_t offMs = 0, uint8_t repeats = 1);

private:
    BuzzerAlarm _alarm = BuzzerAlarm::NONE;

    // One-shot sequence player
    const uint16_t* _oneShotSteps  = nullptr;
    uint8_t          _oneShotCount = 0;
    uint8_t          _oneShotIndex = 0;
    bool             _oneShotActive = false;
    unsigned long    _oneShotLastMs = 0;

    // Alarm sequence player (loops indefinitely while _alarm != NONE)
    uint8_t       _alarmStepIndex = 0;
    unsigned long _alarmLastMs    = 0;

    void setOutput(bool on);
};
