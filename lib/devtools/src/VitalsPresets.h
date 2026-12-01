#pragma once

#include <math.h>

#include "domain/EarlyWarning.h"

// ======================================================
// Simulated scenarios for the alert engine, triggered by a digit key over Serial.
// Used to test and demo alert levels without producing real abnormal vitals.
// '0' = stop simulation (handled by SerialRemote)
// ======================================================

struct VitalsPreset {
    char key;
    const char* name;
    int heartRate;     // < 0: no value
    int spo2;          // < 0: no value
    float bodyC;       // NAN: no value
    bool calibrated;
};

// NEWS2 score is included in the name for comparison with the screen
constexpr VitalsPreset VITALS_PRESETS[] = {
    {'1', "normal HR72 SpO2 98 T36.6 (EWS 0)", 72, 98, 36.6f, true},
    {'2', "warning HR105 SpO2 95 T38.4 (EWS 3)", 105, 95, 38.4f, true},
    {'3', "critical SpO2 90 (red score, 8 s)", 72, 90, 36.6f, true},
    {'4', "extreme SpO2 84 (immediate)", 72, 84, 36.6f, true},
    {'5', "critical total HR120 SpO2 95 T39.5 (EWS 5)", 120, 95, 39.5f, true},
    {'6', "hypothermia T34.8 uncalibrated (5 min)", -1, -1, 34.8f, false},
    {'7', "worse HR135 SpO2 90 (EWS 6, escalation)", 135, 90, 36.6f, true},
    {'8', "signal lost: no finger, T36.6", -1, -1, 36.6f, true},
};

inline bool findVitalsPreset(char key, VitalSigns& out, const char*& name) {
    for (const VitalsPreset& preset : VITALS_PRESETS) {
        if (preset.key != key) {
            continue;
        }

        out = VitalSigns();

        if (preset.heartRate >= 0) {
            out.heartRateValid = true;
            out.heartRate = (uint16_t)preset.heartRate;
        }

        if (preset.spo2 >= 0) {
            out.spo2Valid = true;
            out.spo2 = (uint8_t)preset.spo2;
        }

        if (!isnan(preset.bodyC)) {
            out.temperatureValid = true;
            out.bodyC = preset.bodyC;
            out.temperatureCalibrated = preset.calibrated;
        }

        name = preset.name;
        return true;
    }

    return false;
}
