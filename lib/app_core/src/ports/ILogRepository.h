#pragma once

#include <stddef.h>
#include <stdint.h>

#include "domain/MeasurementLog.h"

struct LogStats {
    uint16_t segmentCount = 0;  // Including the segment being written
    uint32_t totalBytes = 0;
    uint32_t freeBytes = 0;
    bool overflow = false;      // Had to delete old unsynced data because storage was full
};

// Stores records in segments (files). Segment ids increase;
// the segment being written is the newest, older segments are closed.
class ILogRepository {
public:
    virtual ~ILogRepository() = default;

    virtual bool begin() = 0;
    virtual bool append(const LogRecord& record) = 0;

    // Closes the segment being written; the next record goes into a new segment
    virtual bool rotate() = 0;

    // Oldest closed segment (never returns the segment being written)
    virtual bool oldestSegment(uint16_t& id, uint32_t& size) = 0;

    // Returns the number of bytes read
    virtual size_t readSegment(uint16_t id, uint32_t offset, uint8_t* buffer, size_t length) = 0;

    virtual bool deleteSegment(uint16_t id) = 0;
    virtual bool clear() = 0;

    virtual LogStats stats() const = 0;
};
