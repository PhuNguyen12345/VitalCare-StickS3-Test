#pragma once

#include <M5Unified.h>

#include "domain/DeviceStatus.h"
#include "ports/IInputSource.h"

// Initializes the M5StickS3 hardware and reads the physical buttons
class StickS3Board : public IInputSource {
public:
    void begin(uint32_t serialBaud, uint8_t rotation, uint8_t brightness, uint32_t holdThresholdMs);

    // Called every loop iteration: updates button state
    void update();

    bool poll(AppEvent& out) override;

    M5GFX& display() { return M5.Display; }

    // 0..100 (%), DeviceStatus::BATTERY_UNKNOWN if unreadable.
    // Linear conversion from voltage, so only an estimate
    uint8_t batteryLevel();

    bool isCharging();

    // Reason for the last boot (esp_reset_reason), to diagnose unexpected resets
    static const char* resetReason();

private:
    void push(AppEvent event);

    static constexpr uint8_t QUEUE_SIZE = 4;

    AppEvent queue_[QUEUE_SIZE];
    uint8_t queueCount_ = 0;
};
