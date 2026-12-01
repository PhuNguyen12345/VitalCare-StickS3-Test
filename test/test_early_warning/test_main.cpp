#include <unity.h>

#include "domain/EarlyWarning.h"

// ======================================================
// Helpers
// ======================================================

static VitalSigns vitals(int heartRate, int spo2, float bodyC, bool calibrated = true) {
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

static HealthReading fingerReading(uint16_t hr, uint16_t spo2, uint8_t confidence) {
    HealthReading reading;
    reading.temperatureC = 34.0f;
    reading.temperatureValid = true;
    reading.heartRate = hr;
    reading.spo2 = spo2;
    reading.confidence = confidence;
    reading.fingerStatus = 3;
    reading.bioValid = true;
    return reading;
}

static BodyTemperature body(BodyTemperatureState state, float bodyC, bool calibrated = false) {
    BodyTemperature value;
    value.state = state;
    value.bodyC = bodyC;
    value.calibrated = calibrated;
    return value;
}

void setUp() {}
void tearDown() {}

// ======================================================
// NEWS2 score table: check the exact boundary values
// ======================================================

void test_heart_rate_score_boundaries() {
    TEST_ASSERT_EQUAL_INT8(3, heartRateScore(40));
    TEST_ASSERT_EQUAL_INT8(1, heartRateScore(41));
    TEST_ASSERT_EQUAL_INT8(1, heartRateScore(50));
    TEST_ASSERT_EQUAL_INT8(0, heartRateScore(51));
    TEST_ASSERT_EQUAL_INT8(0, heartRateScore(90));
    TEST_ASSERT_EQUAL_INT8(1, heartRateScore(91));
    TEST_ASSERT_EQUAL_INT8(1, heartRateScore(110));
    TEST_ASSERT_EQUAL_INT8(2, heartRateScore(111));
    TEST_ASSERT_EQUAL_INT8(2, heartRateScore(130));
    TEST_ASSERT_EQUAL_INT8(3, heartRateScore(131));
}

void test_spo2_scale1_boundaries() {
    TEST_ASSERT_EQUAL_INT8(3, spo2Score(91));
    TEST_ASSERT_EQUAL_INT8(2, spo2Score(92));
    TEST_ASSERT_EQUAL_INT8(2, spo2Score(93));
    TEST_ASSERT_EQUAL_INT8(1, spo2Score(94));
    TEST_ASSERT_EQUAL_INT8(1, spo2Score(95));
    TEST_ASSERT_EQUAL_INT8(0, spo2Score(96));
    TEST_ASSERT_EQUAL_INT8(0, spo2Score(100));
}

void test_temperature_score_boundaries_rounded_to_tenth() {
    TEST_ASSERT_EQUAL_INT8(3, temperatureScore(35.0f));
    TEST_ASSERT_EQUAL_INT8(3, temperatureScore(35.04f));  // rounds to 35.0
    TEST_ASSERT_EQUAL_INT8(1, temperatureScore(35.1f));
    TEST_ASSERT_EQUAL_INT8(1, temperatureScore(36.0f));
    TEST_ASSERT_EQUAL_INT8(0, temperatureScore(36.1f));
    TEST_ASSERT_EQUAL_INT8(0, temperatureScore(38.0f));
    TEST_ASSERT_EQUAL_INT8(1, temperatureScore(38.1f));
    TEST_ASSERT_EQUAL_INT8(1, temperatureScore(39.0f));
    TEST_ASSERT_EQUAL_INT8(2, temperatureScore(39.1f));
    TEST_ASSERT_EQUAL_INT8(2, temperatureScore(41.0f));
}

// ======================================================
// Total score and level
// ======================================================

void test_no_vitals_is_none() {
    EarlyWarningScore score = scoreEarlyWarning(VitalSigns());

    TEST_ASSERT_EQUAL(AlertLevel::None, score.level);
    TEST_ASSERT_EQUAL_INT8(SCORE_NOT_AVAILABLE, score.heartRate);
    TEST_ASSERT_EQUAL_INT8(SCORE_NOT_AVAILABLE, score.spo2);
    TEST_ASSERT_EQUAL_INT8(SCORE_NOT_AVAILABLE, score.temperature);
}

void test_all_normal() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(72, 98, 36.6f));

    TEST_ASSERT_EQUAL(AlertLevel::Normal, score.level);
    TEST_ASSERT_EQUAL_UINT8(0, score.total);
}

// No finger: temperature is still evaluated
void test_temperature_only_is_scored() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(-1, -1, 38.5f));

    TEST_ASSERT_EQUAL(AlertLevel::Warning, score.level);
    TEST_ASSERT_EQUAL_INT8(1, score.temperature);
    TEST_ASSERT_EQUAL_INT8(SCORE_NOT_AVAILABLE, score.heartRate);
}

