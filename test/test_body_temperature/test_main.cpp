#include <unity.h>

#include "services/BodyTemperatureEstimator.h"

using namespace TemperatureThresholds;

// ======================================================
// Fake
// ======================================================

class FakeConfig : public IConfigRepository {
public:
    bool hasOffset = false;
    int16_t offsetX100 = 0;

    bool begin() override { return true; }
    int16_t tzMinutes(int16_t defaultValue) override { return defaultValue; }
    void setTzMinutes(int16_t) override {}

    bool tempOffsetX100(int16_t& out) override {
        out = offsetX100;
        return hasOffset;
    }

    void setTempOffsetX100(int16_t value) override {
        hasOffset = true;
        offsetX100 = value;
    }

    void clearTempOffset() override { hasOffset = false; }
};

// ======================================================
// Helpers
// ======================================================

static HealthReading skin(float celsius) {
    HealthReading reading;
    reading.temperatureValid = true;
    reading.temperatureC = celsius;
    return reading;
}

// Feeds a sample every 1 second from startMs to endMs; temperature is a function of time (ms)
template <typename SkinFn>
static void feed(BodyTemperatureEstimator& estimator, uint32_t startMs, uint32_t endMs, SkinFn skinAt) {
    for (uint32_t now = startMs; now <= endMs; now += 1000) {
        estimator.update(now, skin(skinAt(now)));
    }
}

static const uint32_t MINUTE = 60000;

void setUp() {}
void tearDown() {}

// ======================================================
// Test
// ======================================================

void test_starts_unavailable_with_default_offset() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    TEST_ASSERT_EQUAL(BodyTemperatureState::Unavailable, estimator.current().state);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DEFAULT_OFFSET_C, estimator.current().offsetC);
    TEST_ASSERT_FALSE(estimator.current().calibrated);
}

void test_cold_skin_is_not_worn() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    feed(estimator, 0, 5 * MINUTE, [](uint32_t) { return 26.0f; });

    TEST_ASSERT_EQUAL(BodyTemperatureState::NotWorn, estimator.current().state);
    TEST_ASSERT_TRUE(isnan(estimator.current().bodyC));
}

void test_sensor_error_is_unavailable() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);
    feed(estimator, 0, 5 * MINUTE, [](uint32_t) { return 34.17f; });

    HealthReading error;
    estimator.update(5 * MINUTE + 10000, error);

    TEST_ASSERT_EQUAL(BodyTemperatureState::Unavailable, estimator.current().state);
}

void test_estimate_after_one_minute_stable_after_three() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    // First 30 seconds: no value yet
    feed(estimator, 0, 30000, [](uint32_t) { return 34.17f; });
    TEST_ASSERT_EQUAL(BodyTemperatureState::Measuring, estimator.current().state);
    TEST_ASSERT_FALSE(estimator.current().hasEstimate());

    // After 1 minute: provisional value, skin constant so no compensation
    feed(estimator, 31000, MINUTE, [](uint32_t) { return 34.17f; });
    TEST_ASSERT_EQUAL(BodyTemperatureState::Stabilizing, estimator.current().state);
    TEST_ASSERT_TRUE(estimator.current().hasEstimate());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 34.17f + DEFAULT_OFFSET_C, estimator.current().bodyC);

    // After 3 stable minutes: Stable
    feed(estimator, MINUTE + 1000, 4 * MINUTE, [](uint32_t) { return 34.17f; });
    TEST_ASSERT_EQUAL(BodyTemperatureState::Stable, estimator.current().state);
}

// Curve measured on 2026-11-03: rises quickly after wearing, flat from about minute 17
static float wearCurve(uint32_t ms) {
    float minutes = ms / 60000.0f;
    return 34.17f - 3.5f * expf(-minutes / 4.0f);
}

void test_rising_skin_is_not_stable_but_predicted() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    feed(estimator, 0, 10 * MINUTE, wearCurve);  // At minute 10 it is still rising about 0.07 °C/min

    TEST_ASSERT_EQUAL(BodyTemperatureState::Stabilizing, estimator.current().state);

    // The provisional value has been compensated close to the equilibrium value
    TEST_ASSERT_FLOAT_WITHIN(0.3f, 34.17f + DEFAULT_OFFSET_C, estimator.current().bodyC);
}

