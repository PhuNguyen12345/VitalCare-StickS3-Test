#pragma once

#include <M5Unified.h>

#include "ports/IAlarmOutput.h"

// Còi báo động bằng loa có sẵn của M5StickS3 (codec ES8311 + ampli, I2S G14/G15/G17/G18).
// M5.Speaker phát âm trong task riêng nên không chặn vòng loop.
// Chỉ bật loa khi đang báo động để không tốn pin cho ampli lúc rảnh
class StickS3Alarm : public IAlarmOutput {
public:
    // volume: 0..255. M5Stack khuyến cáo dưới 75% khi chạy pin, quá mức có thể làm thiết bị tự khởi động lại
    StickS3Alarm(uint8_t batteryVolume, uint8_t usbVolume);

    void setPattern(AlarmPattern pattern) override;
    void update(uint32_t nowMs) override;

    // Gọi khi đọc trạng thái sạc: cắm USB thì được to hơn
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
