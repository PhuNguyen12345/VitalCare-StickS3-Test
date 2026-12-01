#pragma once

#include <math.h>
#include <stdint.h>

#include "domain/BodyTemperature.h"
#include "domain/HealthReading.h"

// ======================================================
// Early warning score based on NEWS2 (3 vital signs)
// Threshold source: Royal College of Physicians, National Early Warning Score (NEWS) 2, 2017.
// The device only measures pulse, SpO2 and temperature (no respiration rate, blood pressure, consciousness, supplemental oxygen),
// so the maximum score is 9 and always <= the real NEWS2. Do not call this a NEWS2 score.
// Details: docs/PLAN_POWER_AND_MODES.md, section 7
// ======================================================

namespace EarlyWarningThresholds {

// A single parameter reaching this score is a "red score": urgent alert
constexpr int8_t RED_SCORE = 3;

// A total score at or above this level is CRITICAL (key NEWS2 threshold)
constexpr uint8_t CRITICAL_TOTAL = 5;

// Extreme values: alert immediately, no confirmation delay
constexpr uint8_t EXTREME_SPO2 = 85;          // SpO2 <= 85 %
constexpr uint16_t EXTREME_LOW_HEART_RATE = 35;   // pulse < 35
constexpr uint16_t EXTREME_HIGH_HEART_RATE = 160; // pulse > 160

}  // namespace EarlyWarningThresholds

// Parameters without a valid value are not scored
constexpr int8_t SCORE_NOT_AVAILABLE = -1;

enum class AlertLevel : uint8_t {
    None,      // No parameter available to evaluate
    Normal,    // Total 0
    Warning,   // Total 1–4, no red score
    Critical   // Red score or total >= 5
};

inline const char* alertLevelName(AlertLevel level) {
    switch (level) {
        case AlertLevel::None:
            return "none";

        case AlertLevel::Normal:
            return "normal";

        case AlertLevel::Warning:
            return "warning";

        case AlertLevel::Critical:
            return "critical";
    }

    return "unknown";
}

// Parameters used for scoring, each with a valid-value flag
struct VitalSigns {
    bool heartRateValid = false;
    uint16_t heartRate = 0;

    bool spo2Valid = false;
    uint8_t spo2 = 0;

    bool temperatureValid = false;
    float bodyC = NAN;
    bool temperatureCalibrated = false;
};

// Pulse and SpO2 follow the same rule as the screen, live packet and CSV (evaluateBioSample).
// Temperature is only used at equilibrium: provisional values may be off by ±0.7 °C
inline VitalSigns vitalSignsFrom(const HealthReading& reading, const BodyTemperature& body) {
    VitalSigns vitals;
    BioSampleQuality quality = evaluateBioSample(reading);

    if (quality.heartRateValid) {
        vitals.heartRateValid = true;
        vitals.heartRate = reading.heartRate;
    }

    if (quality.spo2Valid) {
        vitals.spo2Valid = true;
        vitals.spo2 = (uint8_t)reading.spo2;
    }

    if (body.stable() && body.hasEstimate()) {
        vitals.temperatureValid = true;
        vitals.bodyC = body.bodyC;
        vitals.temperatureCalibrated = body.calibrated;
    }

    return vitals;
}

// ======================================================
// Per-parameter score (NEWS2 table)
// ======================================================

inline int8_t heartRateScore(uint16_t heartRate) {
    if (heartRate <= 40) {
        return 3;
    }

    if (heartRate <= 50) {
        return 1;
    }

    if (heartRate <= 90) {
        return 0;
    }

    if (heartRate <= 110) {
        return 1;
    }

    if (heartRate <= 130) {
        return 2;
    }

    return 3;
}

// SpO2 Scale 1
inline int8_t spo2Score(uint8_t spo2) {
    if (spo2 <= 91) {
        return 3;
    }

    if (spo2 <= 93) {
        return 2;
    }

    if (spo2 <= 95) {
        return 1;
    }

    return 0;
}

// NEWS2 uses temperature rounded to 0.1 °C
inline int8_t temperatureScore(float bodyC) {
    const int32_t tenths = (int32_t)lroundf(bodyC * 10.0f);

    if (tenths <= 350) {
        return 3;
    }

    if (tenths <= 360) {
        return 1;
    }

    if (tenths <= 380) {
        return 0;
    }

    if (tenths <= 390) {
        return 1;
    }

    return 2;
}

// ======================================================
// Total score and alert level
// ======================================================

struct EarlyWarningScore {
    int8_t heartRate = SCORE_NOT_AVAILABLE;
    int8_t spo2 = SCORE_NOT_AVAILABLE;
    int8_t temperature = SCORE_NOT_AVAILABLE;

    uint8_t total = 0;
    bool redScore = false;  // One parameter scores 3 points
    AlertLevel level = AlertLevel::None;

    // Still CRITICAL with temperature excluded (caused by pulse or SpO2)
    bool criticalWithoutTemperature = false;

    // Has an extreme value: alert immediately, no confirmation delay
    bool extreme = false;
};

inline EarlyWarningScore scoreEarlyWarning(const VitalSigns& vitals) {
    using namespace EarlyWarningThresholds;

    EarlyWarningScore score;
    bool anyAvailable = false;
    uint8_t totalWithoutTemperature = 0;
    bool redWithoutTemperature = false;

    if (vitals.heartRateValid) {
        anyAvailable = true;
        score.heartRate = heartRateScore(vitals.heartRate);
        totalWithoutTemperature += score.heartRate;
        redWithoutTemperature |= score.heartRate >= RED_SCORE;

        score.extreme |=
            vitals.heartRate < EXTREME_LOW_HEART_RATE ||
            vitals.heartRate > EXTREME_HIGH_HEART_RATE;
    }

    if (vitals.spo2Valid) {
        anyAvailable = true;
        score.spo2 = spo2Score(vitals.spo2);
        totalWithoutTemperature += score.spo2;
        redWithoutTemperature |= score.spo2 >= RED_SCORE;

        score.extreme |= vitals.spo2 <= EXTREME_SPO2;
    }

    score.total = totalWithoutTemperature;
    score.redScore = redWithoutTemperature;

    if (vitals.temperatureValid) {
        anyAvailable = true;
        score.temperature = temperatureScore(vitals.bodyC);
        score.total += score.temperature;
        score.redScore |= score.temperature >= RED_SCORE;
    }

    score.criticalWithoutTemperature =
        redWithoutTemperature ||
        totalWithoutTemperature >= CRITICAL_TOTAL;

    if (!anyAvailable) {
        score.level = AlertLevel::None;
    } else if (score.redScore || score.total >= CRITICAL_TOTAL) {
        score.level = AlertLevel::Critical;
    } else if (score.total > 0) {
        score.level = AlertLevel::Warning;
    } else {
        score.level = AlertLevel::Normal;
    }

    return score;
}
