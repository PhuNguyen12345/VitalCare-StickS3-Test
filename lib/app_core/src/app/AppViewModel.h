#pragma once

#include "app/AppState.h"
#include "domain/BodyTemperature.h"
#include "domain/DeviceStatus.h"
#include "domain/HealthReading.h"
#include "domain/TimeInfo.h"
#include "services/AlertService.h"

// Snapshot dữ liệu để UI vẽ một frame
struct AppViewModel {
    ScreenPage page = ScreenPage::Clock;
    TimeInfo time;
    HealthReading reading;
    BodyTemperature bodyTemperature;
    DeviceStatus status;
    AlertStatus alert;

    // Chỉ số của bộ cảnh báo đang được giả lập qua Serial (devtools)
    bool vitalsSimulated = false;
};
