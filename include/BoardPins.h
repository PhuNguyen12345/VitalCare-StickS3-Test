#pragma once

#include <stdint.h>

// ======================================================
// I2C pins and addresses of the M5StickS3 + peripherals
// ======================================================

namespace BoardPins {

// RTC HYM8563 — Grove
constexpr uint8_t RTC_SDA = 9;
constexpr uint8_t RTC_SCL = 10;
constexpr uint8_t RTC_ADDRESS = 0x51;

// Hat2 bus shared by the MAX30205 and SEN-15219
constexpr uint8_t HAT_SDA = 7;
constexpr uint8_t HAT_SCL = 6;

// MAX30205
constexpr uint8_t MAX_ADDRESS = 0x48;

// SEN-15219 (MAX32664)
constexpr uint8_t SEN_ADDRESS = 0x55;
constexpr uint8_t SEN_MFIO = 8;
constexpr uint8_t SEN_RESET = 1;

}  // namespace BoardPins
