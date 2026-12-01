#pragma once

#include <stdint.h>

#include "domain/BodyTemperature.h"
#include "domain/HealthReading.h"
#include "domain/MeasurementLog.h"
#include "ports/ILogRepository.h"

// Samples every sampleIntervalMs, writes one averaged record every windowMs
class LogService {
public:
    LogService(ILogRepository& repository, uint32_t sampleIntervalMs, uint32_t windowMs);

    void begin(uint32_t nowMs);

    // body: estimated body temperature at update time.
    // epochUtc = 0 if the time could not be read; timeReliable = time has been set.
    // alertActive: device is in a CRITICAL alarm (sets the ALERT flag on this window's record)
    void update(
        uint32_t nowMs,
        const HealthReading& reading,
        const BodyTemperature& body,
        uint32_t epochUtc,
        bool timeReliable,
        bool alertActive = false
    );

    uint32_t recordsWritten() const { return recordsWritten_; }

private:
    void addSample(const HealthReading& reading);
    void writeRecord(uint32_t nowMs, const BodyTemperature& body, uint32_t epochUtc, bool timeReliable);
    void resetWindow();

    ILogRepository& repository_;
    uint32_t sampleIntervalMs_;
    uint32_t windowMs_;

    uint32_t lastSampleMs_ = 0;
    uint32_t windowStartMs_ = 0;
    uint32_t recordsWritten_ = 0;

    float temperatureSum_ = 0;
    uint16_t temperatureCount_ = 0;

    // Heart rate and SpO2 are averaged separately (see evaluateBioSample)
    uint32_t heartRateSum_ = 0;
    uint32_t confidenceSum_ = 0;
    uint16_t heartRateCount_ = 0;

    uint32_t spo2Sum_ = 0;
    uint16_t spo2Count_ = 0;

    // Whether a CRITICAL alarm was active at any point in the window
    bool alertInWindow_ = false;
};
