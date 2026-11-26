#include "alert/StickS3Alarm.h"

// ======================================================
// Mẫu âm mức cao, theo tinh thần IEC 60601-1-8:
// 10 xung theo nhóm 3–2–3–2, mỗi xung 150 ms, cách nhau 100 ms, nghỉ 3 s rồi lặp lại.
// Tần số 2.7 kHz, sóng vuông: xem chú thích bên dưới.
// Xung ngắn giữ dòng trung bình thấp khi chạy pin
// ======================================================

namespace {

// Loa của StickS3 rất nhỏ: phát hiệu quả nhất quanh 2–4 kHz (cũng là vùng tai nhạy nhất).
// IEC 60601-1-8 khuyến nghị tần số cơ bản 150–1000 Hz, nhưng ở 880 Hz loa này nghe rất nhỏ,
// nên ưu tiên nghe được rõ. Đổi tần số không làm tăng dòng như tăng âm lượng
constexpr float PULSE_FREQUENCY_HZ = 2700.0f;
constexpr uint32_t PULSE_MS = 150;

// Một chu kỳ sóng vuông (8-bit, 128 là điểm giữa như bảng sin mặc định của M5Unified).
// Cùng biên độ, sóng vuông có năng lượng gấp đôi sóng sin nên nghe to hơn
constexpr uint8_t SQUARE_WAVE[16] = {
    255, 255, 255, 255, 255, 255, 255, 255,
    1, 1, 1, 1, 1, 1, 1, 1
};

// Thời điểm bắt đầu mỗi xung trong một chu kỳ (ms)
constexpr uint32_t PULSE_STARTS[] = {
    0, 250, 500,          // 3 xung
    850, 1100,            // 2 xung
    2100, 2350, 2600,     // 3 xung
    2950, 3200            // 2 xung
};

constexpr uint8_t PULSE_COUNT = sizeof(PULSE_STARTS) / sizeof(PULSE_STARTS[0]);

// Xung cuối kết thúc ở 3350 ms, nghỉ 3 s
constexpr uint32_t CYCLE_MS = 6350;

}  // namespace

StickS3Alarm::StickS3Alarm(uint8_t batteryVolume, uint8_t usbVolume)
    : batteryVolume_(batteryVolume), usbVolume_(usbVolume) {}

void StickS3Alarm::setPattern(AlarmPattern pattern) {
    if (pattern == pattern_) {
        return;
    }

    pattern_ = pattern;

    if (pattern_ == AlarmPattern::None) {
        stop();
    }
}

void StickS3Alarm::update(uint32_t nowMs) {
    if (pattern_ == AlarmPattern::None) {
        return;
    }

    if (!playing_) {
        start(nowMs);
    }

    uint32_t elapsed = nowMs - cycleStartMs_;

    // Hết chu kỳ: bắt đầu chu kỳ mới
    if (elapsed >= CYCLE_MS) {
        cycleStartMs_ += (elapsed / CYCLE_MS) * CYCLE_MS;
        elapsed = nowMs - cycleStartMs_;
        nextPulse_ = 0;
    }

    // Loop chạy mỗi khoảng 10 ms; chỉ phát xung tới hạn gần nhất, không dồn xung bị trễ
    if (nextPulse_ < PULSE_COUNT && elapsed >= PULSE_STARTS[nextPulse_]) {
        while (nextPulse_ + 1 < PULSE_COUNT && elapsed >= PULSE_STARTS[nextPulse_ + 1]) {
            nextPulse_++;
        }

        if (elapsed < PULSE_STARTS[nextPulse_] + PULSE_MS) {
            M5.Speaker.setVolume(volume());
            M5.Speaker.tone(
                PULSE_FREQUENCY_HZ,
                PULSE_MS,
                -1,
                true,
                SQUARE_WAVE,
                sizeof(SQUARE_WAVE)
            );
        }

        nextPulse_++;
    }
}

void StickS3Alarm::setOnUsbPower(bool onUsb) {
    onUsb_ = onUsb;
}

void StickS3Alarm::start(uint32_t nowMs) {
    if (!M5.Speaker.isRunning()) {
        M5.Speaker.begin();
    }

    M5.Speaker.setVolume(volume());

    playing_ = true;
    cycleStartMs_ = nowMs;
    nextPulse_ = 0;
}

void StickS3Alarm::stop() {
    if (!playing_) {
        return;
    }

    M5.Speaker.stop();
    M5.Speaker.end();
    playing_ = false;
}

uint8_t StickS3Alarm::volume() const {
    return onUsb_ ? usbVolume_ : batteryVolume_;
}
