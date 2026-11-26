#pragma once

#include <stdint.h>

// Mẫu âm báo động
enum class AlarmPattern : uint8_t {
    None,
    HighPriority  // CRITICAL: nhóm xung 3–2–3–2 theo tinh thần IEC 60601-1-8
};

// Còi báo động. Cài đặt không được chặn vòng loop
class IAlarmOutput {
public:
    virtual ~IAlarmOutput() = default;

    virtual void setPattern(AlarmPattern pattern) = 0;

    // Gọi mỗi vòng loop để phát mẫu âm theo thời gian
    virtual void update(uint32_t nowMs) = 0;
};
