#include "FanController.h"
#include "Config.h"

// 2-wire DC exhaust fan switched fully on/off via a relay. No RPM
// sensing, no fan-stall detection possible in firmware in this mode —
// there is no physical thermal fuse in this build either, so a stalled
// fan with the heating element still powered has no dedicated hardware
// backstop. SafetyMonitor's OVERTEMP_CUTOFF_C (85°C, chamber sensor)
// eventually catches the resulting temperature rise, but with whatever
// lag the chamber takes to actually heat up without airflow.

void FanController::init() {
    pinMode(PIN_FAN1_CTRL, OUTPUT);
    digitalWrite(PIN_FAN1_CTRL, RELAY_OFF_LEVEL);   // fan off at boot

    Serial.printf("[Fan] Relay backend — GPIO%d (exhaust fan) LOW/OFF at boot\n",
                  PIN_FAN1_CTRL);
}

void FanController::setFan1Speed(uint8_t pct) {
    pct = min(pct, (uint8_t)100);
    _fan1Pct = pct;
    digitalWrite(PIN_FAN1_CTRL, (_fan1Pct > 0) ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

void FanController::update(DryerState& state) {
    // Relay fan: always report 0 or 100 (no partial speeds)
    state.fan1SpeedPct = (_fan1Pct > 0) ? 100 : 0;
}
