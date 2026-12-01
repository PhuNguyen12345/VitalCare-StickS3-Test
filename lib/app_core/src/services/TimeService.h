#pragma once

#include <stdint.h>

#include "domain/TimeInfo.h"
#include "ports/IConfigRepository.h"
#include "ports/ITimeProvider.h"

// The RTC stores UTC; the UI shows local time (UTC + time zone)
class TimeService {
public:
    // config may be nullptr (used in tests)
    TimeService(
        ITimeProvider& provider,
        IConfigRepository* config,
        uint32_t intervalMs,
        int16_t defaultTzMinutes
    );

    void begin(uint32_t nowMs);
    void update(uint32_t nowMs);

    // UTC time read from the RTC
    const TimeInfo& time() const { return time_; }

    // Local time for display
    TimeInfo localTime() const;

    // 0 if the RTC has not been read
    uint32_t epochUtc() const;

    int16_t tzMinutes() const { return tzMinutes_; }

    // Sets the time (from the phone): writes the RTC, saves the time zone, reads back
    bool setTime(uint32_t epochUtc, int16_t tzMinutes);

private:
    ITimeProvider& provider_;
    IConfigRepository* config_;
    uint32_t intervalMs_;
    int16_t tzMinutes_;
    uint32_t lastReadMs_ = 0;
    TimeInfo time_;
};
