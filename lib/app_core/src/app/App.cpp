#include "app/App.h"

#include <stdio.h>

App::App(
    TimeService* timeService,
    MeasurementService* measurementService,
    LogService* logService,
    SyncService* syncService,
    BodyTemperatureEstimator* temperatureEstimator
)
    : timeService_(timeService),
      measurementService_(measurementService),
      logService_(logService),
      syncService_(syncService),
      temperatureEstimator_(temperatureEstimator) {}

void App::begin(uint32_t nowMs) {
    // Initialize SEN first (in the order added to MeasurementService), then the RTC
    if (measurementService_ != nullptr) {
        measurementService_->begin(nowMs);
    }

    if (timeService_ != nullptr) {
        timeService_->begin(nowMs);
    }

    if (temperatureEstimator_ != nullptr) {
        temperatureEstimator_->begin(nowMs);
    }

    if (logService_ != nullptr) {
        logService_->begin(nowMs);
    }

    state_.page = ScreenPage::Clock;
    state_.redrawRequested = true;
}

void App::update(uint32_t nowMs) {
    lastUpdateMs_ = nowMs;

    if (timeService_ != nullptr) {
        timeService_->update(nowMs);
    }

    if (measurementService_ != nullptr) {
        measurementService_->update(nowMs);
    }

    HealthReading reading;

    if (measurementService_ != nullptr) {
        reading = measurementService_->reading();
    }

    if (temperatureEstimator_ != nullptr) {
        temperatureEstimator_->update(nowMs, reading);
    }

    // Reported simulation: the simulated pulse and SpO2 replace the sensor's for everything downstream
    // (live packet, CSV log), so the app and server receive them as real readings with the ALERT flag.
    // The temperature estimator above still learns from the real sensor.
    reading = withSimulatedVitals(reading);

    updateAlerts(nowMs, reading);

    if (logService_ != nullptr && timeService_ != nullptr) {
        logService_->update(
            nowMs,
            reading,
            bodyTemperature(),
            timeService_->epochUtc(),
            timeService_->time().reliable,
            alertReported()
        );
    }

    if (syncService_ != nullptr) {
        syncService_->update(nowMs, reading, deviceStatus());
    }
}

void App::handleEvent(AppEvent event) {
    char message[32];
    snprintf(message, sizeof(message), "Event: %s", appEventName(event));
    log(message);

    switch (event) {
        // Button A: cycle through the three measurement pages
        case AppEvent::BtnAClick:
            goToNextMeasurementPage();
            break;

        // Button B: shortcut back to the clock
        case AppEvent::BtnBClick:
            goToClockPage();
            break;

        // Hold button A: silence the alarm while alerting (deliberate acknowledgement, not an accidental press)
        case AppEvent::BtnAHold:
            if (alerts_ != nullptr && alerts_->acknowledge(lastUpdateMs_)) {
                if (alarm_ != nullptr) {
                    alarm_->setPattern(AlarmPattern::None);
                }

                state_.redrawRequested = true;
            }
            break;

        // Hold button B: reserved for a future feature
        case AppEvent::BtnBHold:
            break;
    }
}

bool App::consumeRedrawRequest() {
    bool requested = state_.redrawRequested;
    state_.redrawRequested = false;
    return requested;
}

AppViewModel App::viewModel() const {
    AppViewModel model;
    model.page = state_.page;

    if (timeService_ != nullptr) {
        model.time = timeService_->localTime();
    }

    if (measurementService_ != nullptr) {
        model.reading = withSimulatedVitals(measurementService_->reading());
    }

    model.status = deviceStatus();
    model.bodyTemperature = bodyTemperature();
    model.alert = alertStatus();
    model.vitalsSimulated = simulating_;
    model.vitalsReported = vitalsReported();

    return model;
}

DeviceStatus App::deviceStatus() const {
    DeviceStatus status;

    if (measurementService_ != nullptr) {
        status = measurementService_->status();
    }

    if (timeService_ != nullptr) {
        status.rtcOk = timeService_->time().valid;
    }

    status.batteryLevel = batteryLevel_;
    status.charging = charging_;
    status.alertActive = alertReported();

    if (syncService_ != nullptr) {
        status.bleConnected = syncService_->connected();
        status.syncing = syncService_->syncing();
        status.pendingSegments = syncService_->logStats().segmentCount;
    }

    return status;
}

void App::goToNextMeasurementPage() {
    switch (state_.page) {
        case ScreenPage::Clock:
            state_.page = ScreenPage::Temperature;
            break;

        case ScreenPage::Temperature:
            state_.page = ScreenPage::HeartRate;
            break;

        case ScreenPage::HeartRate:
            state_.page = ScreenPage::SpO2;
            break;

        case ScreenPage::SpO2:
            state_.page = ScreenPage::Temperature;
            break;
    }

    state_.redrawRequested = true;
}

void App::goToClockPage() {
    state_.page = ScreenPage::Clock;
    state_.redrawRequested = true;
}

void App::log(const char* message) const {
    if (logger_ != nullptr) {
        logger_(message);
    }
}

BodyTemperature App::bodyTemperature() const {
    return temperatureEstimator_ != nullptr ? temperatureEstimator_->current() : BodyTemperature();
}

AlertStatus App::alertStatus() const {
    return alerts_ != nullptr ? alerts_->status() : AlertStatus();
}

// ======================================================
// On-device alerts
// ======================================================

void App::simulateVitals(const VitalSigns& vitals, const char* name, bool reported) {
    simulating_ = true;
    simulationReported_ = reported;
    simulatedVitals_ = vitals;
    state_.redrawRequested = true;

    char message[96];
    snprintf(
        message,
        sizeof(message),
        "Sim: %s vitals = %s",
        reported ? "REAL (live + CSV + ALERT)" : "SIM (device only)",
        name
    );
    log(message);
}

bool App::alertReported() const {
    return alertStatus().critical() && !(simulating_ && !simulationReported_);
}

HealthReading App::withSimulatedVitals(HealthReading reading) const {
    if (!simulating_ || !simulationReported_) {
        return reading;
    }

    // A preset without pulse/SpO2 (signal lost) reads as no finger on the sensor
    if (simulatedVitals_.heartRateValid) {
        reading.heartRate = simulatedVitals_.heartRate;
        reading.spo2 = simulatedVitals_.spo2Valid ? simulatedVitals_.spo2 : 0;
        reading.confidence = 99;
        reading.fingerStatus = 3;
        reading.bioValid = true;
    } else {
        reading.heartRate = 0;
        reading.spo2 = 0;
        reading.confidence = 0;
        reading.fingerStatus = 0;
        reading.bioValid = false;
    }

    return reading;
}

void App::stopVitalsSimulation() {
    simulating_ = false;
    simulationReported_ = false;
    state_.redrawRequested = true;
    log("Sim: off, using real readings");
}

void App::updateAlerts(uint32_t nowMs, const HealthReading& reading) {
    if (alerts_ == nullptr) {
        return;
    }

    const AlertStatus before = alerts_->status();

    alerts_->update(
        nowMs,
        simulating_ ? simulatedVitals_ : vitalSignsFrom(reading, bodyTemperature())
    );

    const AlertStatus& after = alerts_->status();

    // Redraw immediately when the level changes or the alarm turns on/off, without waiting for the draw cycle
    if (before.level != after.level || before.soundOn != after.soundOn) {
        state_.redrawRequested = true;
    }

    if (alarm_ != nullptr) {
        alarm_->setPattern(after.soundOn ? AlarmPattern::HighPriority : AlarmPattern::None);
        alarm_->update(nowMs);
    }
}
