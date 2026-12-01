#pragma once

#include <math.h>
#include <stdint.h>

// Latest readings from the sensors.
// Each provider only writes its own part of the data.
struct HealthReading {
    // MAX30205
    float temperatureC = NAN;
    bool temperatureValid = false;

    // SEN-15219
    uint16_t heartRate = 0;
    uint16_t spo2 = 0;
    uint8_t confidence = 0;
    uint8_t fingerStatus = 0;
    bool bioValid = false;
};

// ======================================================
// SEN sample evaluation — shared rule for the screen, live packet and CSV log
// ======================================================

namespace SampleThresholds {

// MAX32664 confidence (MODE_ONE) is the heart-rate confidence
constexpr uint8_t MIN_CONFIDENCE = 50;

}  // namespace SampleThresholds

struct BioSampleQuality {
    bool fingerDetected = false;  // SEN read and finger detected (status 3)
    bool heartRateValid = false;  // Finger present, hr > 0, confidence meets the threshold
    bool spo2Valid = false;       // Valid heart rate and 0 < spo2 <= 100
};

inline BioSampleQuality evaluateBioSample(const HealthReading& reading) {
    BioSampleQuality quality;

    quality.fingerDetected = reading.bioValid && reading.fingerStatus == 3;

    quality.heartRateValid =
        quality.fingerDetected &&
        reading.heartRate > 0 &&
        reading.confidence >= SampleThresholds::MIN_CONFIDENCE;

    // SpO2 is computed from the same signal as heart rate, and the MAX32664 returns 0 until it has a result
    quality.spo2Valid =
        quality.heartRateValid &&
        reading.spo2 > 0 &&
        reading.spo2 <= 100;

    return quality;
}
