#pragma once

#include <stdint.h>

#include "domain/EarlyWarning.h"

// ======================================================
// Thời gian của bộ lọc cảnh báo (docs/PLAN_POWER_AND_MODES.md, mục 7)
// ======================================================

namespace AlertTiming {

// CRITICAL phải kéo dài liên tục bao lâu mới báo động (lọc nhiễu, cổ tay lỏng)
constexpr uint32_t CONFIRM_MS = 8000;

// CRITICAL chỉ do nhiệt độ mà độ lệch chưa hiệu chuẩn: chờ lâu hơn
constexpr uint32_t UNCALIBRATED_TEMPERATURE_CONFIRM_MS = 300000;

// Số đo hợp lệ không còn CRITICAL trong bao lâu thì thoát báo động
constexpr uint32_t CLEAR_MS = 15000;

// Giữ nút: tạm dừng còi bao lâu
constexpr uint32_t SILENCE_MS = 120000;

}  // namespace AlertTiming

// Trạng thái cảnh báo cho màn hình, còi, gói live và CSV
struct AlertStatus {
    // Mức đã lọc. Đang chờ xác nhận CRITICAL thì hiển thị WARNING
    AlertLevel level = AlertLevel::None;

    // Chỉ số đầu vào và điểm của lần update gần nhất (chưa lọc)
    VitalSigns vitals;
    EarlyWarningScore score;

    // Điểm và chỉ số của lần gần nhất số đo ở mức CRITICAL (để hiển thị khi mất tín hiệu)
    EarlyWarningScore alarmScore;
    VitalSigns alarmVitals;

    bool soundOn = false;
    bool silenced = false;
    uint32_t silenceRemainingMs = 0;

    // Đang CRITICAL nhưng không còn số đo của chỉ số gây cảnh báo: cần đo lại
    bool signalLost = false;

    // Nhiệt độ góp phần gây cảnh báo nhưng độ lệch chưa hiệu chuẩn
    bool temperatureUncalibrated = false;

    bool critical() const { return level == AlertLevel::Critical; }
};

// Lọc điểm cảnh báo theo thời gian, quản lý tạm tắt còi.
// Logic thuần, không phụ thuộc phần cứng: còi do IAlarmOutput đảm nhận
class AlertService {
public:
    using LogFn = void (*)(const char* message);

    void setLogger(LogFn logger) { logger_ = logger; }

    void update(uint32_t nowMs, const VitalSigns& vitals);

    // Giữ nút: tạm dừng còi. Trả về true nếu đang có báo động để xác nhận
    bool acknowledge(uint32_t nowMs);

    const AlertStatus& status() const { return status_; }

private:
    void updateNormal(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score);
    void updateCritical(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score);
    void raise(const VitalSigns& vitals, const EarlyWarningScore& score);
    void rememberAlarm(const VitalSigns& vitals, const EarlyWarningScore& score);
    bool alarmVitalsMissing(const VitalSigns& vitals) const;
    void log(const char* message) const;

    AlertStatus status_;
    LogFn logger_ = nullptr;

    bool pending_ = false;
    uint32_t pendingSinceMs_ = 0;

    bool clearing_ = false;
    uint32_t clearingSinceMs_ = 0;

    uint32_t silencedAtMs_ = 0;
    uint8_t scoreAtSilence_ = 0;
};
