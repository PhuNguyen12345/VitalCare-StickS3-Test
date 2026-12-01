#pragma once

#include "domain/TimeInfo.h"

class ITimeProvider {
public:
    virtual ~ITimeProvider() = default;

    virtual bool begin() = 0;
    virtual bool read(TimeInfo& out) = 0;

    // Writes the date and time (UTC) to the clock
    virtual bool write(const TimeInfo& time) = 0;
};
