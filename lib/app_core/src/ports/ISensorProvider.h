#pragma once

#include "domain/DeviceStatus.h"
#include "domain/HealthReading.h"

class ISensorProvider {
public:
    virtual ~ISensorProvider() = default;

    virtual bool begin() = 0;

    // Only writes this sensor's part of the data
    virtual bool read(HealthReading& out) = 0;

    // Writes this sensor's state into DeviceStatus
    virtual void reportStatus(DeviceStatus& status) const = 0;
};
