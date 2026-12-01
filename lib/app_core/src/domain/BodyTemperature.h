#pragma once

#include <math.h>
#include <stdint.h>

#include "domain/MeasurementLog.h"

// ======================================================
// Body temperature estimated from wrist skin temperature (MAX30205)
// Reference: equivalent to oral temperature.
// Calibration data: docs/temperature_calibration.csv
// ======================================================

namespace TemperatureThresholds {

// Skin below this level: treated as not worn / sensor not in contact with skin
constexpr float MIN_WORN_SKIN_C = 30.0f;

// Sample skin temperature every 10 seconds
constexpr uint32_t SAMPLE_INTERVAL_MS = 10000;

// Thermal equilibrium: slope over the last 3 minutes is at most 0.05 °C/min
constexpr uint32_t STABLE_WINDOW_MS = 180000;
constexpr float MAX_STABLE_RATE_C_PER_MIN = 0.05f;

// Skin temperature used for the estimate: average of the last 1 minute
constexpr uint32_t AVERAGE_WINDOW_MS = 60000;

// Provisional value after 1 minute of wear (like a smartwatch), without waiting for equilibrium.
// While the skin is still warming up, predict the equilibrium skin temperature with an exponential warming model:
//   skin_equilibrium ≈ average_1_min + time_constant × slope
// A 6-minute constant fits 2 real wear sessions (03/11 21:46 and 04/11 08:40, ble_logs seg 9 and 11):
// after 1 minute the error is about ±0.5 °C; without prediction it reads about 2 °C low.
constexpr uint32_t FIRST_ESTIMATE_MS = 60000;
constexpr float WARMUP_TIME_CONSTANT_MIN = 6.0f;
constexpr float MAX_WARMUP_CORRECTION_C = 2.5f;

// Offset (oral - wrist) when uncalibrated, measured on 2026-11-03
constexpr float DEFAULT_OFFSET_C = 2.2f;

// Plausible offset range for calibration
constexpr float MIN_OFFSET_C = 0.0f;
constexpr float MAX_OFFSET_C = 8.0f;

}  // namespace TemperatureThresholds

enum class BodyTemperatureState : uint8_t {
    Unavailable,  // Cannot read the MAX30205
    NotWorn,      // Skin too cold: not worn or worn loosely
    Measuring,    // Just put on, less than 1 minute of data: no value yet
    Stabilizing,  // Not at equilibrium yet: provisional value (compensated for skin still warming)
    Stable        // At equilibrium: stable value, usable for calibration
};

inline const char* bodyTemperatureStateName(BodyTemperatureState state) {
    switch (state) {
        case BodyTemperatureState::Unavailable:
            return "unavailable";

        case BodyTemperatureState::NotWorn:
            return "not_worn";

        case BodyTemperatureState::Measuring:
            return "measuring";

        case BodyTemperatureState::Stabilizing:
            return "stabilizing";

        case BodyTemperatureState::Stable:
            return "stable";
    }

    return "unknown";
}

struct BodyTemperature {
    BodyTemperatureState state = BodyTemperatureState::Unavailable;

    float skinC = NAN;   // Latest skin temperature
    float bodyC = NAN;   // Valid when Stabilizing (provisional) or Stable

    float offsetC = TemperatureThresholds::DEFAULT_OFFSET_C;
    bool calibrated = false;  // Offset has been calibrated (not the default value)

    bool stable() const { return state == BodyTemperatureState::Stable; }

    // Has a value to display/send/log; provisional values are marked with the TEMP_UNSTABLE flag
    bool hasEstimate() const {
        return (state == BodyTemperatureState::Stabilizing || state == BodyTemperatureState::Stable) &&
               !isnan(bodyC);
    }
};

// Temperature flags shared by the live packet and the CSV log
inline uint8_t temperatureFlags(bool skinValid, const BodyTemperature& body) {
    uint8_t flags = 0;

    if (!skinValid) {
        flags |= LogFlags::TEMP_INVALID;
    }

    if (!body.stable()) {
        flags |= LogFlags::TEMP_UNSTABLE;
    }

    if (body.state == BodyTemperatureState::NotWorn) {
        flags |= LogFlags::LOOSE;
    }

    if (!body.calibrated) {
        flags |= LogFlags::TEMP_UNCALIBRATED;
    }

    return flags;
}
