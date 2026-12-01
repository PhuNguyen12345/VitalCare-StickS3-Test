#pragma once

#include <stdint.h>

struct DeviceStatus {
    // Battery unreadable. Same value as the `battery` byte in the BLE status packet
    static constexpr uint8_t BATTERY_UNKNOWN = 0xFF;

    bool senInitialized = false;
    bool maxOk = false;
    bool rtcOk = false;

    uint8_t batteryLevel = BATTERY_UNKNOWN;
    bool charging = false;

    // BLE and storage
    bool bleConnected = false;
    bool syncing = false;
    uint16_t pendingSegments = 0;

    // CRITICAL alarm active: sets the ALERT flag in the live packet
    bool alertActive = false;
};
