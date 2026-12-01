#pragma once

#include <stdint.h>

// Alarm sound pattern
enum class AlarmPattern : uint8_t {
    None,
    HighPriority  // CRITICAL: 3–2–3–2 pulse bursts in the spirit of IEC 60601-1-8
};

// Alarm sounder. Implementations must not block the loop
class IAlarmOutput {
public:
    virtual ~IAlarmOutput() = default;

    virtual void setPattern(AlarmPattern pattern) = 0;

    // Called every loop iteration to play the pattern over time
    virtual void update(uint32_t nowMs) = 0;
};
