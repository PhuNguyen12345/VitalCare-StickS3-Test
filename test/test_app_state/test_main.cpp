#include <unity.h>

#include "app/App.h"

void setUp() {}
void tearDown() {}

static void assertPage(ScreenPage expected, const App& app) {
    TEST_ASSERT_EQUAL_STRING(screenPageName(expected), screenPageName(app.page()));
}

void test_starts_on_clock_and_requests_redraw() {
    App app(nullptr, nullptr);
    app.begin(0);

    assertPage(ScreenPage::Clock, app);
    TEST_ASSERT_TRUE(app.consumeRedrawRequest());
    TEST_ASSERT_FALSE(app.consumeRedrawRequest());
}

void test_a_click_cycles_measurement_pages() {
    App app(nullptr, nullptr);
    app.begin(0);

    app.handleEvent(AppEvent::BtnAClick);
    assertPage(ScreenPage::Temperature, app);

    app.handleEvent(AppEvent::BtnAClick);
    assertPage(ScreenPage::HeartRate, app);

    app.handleEvent(AppEvent::BtnAClick);
    assertPage(ScreenPage::SpO2, app);

    // After SpO2, go back to Temperature, not Clock
    app.handleEvent(AppEvent::BtnAClick);
    assertPage(ScreenPage::Temperature, app);
}

void test_b_click_returns_to_clock() {
    App app(nullptr, nullptr);
    app.begin(0);

    app.handleEvent(AppEvent::BtnAClick);
    app.handleEvent(AppEvent::BtnAClick);
    app.consumeRedrawRequest();

    app.handleEvent(AppEvent::BtnBClick);
    assertPage(ScreenPage::Clock, app);
    TEST_ASSERT_TRUE(app.consumeRedrawRequest());
}

void test_hold_does_not_change_page() {
    App app(nullptr, nullptr);
    app.begin(0);
    app.handleEvent(AppEvent::BtnAClick);
    app.consumeRedrawRequest();

    app.handleEvent(AppEvent::BtnAHold);
    app.handleEvent(AppEvent::BtnBHold);

    assertPage(ScreenPage::Temperature, app);
    TEST_ASSERT_FALSE(app.consumeRedrawRequest());
}

void test_battery_unknown_until_first_reading() {
    App app(nullptr, nullptr);

    TEST_ASSERT_EQUAL_UINT8(DeviceStatus::BATTERY_UNKNOWN, app.viewModel().status.batteryLevel);
    TEST_ASSERT_FALSE(app.viewModel().status.charging);
}

void test_battery_reading_reaches_view_model() {
    App app(nullptr, nullptr);

    app.setBattery(87, true);

    TEST_ASSERT_EQUAL_UINT8(87, app.viewModel().status.batteryLevel);
    TEST_ASSERT_TRUE(app.viewModel().status.charging);

    // A battery read error must not be shown as 0%
    app.setBattery(DeviceStatus::BATTERY_UNKNOWN, false);

    TEST_ASSERT_EQUAL_UINT8(DeviceStatus::BATTERY_UNKNOWN, app.viewModel().status.batteryLevel);
    TEST_ASSERT_FALSE(app.viewModel().status.charging);
}

// ======================================================
// Alerts: App connects AlertService to the alarm and the A-button hold
// ======================================================

class FakeAlarm : public IAlarmOutput {
public:
    AlarmPattern pattern = AlarmPattern::None;

    void setPattern(AlarmPattern value) override { pattern = value; }
    void update(uint32_t) override {}
};

static VitalSigns lowSpo2(uint8_t spo2) {
    VitalSigns vitals;
    vitals.heartRateValid = true;
    vitals.heartRate = 72;
    vitals.spo2Valid = true;
    vitals.spo2 = spo2;
    return vitals;
}

void test_simulated_critical_sounds_and_hold_a_silences() {
    App app;
    AlertService alerts;
    FakeAlarm alarm;
    app.setAlerts(&alerts, &alarm);
    app.begin(0);

    app.simulateVitals(lowSpo2(84), "extreme");
    app.update(100);

    TEST_ASSERT_TRUE(app.viewModel().alert.critical());
    TEST_ASSERT_TRUE(app.viewModel().vitalsSimulated);
    TEST_ASSERT_FALSE(app.viewModel().vitalsReported);
    // SIM: the alarm sounds on the device, but no ALERT flag goes out in live/CSV
    TEST_ASSERT_FALSE(app.viewModel().status.alertActive);
    TEST_ASSERT_EQUAL(AlarmPattern::HighPriority, alarm.pattern);

    app.handleEvent(AppEvent::BtnAHold);
    app.update(200);

    TEST_ASSERT_TRUE(app.viewModel().alert.critical());
    TEST_ASSERT_TRUE(app.viewModel().alert.silenced);
    TEST_ASSERT_EQUAL(AlarmPattern::None, alarm.pattern);

    // Holding button A during an alarm does not change the page
    TEST_ASSERT_EQUAL(ScreenPage::Clock, app.page());
}

