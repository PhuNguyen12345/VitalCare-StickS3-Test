#include <unity.h>

#include "services/AlertService.h"

// Checklist kiểm thử của docs/ALERT_MECHANISM.md (mục 7), áp vào StickS3

// ======================================================
// Tiện ích
// ======================================================

static VitalSigns vitals(int heartRate, int spo2, float bodyC = NAN, bool calibrated = true) {
    VitalSigns value;

    if (heartRate >= 0) {
        value.heartRateValid = true;
        value.heartRate = (uint16_t)heartRate;
    }

    if (spo2 >= 0) {
        value.spo2Valid = true;
        value.spo2 = (uint8_t)spo2;
    }

    if (!isnan(bodyC)) {
        value.temperatureValid = true;
        value.bodyC = bodyC;
        value.temperatureCalibrated = calibrated;
    }

    return value;
}

static const VitalSigns NORMAL = vitals(72, 98, 36.6f);
static const VitalSigns LOW_SPO2 = vitals(72, 90, 36.6f);      // SpO2 3 điểm: CRITICAL
static const VitalSigns VERY_LOW_SPO2 = vitals(72, 84, 36.6f); // Cực đoan: báo ngay
static const VitalSigns NO_FINGER = vitals(-1, -1, 36.6f);     // Rút ngón tay

// Gọi update mỗi 100 ms từ fromMs tới toMs (tính cả hai đầu)
static void run(AlertService& service, uint32_t fromMs, uint32_t toMs, const VitalSigns& value) {
    for (uint32_t now = fromMs; now <= toMs; now += 100) {
        service.update(now, value);
    }
}

void setUp() {}
void tearDown() {}

// ======================================================
// Vào báo động
// ======================================================

void test_single_noisy_sample_does_not_alarm() {
    AlertService service;

    run(service, 0, 1000, NORMAL);
    service.update(1100, LOW_SPO2);
    run(service, 1200, 20000, NORMAL);

    TEST_ASSERT_FALSE(service.status().critical());
    TEST_ASSERT_FALSE(service.status().soundOn);
}

void test_critical_confirmed_after_8_seconds() {
    AlertService service;

    run(service, 0, 7900, LOW_SPO2);

    // Đang chờ xác nhận: chỉ báo trên màn hình như WARNING, không kêu
    TEST_ASSERT_EQUAL(AlertLevel::Warning, service.status().level);
    TEST_ASSERT_FALSE(service.status().soundOn);

    service.update(8000, LOW_SPO2);

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_TRUE(service.status().soundOn);
}

void test_extreme_value_alarms_immediately() {
    AlertService service;

    service.update(0, VERY_LOW_SPO2);

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_TRUE(service.status().soundOn);
}

void test_warning_never_sounds() {
    AlertService service;

    run(service, 0, 60000, vitals(95, 95, 38.5f));  // 1 + 1 + 1 = 3

    TEST_ASSERT_EQUAL(AlertLevel::Warning, service.status().level);
    TEST_ASSERT_EQUAL_UINT8(3, service.status().score.total);
    TEST_ASSERT_FALSE(service.status().soundOn);
}

// CRITICAL chỉ do nhiệt độ chưa hiệu chuẩn: phải kéo dài 5 phút
void test_uncalibrated_temperature_needs_5_minutes() {
    AlertService service;
    const VitalSigns cold = vitals(-1, -1, 34.8f, false);

    run(service, 0, 299900, cold);
    TEST_ASSERT_FALSE(service.status().critical());
    TEST_ASSERT_EQUAL(AlertLevel::Warning, service.status().level);

    service.update(300000, cold);
    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_TRUE(service.status().temperatureUncalibrated);
}

void test_calibrated_temperature_uses_normal_confirm() {
    AlertService service;

    run(service, 0, 8000, vitals(-1, -1, 34.8f, true));

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_FALSE(service.status().temperatureUncalibrated);
}

// Nhiệt độ chưa hiệu chuẩn nhưng mạch/SpO2 tự đủ CRITICAL: không phải chờ 5 phút
void test_uncalibrated_temperature_does_not_delay_spo2_alarm() {
    AlertService service;

    run(service, 0, 8000, vitals(72, 90, 34.8f, false));

    TEST_ASSERT_TRUE(service.status().critical());
}

// ======================================================
// Tạm tắt còi
// ======================================================

static AlertService criticalService() {
    AlertService service;
    run(service, 0, 8000, LOW_SPO2);
    return service;
}

void test_acknowledge_silences_but_keeps_alert() {
    AlertService service = criticalService();

    TEST_ASSERT_TRUE(service.acknowledge(9000));
    service.update(9100, LOW_SPO2);

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_TRUE(service.status().silenced);
    TEST_ASSERT_FALSE(service.status().soundOn);
    TEST_ASSERT_UINT32_WITHIN(200, AlertTiming::SILENCE_MS, service.status().silenceRemainingMs);
}

