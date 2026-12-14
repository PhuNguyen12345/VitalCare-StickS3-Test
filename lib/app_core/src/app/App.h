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

    // Services may be nullptr (used in tests)
    App(
        TimeService* timeService = nullptr,
        MeasurementService* measurementService = nullptr,
        LogService* logService = nullptr,
        SyncService* syncService = nullptr,
        BodyTemperatureEstimator* temperatureEstimator = nullptr
    );

    void setLogger(LogFn logger) { logger_ = logger; }

    // On-device alerts (optional). alarm may be nullptr: on-screen alerts only
    void setAlerts(AlertService* alerts, IAlarmOutput* alarm) {
        alerts_ = alerts;
        alarm_ = alarm;
    }

    // Simulated vitals (testing, demo), in one of two modes:
    //   reported = false (SIM): only the alert engine sees them; the screen says "SIM", and the live
    //       packet and CSV keep the real readings without the ALERT flag (nothing reaches the server)
    //   reported = true (real): the simulated pulse/SpO2 replace the sensor's everywhere (measurement
    //       screens, live packet, CSV) with the real ALERT flag, so the app and server treat them as
    //       real readings (emergency call test). Temperature stays the sensor's outside the alert engine
    void simulateVitals(const VitalSigns& vitals, const char* name, bool reported = false);
    void stopVitalsSimulation();
    bool vitalsSimulated() const { return simulating_; }
    bool vitalsReported() const { return simulating_ && simulationReported_; }
    // The reading with the simulated pulse/SpO2 in place of the sensor's in reported mode
    HealthReading withSimulatedVitals(HealthReading reading) const;

    void begin(uint32_t nowMs);
    void update(uint32_t nowMs);
    void handleEvent(AppEvent event);

    void setBattery(uint8_t level, bool charging) {
        batteryLevel_ = level;
        charging_ = charging;
    }

    ScreenPage page() const { return state_.page; }

    // Returns true once after each immediate redraw request (e.g. page change)
    bool consumeRedrawRequest();

    AppViewModel viewModel() const;

private:
    void goToNextMeasurementPage();
    void goToClockPage();
    void log(const char* message) const;
    DeviceStatus deviceStatus() const;
    BodyTemperature bodyTemperature() const;
    AlertStatus alertStatus() const;
    // CRITICAL as told to the outside (ALERT flag in live/CSV): never for a SIM-only simulation
    bool alertReported() const;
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
    bool simulationReported_ = false;
    VitalSigns simulatedVitals_;
    uint8_t batteryLevel_ = DeviceStatus::BATTERY_UNKNOWN;
    bool charging_ = false;
    AppState state_;
};
