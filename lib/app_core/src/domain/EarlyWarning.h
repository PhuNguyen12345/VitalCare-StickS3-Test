#pragma once

#include <math.h>
#include <stdint.h>

#include "domain/BodyTemperature.h"
#include "domain/HealthReading.h"

// ======================================================
// Điểm cảnh báo sớm dựa trên NEWS2 (3 chỉ số)
// Nguồn ngưỡng: Royal College of Physicians, National Early Warning Score (NEWS) 2, 2017.
// Thiết bị chỉ đo mạch, SpO2 và nhiệt độ (thiếu nhịp thở, huyết áp, ý thức, oxy hỗ trợ),
// nên điểm tối đa là 9 và luôn <= NEWS2 thật. Không gọi đây là điểm NEWS2.
// Chi tiết: docs/PLAN_POWER_AND_MODES.md, mục 7
// ======================================================

namespace EarlyWarningThresholds {

// Một chỉ số đạt điểm này là "red score": cảnh báo khẩn
constexpr int8_t RED_SCORE = 3;

// Tổng điểm từ mức này trở lên là CRITICAL (ngưỡng then chốt của NEWS2)
constexpr uint8_t CRITICAL_TOTAL = 5;

// Giá trị cực đoan: báo ngay, không chờ xác nhận
constexpr uint8_t EXTREME_SPO2 = 85;          // SpO2 <= 85 %
constexpr uint16_t EXTREME_LOW_HEART_RATE = 35;   // mạch < 35
constexpr uint16_t EXTREME_HIGH_HEART_RATE = 160; // mạch > 160

}  // namespace EarlyWarningThresholds

// Chỉ số không có số hợp lệ thì không tính điểm
constexpr int8_t SCORE_NOT_AVAILABLE = -1;

enum class AlertLevel : uint8_t {
    None,      // Không có chỉ số nào để đánh giá
    Normal,    // Tổng 0
    Warning,   // Tổng 1–4, không có red score
    Critical   // Có red score hoặc tổng >= 5
};

inline const char* alertLevelName(AlertLevel level) {
    switch (level) {
        case AlertLevel::None:
            return "none";

        case AlertLevel::Normal:
            return "normal";

        case AlertLevel::Warning:
            return "warning";

        case AlertLevel::Critical:
            return "critical";
    }

    return "unknown";
}

// Các chỉ số đưa vào tính điểm, kèm cờ có số hợp lệ hay không
struct VitalSigns {
    bool heartRateValid = false;
    uint16_t heartRate = 0;

    bool spo2Valid = false;
    uint8_t spo2 = 0;

    bool temperatureValid = false;
    float bodyC = NAN;
    bool temperatureCalibrated = false;
};

// Mạch và SpO2 theo cùng quy tắc với màn hình, gói live và CSV (evaluateBioSample).
// Nhiệt độ chỉ dùng khi đã cân bằng: số tạm thời có thể lệch ±0.7 °C
inline VitalSigns vitalSignsFrom(const HealthReading& reading, const BodyTemperature& body) {
    VitalSigns vitals;
    BioSampleQuality quality = evaluateBioSample(reading);

    if (quality.heartRateValid) {
        vitals.heartRateValid = true;
        vitals.heartRate = reading.heartRate;
    }

    if (quality.spo2Valid) {
        vitals.spo2Valid = true;
        vitals.spo2 = (uint8_t)reading.spo2;
    }

    if (body.stable() && body.hasEstimate()) {
        vitals.temperatureValid = true;
        vitals.bodyC = body.bodyC;
        vitals.temperatureCalibrated = body.calibrated;
    }

    return vitals;
}

// ======================================================
// Điểm từng chỉ số (bảng NEWS2)
// ======================================================

inline int8_t heartRateScore(uint16_t heartRate) {
    if (heartRate <= 40) {
        return 3;
    }

    if (heartRate <= 50) {
        return 1;
    }

    if (heartRate <= 90) {
        return 0;
    }

    if (heartRate <= 110) {
        return 1;
    }

    if (heartRate <= 130) {
        return 2;
    }

    return 3;
}

// SpO2 Scale 1
inline int8_t spo2Score(uint8_t spo2) {
    if (spo2 <= 91) {
        return 3;
    }

    if (spo2 <= 93) {
        return 2;
    }

    if (spo2 <= 95) {
        return 1;
    }

    return 0;
}

// NEWS2 dùng nhiệt độ làm tròn 0.1 °C
inline int8_t temperatureScore(float bodyC) {
    const int32_t tenths = (int32_t)lroundf(bodyC * 10.0f);

    if (tenths <= 350) {
        return 3;
    }

    if (tenths <= 360) {
        return 1;
    }

    if (tenths <= 380) {
        return 0;
    }

    if (tenths <= 390) {
        return 1;
    }

    return 2;
}

// ======================================================
// Tổng điểm và mức cảnh báo
// ======================================================

struct EarlyWarningScore {
    int8_t heartRate = SCORE_NOT_AVAILABLE;
    int8_t spo2 = SCORE_NOT_AVAILABLE;
    int8_t temperature = SCORE_NOT_AVAILABLE;

    uint8_t total = 0;
    bool redScore = false;  // Có một chỉ số đạt 3 điểm
    AlertLevel level = AlertLevel::None;

    // CRITICAL vẫn đúng khi bỏ nhiệt độ ra (do mạch hoặc SpO2)
    bool criticalWithoutTemperature = false;

    // Có giá trị cực đoan: báo ngay, không chờ xác nhận
    bool extreme = false;
};

inline EarlyWarningScore scoreEarlyWarning(const VitalSigns& vitals) {
    using namespace EarlyWarningThresholds;

    EarlyWarningScore score;
    bool anyAvailable = false;
    uint8_t totalWithoutTemperature = 0;
    bool redWithoutTemperature = false;

    if (vitals.heartRateValid) {
        anyAvailable = true;
        score.heartRate = heartRateScore(vitals.heartRate);
        totalWithoutTemperature += score.heartRate;
        redWithoutTemperature |= score.heartRate >= RED_SCORE;

        score.extreme |=
            vitals.heartRate < EXTREME_LOW_HEART_RATE ||
            vitals.heartRate > EXTREME_HIGH_HEART_RATE;
    }

    if (vitals.spo2Valid) {
        anyAvailable = true;
        score.spo2 = spo2Score(vitals.spo2);
        totalWithoutTemperature += score.spo2;
        redWithoutTemperature |= score.spo2 >= RED_SCORE;

        score.extreme |= vitals.spo2 <= EXTREME_SPO2;
    }

    score.total = totalWithoutTemperature;
    score.redScore = redWithoutTemperature;

    if (vitals.temperatureValid) {
        anyAvailable = true;
        score.temperature = temperatureScore(vitals.bodyC);
        score.total += score.temperature;
        score.redScore |= score.temperature >= RED_SCORE;
    }

    score.criticalWithoutTemperature =
        redWithoutTemperature ||
        totalWithoutTemperature >= CRITICAL_TOTAL;

    if (!anyAvailable) {
        score.level = AlertLevel::None;
    } else if (score.redScore || score.total >= CRITICAL_TOTAL) {
        score.level = AlertLevel::Critical;
    } else if (score.total > 0) {
        score.level = AlertLevel::Warning;
    } else {
        score.level = AlertLevel::Normal;
    }

    return score;
}
