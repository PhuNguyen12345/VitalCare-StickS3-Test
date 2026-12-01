#pragma once

#include <stdint.h>

// ======================================================
// General application configuration
// ======================================================

namespace AppConfig {

constexpr uint32_t SERIAL_BAUD = 115200;

// I2C
constexpr uint32_t I2C_FREQUENCY = 100000;
constexpr uint16_t I2C_TIMEOUT_MS = 100;

// Read / draw periods (ms)
constexpr uint32_t RTC_INTERVAL = 1000;
constexpr uint32_t TEMPERATURE_INTERVAL = 1000;
constexpr uint32_t BIO_INTERVAL = 250;
constexpr uint32_t DISPLAY_INTERVAL = 200;
constexpr uint32_t SERIAL_INTERVAL = 1000;

// LittleFS storage: sample every second, write one averaged record every 10 seconds
constexpr uint32_t LOG_SAMPLE_INTERVAL = 1000;
constexpr uint32_t LOG_WINDOW = 10000;
constexpr uint32_t LOG_SEGMENT_MAX_BYTES = 16 * 1024;
constexpr uint32_t LOG_RESERVE_BYTES = 64 * 1024;

// BLE
constexpr uint32_t BLE_LIVE_INTERVAL = 1000;
constexpr uint32_t BLE_STATUS_INTERVAL = 5000;
constexpr uint32_t BLE_SYNC_ACK_TIMEOUT = 10000;

// Battery
constexpr uint32_t BATTERY_INTERVAL = 5000;

// Default time zone (minutes from UTC): Vietnam UTC+7
constexpr int16_t DEFAULT_TZ_MINUTES = 420;

// Buttons. Hold button A to silence the alarm: long enough to avoid accidental silencing
constexpr uint32_t BUTTON_HOLD_MS = 1500;

// Alarm volume (0..255). M5Stack recommends below 75% on battery:
// too loud may cause the device to reboot in the middle of an alarm
constexpr uint8_t ALARM_VOLUME_BATTERY = 180;  // ~70 %
constexpr uint8_t ALARM_VOLUME_USB = 230;      // ~90 %

// Display 240 x 135 (rotation 1)
constexpr int16_t CANVAS_WIDTH = 240;
constexpr int16_t CANVAS_HEIGHT = 135;
constexpr uint8_t DISPLAY_ROTATION = 1;
constexpr uint8_t DISPLAY_BRIGHTNESS = 100;

}  // namespace AppConfig
