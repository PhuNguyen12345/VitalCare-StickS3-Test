#pragma once

#include <stdint.h>

#include "app/AppEvent.h"
#include "app/AppState.h"
#include "app/AppViewModel.h"
#include "ports/IAlarmOutput.h"
#include "services/AlertService.h"
#include "services/BodyTemperatureEstimator.h"
#include "services/LogService.h"
#include "services/MeasurementService.h"
#include "services/SyncService.h"
#include "services/TimeService.h"

class App {
public:
    using LogFn = void (*)(const char* message);

    // Service có thể là nullptr (dùng khi test)
    App(
        TimeService* timeService = nullptr,
        MeasurementService* measurementService = nullptr,
        LogService* logService = nullptr,
        SyncService* syncService = nullptr,
        BodyTemperatureEstimator* temperatureEstimator = nullptr
    );

    void setLogger(LogFn logger) { logger_ = logger; }

    // Cảnh báo tại chỗ (có thể không gắn). alarm có thể là nullptr: chỉ báo trên màn hình
    void setAlerts(AlertService* alerts, IAlarmOutput* alarm) {
        alerts_ = alerts;
        alarm_ = alarm;
    }

    // Giả lập chỉ số cho bộ cảnh báo (kiểm thử, demo). Chỉ ảnh hưởng AlertService:
    // màn hình đo, gói live và CSV vẫn dùng số đo thật
    void simulateVitals(const VitalSigns& vitals, const char* name);
    void stopVitalsSimulation();
    bool vitalsSimulated() const { return simulating_; }

    void begin(uint32_t nowMs);
    void update(uint32_t nowMs);
    void handleEvent(AppEvent event);

    void setBattery(uint8_t level, bool charging) {
        batteryLevel_ = level;
        charging_ = charging;
    }

    ScreenPage page() const { return state_.page; }

    // Trả về true một lần sau mỗi lần cần vẽ lại ngay (vd: đổi trang)
    bool consumeRedrawRequest();

    AppViewModel viewModel() const;

private:
    void goToNextMeasurementPage();
    void goToClockPage();
    void log(const char* message) const;
    DeviceStatus deviceStatus() const;
    BodyTemperature bodyTemperature() const;
    AlertStatus alertStatus() const;
    void updateAlerts(uint32_t nowMs, const HealthReading& reading);

    TimeService* timeService_;
    MeasurementService* measurementService_;
    LogService* logService_;
    SyncService* syncService_;
    BodyTemperatureEstimator* temperatureEstimator_;
    AlertService* alerts_ = nullptr;
    IAlarmOutput* alarm_ = nullptr;
    LogFn logger_ = nullptr;
    uint32_t lastUpdateMs_ = 0;
    bool simulating_ = false;
    VitalSigns simulatedVitals_;
    uint8_t batteryLevel_ = DeviceStatus::BATTERY_UNKNOWN;
    bool charging_ = false;
    AppState state_;
};