// ======================================================
// Real data: skin temperature (x100) every 10 seconds from wearing, ble_logs seg 9 and 11.
// Equilibrium value = average of minutes 15-20 of that same session.
// ======================================================

static const int16_t WEAR_2026_11_03[] = {
    3189, 3196, 3207, 3215, 3223, 3231, 3238, 3245, 3251, 3256,
    3258, 3258, 3264, 3271, 3275, 3275, 3281, 3286, 3286
};
static const float PLATEAU_2026_11_03 = 34.17f;

static const int16_t WEAR_2026_11_04[] = {
    3167, 3172, 3179, 3187, 3190, 3196, 3202, 3208, 3214, 3219,
    3223, 3228, 3234, 3241, 3246, 3249, 3254, 3254, 3254
};
static const float PLATEAU_2026_11_04 = 34.10f;

static void assertRealWear(const int16_t* series, size_t length, float plateau) {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    uint32_t endMs = (length - 1) * 10000;

    for (uint32_t now = 0; now <= endMs; now += 1000) {
        estimator.update(now, skin(series[now / 10000] / 100.0f));

        // From minute 1 on: always has a value, error vs. equilibrium at most 0.7 °C
        if (now >= MINUTE && now % 10000 == 0) {
            TEST_ASSERT_TRUE(estimator.current().hasEstimate());
            TEST_ASSERT_FLOAT_WITHIN(0.7f, plateau + DEFAULT_OFFSET_C, estimator.current().bodyC);
        }
    }
}

void test_real_wear_first_minutes_are_close_to_equilibrium() {
    assertRealWear(WEAR_2026_11_03, sizeof(WEAR_2026_11_03) / sizeof(WEAR_2026_11_03[0]), PLATEAU_2026_11_03);
    assertRealWear(WEAR_2026_11_04, sizeof(WEAR_2026_11_04) / sizeof(WEAR_2026_11_04[0]), PLATEAU_2026_11_04);
}

void test_cooling_skin_is_not_corrected() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    // Skin cooling 0.3 °C/min (e.g. going out into the cold): no downward compensation
    feed(estimator, 0, 2 * MINUTE, [](uint32_t ms) { return 34.0f - 0.3f * ms / 60000.0f; });

    const BodyTemperature& body = estimator.current();
    TEST_ASSERT_EQUAL(BodyTemperatureState::Stabilizing, body.state);

    // Average of the last 1 minute: minutes 1-2, i.e. about 34.0 - 0.45
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 34.0f - 0.45f + DEFAULT_OFFSET_C, body.bodyC);
}

void test_warmup_correction_is_capped() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    // Very fast rise of 2 °C/min (abnormal): compensation does not exceed the limit
    feed(estimator, 0, MINUTE, [](uint32_t ms) { return 31.0f + 2.0f * ms / 60000.0f; });

    float average = 32.0f;  // Average over 0-60 seconds
    TEST_ASSERT_FLOAT_WITHIN(0.05f, average + MAX_WARMUP_CORRECTION_C + DEFAULT_OFFSET_C, estimator.current().bodyC);
}

void test_plateau_becomes_stable_with_body_estimate() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    feed(estimator, 0, 22 * MINUTE, wearCurve);

    const BodyTemperature& body = estimator.current();
    TEST_ASSERT_EQUAL(BodyTemperatureState::Stable, body.state);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 34.17f + DEFAULT_OFFSET_C, body.bodyC);
}

void test_small_noise_stays_stable() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);

    // ±0.02 °C as observed while typing
    feed(estimator, 0, 6 * MINUTE, [](uint32_t ms) { return (ms / 10000) % 2 ? 34.19f : 34.15f; });

    TEST_ASSERT_EQUAL(BodyTemperatureState::Stable, estimator.current().state);
    TEST_ASSERT_FLOAT_WITHIN(0.03f, 34.17f + DEFAULT_OFFSET_C, estimator.current().bodyC);
}

void test_taking_off_resets_and_requires_new_window() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);
    feed(estimator, 0, 5 * MINUTE, [](uint32_t) { return 34.17f; });
    TEST_ASSERT_TRUE(estimator.current().stable());

    feed(estimator, 5 * MINUTE + 1000, 6 * MINUTE, [](uint32_t) { return 27.0f; });
    TEST_ASSERT_EQUAL(BodyTemperatureState::NotWorn, estimator.current().state);

    // Worn again: measure from scratch, no value before 1 minute
    feed(estimator, 6 * MINUTE + 1000, 7 * MINUTE, [](uint32_t) { return 34.17f; });
    TEST_ASSERT_EQUAL(BodyTemperatureState::Measuring, estimator.current().state);
}

