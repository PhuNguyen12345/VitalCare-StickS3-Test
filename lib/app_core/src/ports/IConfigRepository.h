#pragma once

#include <stdint.h>

// Persistent configuration (NVS)
class IConfigRepository {
public:
    virtual ~IConfigRepository() = default;

    virtual bool begin() = 0;

    // Time zone in minutes from UTC (Vietnam: +420)
    virtual int16_t tzMinutes(int16_t defaultValue) = 0;
    virtual void setTzMinutes(int16_t minutes) = 0;

    // Body temperature offset (°C × 100); false if not calibrated
    virtual bool tempOffsetX100(int16_t& out) = 0;
    virtual void setTempOffsetX100(int16_t value) = 0;
    virtual void clearTempOffset() = 0;
};
