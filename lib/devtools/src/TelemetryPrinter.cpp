#include "TelemetryPrinter.h"

#if VC_ENABLE_DEVTOOLS

TelemetryPrinter::TelemetryPrinter(Print& out, uint32_t intervalMs)
    : out_(out), intervalMs_(intervalMs) {}

void TelemetryPrinter::begin(uint32_t nowMs) {
    lastPrintMs_ = nowMs;
}

void TelemetryPrinter::update(uint32_t nowMs, const AppViewModel& model, bool mirrorEnabled) {
    if (nowMs - lastPrintMs_ < intervalMs_) {
        return;
    }

    lastPrintMs_ = nowMs;

    printReadable(model);
    printData(model, mirrorEnabled);
}

void TelemetryPrinter::printReadable(const AppViewModel& model) {
    out_.print("RTC: ");

    if (model.time.valid) {
        out_.printf(
            "%02d:%02d:%02d",
            model.time.hour,
            model.time.minute,
            model.time.second
        );
    } else {
        out_.print("ERROR");
    }

    out_.print(" | Temp: ");

    if (model.reading.temperatureValid) {
        out_.print(model.reading.temperatureC, 2);
        out_.print(" C");
    } else {
        out_.print("ERROR");
    }

    out_.print(" | Body: ");

    if (model.bodyTemperature.hasEstimate()) {
        out_.print(model.bodyTemperature.bodyC, 2);
        out_.print(" C");
    } else {
        out_.print(bodyTemperatureStateName(model.bodyTemperature.state));
    }

    out_.print(" | HR: ");
    out_.print(model.reading.heartRate);

    out_.print(" | SpO2: ");
    out_.print(model.reading.spo2);

    out_.print(" | Confidence: ");
    out_.print(model.reading.confidence);

    out_.print(" | Finger status: ");
    out_.println(model.reading.fingerStatus);
}

void TelemetryPrinter::printData(const AppViewModel& model, bool mirrorEnabled) {
    const HealthReading& reading = model.reading;

    out_.print("@DATA rtc=");

    if (model.time.valid) {
        out_.printf(
            "%02d:%02d:%02d",
            model.time.hour,
            model.time.minute,
            model.time.second
        );
    } else {
        out_.print("err");
    }

    out_.print(" temp=");

    if (reading.temperatureValid) {
        out_.print(reading.temperatureC, 2);
    } else {
        out_.print("err");
    }

    out_.print(" body=");

    if (model.bodyTemperature.hasEstimate()) {
        out_.print(model.bodyTemperature.bodyC, 2);
    } else {
        out_.print("err");
    }

    out_.printf(
        " tstate=%s tcal=%d",
        bodyTemperatureStateName(model.bodyTemperature.state),
        model.bodyTemperature.calibrated ? 1 : 0
    );

    if (model.status.senInitialized && reading.bioValid) {
        out_.printf(
            " hr=%u spo2=%u conf=%u status=%u",
            reading.heartRate,
            reading.spo2,
            reading.confidence,
            reading.fingerStatus
        );
    } else {
        out_.print(" hr=err spo2=err conf=err status=err");
    }

    if (model.status.batteryLevel == DeviceStatus::BATTERY_UNKNOWN) {
        out_.print(" bat=err");
    } else {
        out_.printf(" bat=%u", model.status.batteryLevel);
    }

    out_.printf(
        " alert=%s ews=%u sound=%d sim=%d",
        alertLevelName(model.alert.level),
        model.alert.score.total,
        model.alert.soundOn ? 1 : 0,
        // 0 = off, 1 = SIM (device only), 2 = reported as real readings
        model.vitalsReported ? 2 : (model.vitalsSimulated ? 1 : 0)
    );

    out_.printf(
        " chg=%d sen=%d ble=%d sync=%d logseg=%u page=%s mirror=%d\n",
        model.status.charging ? 1 : 0,
        model.status.senInitialized ? 1 : 0,
        model.status.bleConnected ? 1 : 0,
        model.status.syncing ? 1 : 0,
        model.status.pendingSegments,
        screenPageName(model.page),
        mirrorEnabled ? 1 : 0
    );
}

#endif