void test_calibrate_requires_stable() {
    FakeConfig config;
    BodyTemperatureEstimator estimator(&config);
    estimator.begin(0);
    feed(estimator, 0, 2 * MINUTE, [](uint32_t) { return 34.17f; });

    // Provisional value but not at equilibrium: calibration not allowed
    TEST_ASSERT_TRUE(estimator.current().hasEstimate());
    TEST_ASSERT_FALSE(estimator.calibrate(36.4f));
    TEST_ASSERT_FALSE(config.hasOffset);
}

void test_calibrate_with_oral_reference() {
    FakeConfig config;
    BodyTemperatureEstimator estimator(&config);
    estimator.begin(0);
    feed(estimator, 0, 5 * MINUTE, [](uint32_t) { return 34.17f; });

    // Reading at 22:05: oral 36.4, wrist 34.17
    TEST_ASSERT_TRUE(estimator.calibrate(36.4f));

    const BodyTemperature& body = estimator.current();
    TEST_ASSERT_TRUE(body.calibrated);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.23f, body.offsetC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 36.4f, body.bodyC);
    TEST_ASSERT_TRUE(config.hasOffset);
    TEST_ASSERT_EQUAL_INT16(223, config.offsetX100);
}

void test_rejects_implausible_offset() {
    BodyTemperatureEstimator estimator(nullptr);
    estimator.begin(0);
    feed(estimator, 0, 5 * MINUTE, [](uint32_t) { return 34.17f; });

    TEST_ASSERT_FALSE(estimator.calibrate(30.0f));   // negative offset
    TEST_ASSERT_FALSE(estimator.calibrate(45.0f));   // offset > 8 °C
    TEST_ASSERT_FALSE(estimator.current().calibrated);
}

void test_offset_is_loaded_and_reset() {
    FakeConfig config;
    config.hasOffset = true;
    config.offsetX100 = 250;

    BodyTemperatureEstimator estimator(&config);
    estimator.begin(0);
    TEST_ASSERT_TRUE(estimator.current().calibrated);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.5f, estimator.current().offsetC);

    estimator.resetOffset();
    TEST_ASSERT_FALSE(estimator.current().calibrated);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DEFAULT_OFFSET_C, estimator.current().offsetC);
    TEST_ASSERT_FALSE(config.hasOffset);
}

void test_temperature_flags() {
    BodyTemperature body;
    TEST_ASSERT_EQUAL_UINT8(
        LogFlags::TEMP_INVALID | LogFlags::TEMP_UNSTABLE | LogFlags::TEMP_UNCALIBRATED,
        temperatureFlags(false, body)
    );

    body.state = BodyTemperatureState::NotWorn;
    body.calibrated = true;
    TEST_ASSERT_EQUAL_UINT8(LogFlags::TEMP_UNSTABLE | LogFlags::LOOSE, temperatureFlags(true, body));

    body.state = BodyTemperatureState::Stable;
    TEST_ASSERT_EQUAL_UINT8(0, temperatureFlags(true, body));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_unavailable_with_default_offset);
    RUN_TEST(test_cold_skin_is_not_worn);
    RUN_TEST(test_sensor_error_is_unavailable);
    RUN_TEST(test_estimate_after_one_minute_stable_after_three);
    RUN_TEST(test_rising_skin_is_not_stable_but_predicted);
    RUN_TEST(test_real_wear_first_minutes_are_close_to_equilibrium);
    RUN_TEST(test_cooling_skin_is_not_corrected);
    RUN_TEST(test_warmup_correction_is_capped);
    RUN_TEST(test_plateau_becomes_stable_with_body_estimate);
    RUN_TEST(test_small_noise_stays_stable);
    RUN_TEST(test_taking_off_resets_and_requires_new_window);
    RUN_TEST(test_calibrate_requires_stable);
    RUN_TEST(test_calibrate_with_oral_reference);
    RUN_TEST(test_rejects_implausible_offset);
    RUN_TEST(test_offset_is_loaded_and_reset);
    RUN_TEST(test_temperature_flags);
    return UNITY_END();
}
