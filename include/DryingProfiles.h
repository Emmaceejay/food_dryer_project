#pragma once
#include <Arduino.h>

// ╔══════════════════════════════════════════════════════════════════╗
// ║  DryingProfiles.h — Built-in drying profile definitions         ║
// ║                                                                  ║
// ║  These presets are stored in flash and are ALWAYS available,    ║
// ║  even with zero network connectivity or app pairing.            ║
// ║  Food-safety temperature floors for meat and fish are enforced  ║
// ║  here and re-validated by DryingProfileManager when the user    ║
// ║  pushes a custom profile from the app.                          ║
// ╚══════════════════════════════════════════════════════════════════╝

struct DryingProfile {
    const char* id;                // e.g. "fruit", "meat", "custom_0"
    const char* label;             // Human-readable display name
    float       targetTemp;        // °C centre point for hysteresis control
    const char* humidityBehavior;  // Descriptive enum for app UI
    uint16_t    durationMinHours;  // Typical lower bound (informational)
    uint16_t    durationMaxHours;  // Typical upper bound (informational)
    uint8_t     fan1DefaultPct;    // Fan 1 auto-mode speed (0-100%)
    uint8_t     fan2DefaultPct;    // Fan 2 auto-mode speed (0-100%)
    bool        isBuiltIn;         // false for custom profiles
    float       minAllowedTemp;    // FOOD SAFETY: custom profiles for this
                                   // category cannot go below this floor
    float       dryDoneThresholdGm3; // ΔAH (g/m³) below which drying is considered complete.
                                     // Meat/fish need a lower threshold (more thorough drying)
                                     // than fruit/vegetables.
};

// ── Built-in presets ─────────────────────────────────────────────────
// Target temperatures follow food-safety guidance:
//   • Meat / fish must sustain ≥60°C and reach temperature within ~4 h
//     to clear the bacterial danger zone (4–60°C). The firmware hard-
//     blocks any custom profile that sets a lower floor for these
//     categories (see DryingProfileManager::pushCustomProfile).
//   • Fruit and vegetables have no strict safety-temperature floor;
//     a sanity minimum of 35°C is used to block obviously wrong values.
//
// Duration ranges are informational only — the operator must use
// texture/moisture checks alongside the timer.
// ─────────────────────────────────────────────────────────────────────
static const DryingProfile BUILTIN_PROFILES[] = {
    // dryDoneThresholdGm3 calibration notes:
    //   Fruit/veg: surface moisture releases quickly → 2.0 / 1.5 g/m³ sufficient
    //   Meat/fish: internal moisture migrates slowly; need more thorough drying
    //              → tighter threshold (1.0 / 0.8 g/m³) + longer 30-min hold
    //   All thresholds assume good airflow and properly sliced food.
    //   Calibrate against actual weight-loss measurements on first batches.
    //
    //  id           label           temp    humidity         dur   dur  f1   f2  builtin  minTemp  dryThresh(g/m³)
    {  "fruit",     "Fruit",         57.5f, "decreasing",     6,   12,  60,  50,  true,   35.0f,   2.0f },
    {  "vegetable", "Vegetable",     52.5f, "decreasing",     4,   10,  55,  45,  true,   35.0f,   1.5f },
    {  "meat",      "Meat / Jerky",  65.0f, "decreasing",     6,   10,  80,  65,  true,   60.0f,   1.0f },
    {  "fish",      "Fish",          68.0f, "decreasing",     6,   12,  80,  65,  true,   60.0f,   0.8f }
};

static const uint8_t BUILTIN_PROFILE_COUNT =
    sizeof(BUILTIN_PROFILES) / sizeof(BUILTIN_PROFILES[0]);

// Global maximum allowed target temp (sanity ceiling — above the firmware
// overtemp cutoff of 85°C would be nonsensical and is rejected).
static const float PROFILE_MAX_TEMP = 80.0f;
