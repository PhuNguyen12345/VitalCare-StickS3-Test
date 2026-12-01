#pragma once

#include "board/I2cBusManager.h"
#include "ports/ITimeProvider.h"

// HYM8563 RTC on the Grove port, stores UTC
class RtcTimeProvider : public ITimeProvider {
public:
    RtcTimeProvider(I2cBusManager& bus, uint8_t sda, uint8_t scl, uint8_t address);

    bool begin() override { return true; }
    bool read(TimeInfo& out) override;
    bool write(const TimeInfo& time) override;

private:
    // Times before this year are treated as not set
    static constexpr uint16_t MIN_RELIABLE_YEAR = 2024;

    I2cBusManager& bus_;
    uint8_t sda_;
    uint8_t scl_;
    uint8_t address_;
};
