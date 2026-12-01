#pragma once

#include <M5Unified.h>

#include "ports/IAlarmOutput.h"

// Alarm using the M5StickS3 built-in speaker (ES8311 codec + amplifier, I2S G14/G15/G17/G18).
// M5.Speaker plays in its own task so it does not block the loop.
// The speaker is only enabled while alarming, to save battery on the amplifier when idle
class StickS3Alarm : public IAlarmOutput {
public:
    // volume: 0..255. M5Stack recommends below 75% on battery; too loud may cause the device to reboot
    StickS3Alarm(uint8_t batteryVolume, uint8_t usbVolume);

    void setPattern(AlarmPattern pattern) override;
    void update(uint32_t nowMs) override;

    // Called when reading the charging state: louder is allowed on USB power
    void setOnUsbPower(bool onUsb);

private:
    void start(uint32_t nowMs);
    void stop();
    uint8_t volume() const;

    uint8_t batteryVolume_;
    uint8_t usbVolume_;
    bool onUsb_ = false;

    AlarmPattern pattern_ = AlarmPattern::None;
    bool playing_ = false;
    uint32_t cycleStartMs_ = 0;
    uint8_t nextPulse_ = 0;
};