void test_acknowledge_without_alarm_does_nothing() {
    AlertService service;
    run(service, 0, 1000, NORMAL);

    TEST_ASSERT_FALSE(service.acknowledge(1000));
}

void test_sound_returns_after_silence_if_still_critical() {
    AlertService service = criticalService();
    service.acknowledge(9000);

    run(service, 9100, 9000 + AlertTiming::SILENCE_MS - 100, LOW_SPO2);
    TEST_ASSERT_FALSE(service.status().soundOn);

    service.update(9000 + AlertTiming::SILENCE_MS, LOW_SPO2);
    TEST_ASSERT_TRUE(service.status().soundOn);
    TEST_ASSERT_FALSE(service.status().silenced);
}

void test_worsening_rings_again_immediately() {
    AlertService service = criticalService();  // SpO2 90: EWS 3
    service.acknowledge(9000);

    run(service, 9100, 20000, LOW_SPO2);
    TEST_ASSERT_FALSE(service.status().soundOn);

    // SpO2 90 + mạch 135: EWS 6
    service.update(20100, vitals(135, 90, 36.6f));
    TEST_ASSERT_TRUE(service.status().soundOn);
}

// ======================================================
// Thoát báo động
// ======================================================

void test_clears_after_15_seconds_of_normal_readings() {
    AlertService service = criticalService();

    run(service, 8100, 8100 + AlertTiming::CLEAR_MS - 100, NORMAL);
    TEST_ASSERT_TRUE(service.status().critical());

    service.update(8100 + AlertTiming::CLEAR_MS, NORMAL);
    TEST_ASSERT_FALSE(service.status().critical());
    TEST_ASSERT_EQUAL(AlertLevel::Normal, service.status().level);
    TEST_ASSERT_FALSE(service.status().soundOn);
}

void test_short_normal_interruption_does_not_clear() {
    AlertService service = criticalService();

    run(service, 8100, 18000, NORMAL);   // 10 s bình thường
    run(service, 18100, 19000, LOW_SPO2); // lại CRITICAL
    run(service, 19100, 30000, NORMAL);  // 11 s bình thường

    TEST_ASSERT_TRUE(service.status().critical());
}

// Rút ngón tay khi đang báo động: không tự thoát, vẫn kêu cho tới khi xác nhận
void test_signal_loss_keeps_alarm() {
    AlertService service = criticalService();

    run(service, 8100, 60000, NO_FINGER);

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_TRUE(service.status().signalLost);
    TEST_ASSERT_TRUE(service.status().soundOn);
    TEST_ASSERT_EQUAL_UINT8(90, service.status().alarmVitals.spo2);
}

// Đã xác nhận rồi mất tín hiệu: hết thời gian tạm dừng cũng không kêu lại, chờ đo lại
void test_silenced_signal_loss_stays_quiet() {
    AlertService service = criticalService();
    service.acknowledge(9000);

    run(service, 9100, 9000 + AlertTiming::SILENCE_MS + 30000, NO_FINGER);

    TEST_ASSERT_TRUE(service.status().critical());
    TEST_ASSERT_FALSE(service.status().soundOn);

    // Đo lại vẫn CRITICAL: kêu lại
    service.update(9000 + AlertTiming::SILENCE_MS + 30100, LOW_SPO2);
    TEST_ASSERT_TRUE(service.status().soundOn);
}

// Đo lại thấy bình thường: thoát sau 15 s
void test_remeasure_normal_clears_after_signal_loss() {
    AlertService service = criticalService();
    service.acknowledge(9000);

    run(service, 9100, 40000, NO_FINGER);
    run(service, 40100, 40100 + AlertTiming::CLEAR_MS, NORMAL);

    TEST_ASSERT_FALSE(service.status().critical());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_single_noisy_sample_does_not_alarm);
    RUN_TEST(test_critical_confirmed_after_8_seconds);
    RUN_TEST(test_extreme_value_alarms_immediately);
    RUN_TEST(test_warning_never_sounds);
    RUN_TEST(test_uncalibrated_temperature_needs_5_minutes);
    RUN_TEST(test_calibrated_temperature_uses_normal_confirm);
    RUN_TEST(test_uncalibrated_temperature_does_not_delay_spo2_alarm);
    RUN_TEST(test_acknowledge_silences_but_keeps_alert);
    RUN_TEST(test_acknowledge_without_alarm_does_nothing);
    RUN_TEST(test_sound_returns_after_silence_if_still_critical);
    RUN_TEST(test_worsening_rings_again_immediately);
    RUN_TEST(test_clears_after_15_seconds_of_normal_readings);
    RUN_TEST(test_short_normal_interruption_does_not_clear);
    RUN_TEST(test_signal_loss_keeps_alarm);
    RUN_TEST(test_silenced_signal_loss_stays_quiet);
    RUN_TEST(test_remeasure_normal_clears_after_signal_loss);
    return UNITY_END();
}