void test_stop_simulation_uses_real_readings() {
    App app;
    AlertService alerts;
    app.setAlerts(&alerts, nullptr);
    app.begin(0);

    app.simulateVitals(lowSpo2(98), "normal");
    app.update(100);
    TEST_ASSERT_EQUAL(AlertLevel::Normal, app.viewModel().alert.level);

    // No sensors in tests: real readings are "no value"
    app.stopVitalsSimulation();
    app.update(200);
    TEST_ASSERT_FALSE(app.viewModel().vitalsSimulated);
    TEST_ASSERT_EQUAL(AlertLevel::None, app.viewModel().alert.level);
}

void test_sim_vitals_stay_on_the_device() {
    App app;
    app.begin(0);

    HealthReading real;
    real.temperatureC = 33.0f;
    real.temperatureValid = true;

    // Not simulating: the reading passes unchanged
    TEST_ASSERT_FALSE(app.withSimulatedVitals(real).bioValid);

    // SIM: live packet and CSV keep the real (here: empty) pulse/SpO2
    app.simulateVitals(lowSpo2(84), "extreme");
    TEST_ASSERT_FALSE(app.withSimulatedVitals(real).bioValid);
    TEST_ASSERT_FALSE(app.vitalsReported());
}

void test_reported_vitals_replace_sensor_reading_with_alert_flag() {
    App app;
    AlertService alerts;
    app.setAlerts(&alerts, nullptr);
    app.begin(0);

    HealthReading real;
    real.temperatureC = 33.0f;
    real.temperatureValid = true;

    // Reported: pulse/SpO2 become a valid sample (live packet, CSV), temperature stays real
    app.simulateVitals(lowSpo2(84), "extreme", true);
    HealthReading sent = app.withSimulatedVitals(real);
    BioSampleQuality quality = evaluateBioSample(sent);

    TEST_ASSERT_TRUE(quality.heartRateValid);
    TEST_ASSERT_TRUE(quality.spo2Valid);
    TEST_ASSERT_EQUAL_UINT16(72, sent.heartRate);
    TEST_ASSERT_EQUAL_UINT16(84, sent.spo2);
    TEST_ASSERT_TRUE(sent.temperatureValid);
    TEST_ASSERT_EQUAL_FLOAT(33.0f, sent.temperatureC);

    // The CRITICAL alarm goes out as the real ALERT flag, and the screen shows no "SIM"
    app.update(100);
    TEST_ASSERT_TRUE(app.viewModel().alert.critical());
    TEST_ASSERT_TRUE(app.viewModel().vitalsReported);
    TEST_ASSERT_TRUE(app.viewModel().status.alertActive);

    // A preset without pulse (signal lost) reads as no finger
    app.simulateVitals(VitalSigns(), "signal lost", true);
    TEST_ASSERT_FALSE(evaluateBioSample(app.withSimulatedVitals(real)).heartRateValid);

    app.stopVitalsSimulation();
    TEST_ASSERT_FALSE(app.withSimulatedVitals(real).bioValid);
    TEST_ASSERT_FALSE(app.vitalsReported());
}


int main() {
    UNITY_BEGIN();
    RUN_TEST(test_simulated_critical_sounds_and_hold_a_silences);
    RUN_TEST(test_stop_simulation_uses_real_readings);
    RUN_TEST(test_sim_vitals_stay_on_the_device);
    RUN_TEST(test_reported_vitals_replace_sensor_reading_with_alert_flag);
    RUN_TEST(test_starts_on_clock_and_requests_redraw);
    RUN_TEST(test_a_click_cycles_measurement_pages);
    RUN_TEST(test_b_click_returns_to_clock);
    RUN_TEST(test_hold_does_not_change_page);
    RUN_TEST(test_battery_unknown_until_first_reading);
    RUN_TEST(test_battery_reading_reaches_view_model);
    return UNITY_END();
}