// Per NEWS2, fever alone scores at most 2 points: WARNING only
void test_high_fever_alone_is_warning() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(-1, -1, 39.8f));

    TEST_ASSERT_EQUAL(AlertLevel::Warning, score.level);
    TEST_ASSERT_FALSE(score.redScore);
}

void test_single_red_score_is_critical() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(72, 91, 36.6f));

    TEST_ASSERT_EQUAL(AlertLevel::Critical, score.level);
    TEST_ASSERT_TRUE(score.redScore);
    TEST_ASSERT_TRUE(score.criticalWithoutTemperature);
    TEST_ASSERT_FALSE(score.extreme);
}

// 2 + 1 + 2 = 5, no red score
void test_total_five_is_critical() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(120, 95, 39.5f));

    TEST_ASSERT_EQUAL_UINT8(5, score.total);
    TEST_ASSERT_FALSE(score.redScore);
    TEST_ASSERT_EQUAL(AlertLevel::Critical, score.level);

    // Without temperature only 3 points remain: this CRITICAL is due to temperature
    TEST_ASSERT_FALSE(score.criticalWithoutTemperature);
}

void test_hypothermia_is_temperature_driven_critical() {
    EarlyWarningScore score = scoreEarlyWarning(vitals(-1, -1, 34.8f));

    TEST_ASSERT_EQUAL(AlertLevel::Critical, score.level);
    TEST_ASSERT_FALSE(score.criticalWithoutTemperature);
}

void test_extreme_values() {
    TEST_ASSERT_TRUE(scoreEarlyWarning(vitals(72, 85, NAN)).extreme);
    TEST_ASSERT_FALSE(scoreEarlyWarning(vitals(72, 86, NAN)).extreme);
    TEST_ASSERT_TRUE(scoreEarlyWarning(vitals(34, -1, NAN)).extreme);
    TEST_ASSERT_FALSE(scoreEarlyWarning(vitals(35, -1, NAN)).extreme);
    TEST_ASSERT_TRUE(scoreEarlyWarning(vitals(161, -1, NAN)).extreme);
    TEST_ASSERT_FALSE(scoreEarlyWarning(vitals(160, -1, NAN)).extreme);
}

// ======================================================
// Vitals from readings: same rule as the screen / live / CSV
// ======================================================

void test_vitals_use_sample_quality_rule() {
    // Low confidence: pulse and SpO2 not scored
    VitalSigns low = vitalSignsFrom(fingerReading(140, 88, 30), BodyTemperature());
    TEST_ASSERT_FALSE(low.heartRateValid);
    TEST_ASSERT_FALSE(low.spo2Valid);

    // SpO2 = 0 (algorithm not done yet): pulse only
    VitalSigns noSpo2 = vitalSignsFrom(fingerReading(80, 0, 90), BodyTemperature());
    TEST_ASSERT_TRUE(noSpo2.heartRateValid);
    TEST_ASSERT_FALSE(noSpo2.spo2Valid);

    // No finger
    HealthReading noFinger = fingerReading(80, 98, 90);
    noFinger.fingerStatus = 1;
    TEST_ASSERT_FALSE(vitalSignsFrom(noFinger, BodyTemperature()).heartRateValid);
}

void test_provisional_temperature_is_not_scored() {
    HealthReading reading = fingerReading(0, 0, 0);
    reading.fingerStatus = 0;

    VitalSigns settling = vitalSignsFrom(reading, body(BodyTemperatureState::Stabilizing, 39.5f));
    TEST_ASSERT_FALSE(settling.temperatureValid);

    VitalSigns stable = vitalSignsFrom(reading, body(BodyTemperatureState::Stable, 39.5f, true));
    TEST_ASSERT_TRUE(stable.temperatureValid);
    TEST_ASSERT_TRUE(stable.temperatureCalibrated);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 39.5f, stable.bodyC);

    VitalSigns notWorn = vitalSignsFrom(reading, body(BodyTemperatureState::NotWorn, NAN));
    TEST_ASSERT_FALSE(notWorn.temperatureValid);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_heart_rate_score_boundaries);
    RUN_TEST(test_spo2_scale1_boundaries);
    RUN_TEST(test_temperature_score_boundaries_rounded_to_tenth);
    RUN_TEST(test_no_vitals_is_none);
    RUN_TEST(test_all_normal);
    RUN_TEST(test_temperature_only_is_scored);
    RUN_TEST(test_high_fever_alone_is_warning);
    RUN_TEST(test_single_red_score_is_critical);
    RUN_TEST(test_total_five_is_critical);
    RUN_TEST(test_hypothermia_is_temperature_driven_critical);
    RUN_TEST(test_extreme_values);
    RUN_TEST(test_vitals_use_sample_quality_rule);
    RUN_TEST(test_provisional_temperature_is_not_scored);
    return UNITY_END();
}
