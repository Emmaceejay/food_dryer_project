#pragma once
#include <Arduino.h>
#include "Config.h"         // MAX_CUSTOM_PROFILES must be defined before use
#include "DryerState.h"
#include "DryingProfiles.h"
#include "FanController.h"

// ── DryingProfileManager ─────────────────────────────────────────────
// Manages built-in presets (in flash) and user-defined custom profiles
// stored via ConfigManager (Preferences.h, namespace "profiles").
//
// selectProfile() applies target_temp and default fan speeds to the
// provided state and FanController. Built-in presets are always available.
//
// pushCustomProfile() validates and persists a custom profile received
// as a JSON string from the MQTT config topic.
//   Validation enforces:
//     • targetTemp within [profile.minAllowedTemp, PROFILE_MAX_TEMP]
//     • fan speeds within [0, 100]
//     • A food_category field (optional) can tighten the temp floor
//       for meat/fish categories if supplied
//   Returns true on success, false with an error message on rejection.
//
// listProfiles() fills a buffer with a JSON array of all known profiles
// (built-in + custom) for the announce payload.

class DryingProfileManager {
public:
    void init();

    // Apply a profile by id — returns false if id is unknown
    bool selectProfile(const String& id, DryerState& state, FanController& fans);

    // Receive and store a custom profile from the app (JSON string)
    bool pushCustomProfile(const String& jsonStr, String& errorOut);

    // Fill buf with JSON array of all profile ids and labels
    void listProfiles(char* buf, size_t bufLen) const;

    // Get the currently active profile struct (copy)
    DryingProfile getActiveProfile() const { return _active; }

private:
    DryingProfile _active;   // current profile copy

    // Custom profile storage (loaded from Preferences on init)
    DryingProfile _custom[MAX_CUSTOM_PROFILES];
    uint8_t       _customCount = 0;

    void loadCustomFromPrefs();
    void saveCustomToPrefs() const;

    bool findBuiltIn(const String& id, DryingProfile& out) const;
    bool findCustom(const String& id, DryingProfile& out) const;
};
