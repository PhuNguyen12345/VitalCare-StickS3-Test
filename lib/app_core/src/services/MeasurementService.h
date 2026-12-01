#pragma once

#include <stddef.h>
#include <stdint.h>

#include "domain/DeviceStatus.h"
#include "domain/HealthReading.h"
#include "ports/ISensorProvider.h"

// Reads each sensor on its own period and keeps the latest readings
class MeasurementService {
public:
    static constexpr size_t MAX_SOURCES = 4;

    // Back off the read period after consecutive sensor failures: each failed read waits for the I2C timeout,
    // so frequent reads would slow the whole loop (buttons, display)
    static constexpr uint8_t FAILURES_BEFORE_BACKOFF = 3;
    static constexpr uint32_t RETRY_INTERVAL_MS = 10000;

    bool addSource(ISensorProvider& provider, uint32_t intervalMs);

    // Initializes sensors in the order they were added, then does a first read
    void begin(uint32_t nowMs);
    void update(uint32_t nowMs);

    // Current read period of source number index (for tests)
    uint32_t currentIntervalMs(size_t index) const;

    const HealthReading& reading() const { return reading_; }
    const DeviceStatus& status() const { return status_; }

private:
    struct Source {
        ISensorProvider* provider = nullptr;
        uint32_t intervalMs = 0;
        uint32_t lastReadMs = 0;
        uint8_t failures = 0;
        bool ready = false;
    };

    static uint32_t intervalFor(const Source& source);

    void readSource(Source& source, uint32_t nowMs);

    Source sources_[MAX_SOURCES];
    size_t sourceCount_ = 0;

    HealthReading reading_;
    DeviceStatus status_;
};
