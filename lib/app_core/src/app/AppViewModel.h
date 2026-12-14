#pragma once

#include "app/AppState.h"
#include "domain/BodyTemperature.h"
#include "domain/DeviceStatus.h"
#include "domain/HealthReading.h"
#include "domain/TimeInfo.h"
#include "services/AlertService.h"

// Data snapshot for the UI to draw one frame
struct AppViewModel {
    ScreenPage page = ScreenPage::Clock;
    TimeInfo time;
    HealthReading reading;
    BodyTemperature bodyTemperature;
    DeviceStatus status;
    AlertStatus alert;

    // Alert engine vitals are being simulated over Serial (devtools)
    bool vitalsSimulated = false;
    // ...and reported as real readings (live packet, CSV, ALERT flag) instead of SIM on the device only
    bool vitalsReported = false;
};
