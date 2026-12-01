#pragma once

#include <stddef.h>
#include <stdint.h>

#include "domain/BodyTemperature.h"
#include "domain/HealthReading.h"
#include "ports/IConfigRepository.h"

// Estimates body temperature = skin temperature + offset (see TemperatureThresholds):
// - after 1 minute of wear: provisional value, skin temperature predicted to equilibrium
// - at equilibrium: 1-minute skin average, usable for calibration
class BodyTemperatureEstimator {
public:
    // config may be nullptr (used in tests): the offset is not persisted
    explicit BodyTemperatureEstimator(IConfigRepository* config);

    // Loads the calibrated offset (if any)
    void begin(uint32_t nowMs);
    void update(uint32_t nowMs, const HealthReading& reading);

    const BodyTemperature& current() const { return current_; }

    // Calibrates against a reference temperature (oral thermometer).
    // Only succeeds at thermal equilibrium and with a plausible offset.
    bool calibrate(float referenceC);

    bool setOffset(float offsetC);
    void resetOffset();

private:
    struct Sample {
        uint32_t ms;
        float skinC;
    };

    static constexpr size_t MAX_SAMPLES = 32;

    void addSample(uint32_t nowMs, float skinC);
    void evaluate();

    // Slope (°C/min) by linear regression over the samples from position first to the end
    float slopeFrom(size_t first) const;
    void resetWindow();

    IConfigRepository* config_;
    BodyTemperature current_;

    Sample samples_[MAX_SAMPLES];
    size_t sampleCount_ = 0;

    uint32_t lastSampleMs_ = 0;
    bool sampledOnce_ = false;

    // 1-minute skin average (used for both estimation and calibration)
    float skinAverageC_ = NAN;

    // Skin temperature used to compute body temperature (predicted if not at equilibrium)
    float skinEstimateC_ = NAN;
};
