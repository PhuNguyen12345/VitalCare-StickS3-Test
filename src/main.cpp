#include <Arduino.h>
#include <Wire.h>

#include "AppConfig.h"
#include "BleConfig.h"
#include "BoardPins.h"
#include "BuildConfig.h"

#include "app/App.h"
#include "services/AlertService.h"
#include "services/BodyTemperatureEstimator.h"
#include "services/LogService.h"
#include "services/MeasurementService.h"
#include "services/SyncService.h"
#include "services/TimeService.h"

#include "alert/StickS3Alarm.h"
#include "board/I2cBusManager.h"
#include "board/StickS3Board.h"
#include "connectivity/BleManager.h"
#include "sensors/Max30205Provider.h"
#include "sensors/SenSensorProvider.h"
#include "storage/LittleFsLogRepository.h"
#include "storage/PreferencesConfigRepository.h"
#include "time/RtcTimeProvider.h"

#include "UiController.h"

#if VC_ENABLE_DEVTOOLS
#include "SerialMirror.h"
#include "SerialRemote.h"
#include "TelemetryPrinter.h"
#include "VitalsPresets.h"
#endif

// ======================================================
// Hardware
// ======================================================

StickS3Board board;

I2cBusManager i2cBus(
    Wire,
    AppConfig::I2C_FREQUENCY,
    AppConfig::I2C_TIMEOUT_MS
);

SenSensorProvider senSensor(
    i2cBus,
    BoardPins::HAT_SDA,
    BoardPins::HAT_SCL,
    BoardPins::SEN_RESET,
    BoardPins::SEN_MFIO
);

Max30205Provider maxSensor(
    i2cBus,
    BoardPins::HAT_SDA,
    BoardPins::HAT_SCL,
    BoardPins::MAX_ADDRESS
);

RtcTimeProvider rtc(
    i2cBus,
    BoardPins::RTC_SDA,
    BoardPins::RTC_SCL,
    BoardPins::RTC_ADDRESS
);

PreferencesConfigRepository configRepository;

LittleFsLogRepository logRepository(
    AppConfig::LOG_SEGMENT_MAX_BYTES,
    AppConfig::LOG_RESERVE_BYTES
);

BleManager ble(
    BleConfig::NAME_PREFIX,
    {
        BleConfig::SERVICE_UUID,
        BleConfig::LIVE_UUID,
        BleConfig::CONTROL_UUID,
        BleConfig::SYNC_UUID,
        BleConfig::STATUS_UUID
    },
    BleConfig::PREFERRED_MTU
);

StickS3Alarm alarmOutput(
    AppConfig::ALARM_VOLUME_BATTERY,
    AppConfig::ALARM_VOLUME_USB
);

// ======================================================
// Application
// ======================================================

MeasurementService measurementService;

TimeService timeService(
    rtc,
    &configRepository,
    AppConfig::RTC_INTERVAL,
    AppConfig::DEFAULT_TZ_MINUTES
);

// Calibrated temperature offset stored in NVS
BodyTemperatureEstimator bodyTemperature(&configRepository);

LogService logService(
    logRepository,
    AppConfig::LOG_SAMPLE_INTERVAL,
    AppConfig::LOG_WINDOW
);

SyncService syncService(
    ble,
    logRepository,
    timeService,
    AppConfig::BLE_LIVE_INTERVAL,
    AppConfig::BLE_STATUS_INTERVAL,
    AppConfig::BLE_SYNC_ACK_TIMEOUT
);

// On-device alerts using NEWS2 thresholds (docs/PLAN_POWER_AND_MODES.md, section 7)
AlertService alertService;

App app(
    &timeService,
    &measurementService,
    &logService,
    &syncService,
    &bodyTemperature
);

UiController ui(M5.Display);

uint32_t lastDisplayUpdate = 0;
uint32_t lastBatteryRead = 0;

void logLine(const char* message) {
    Serial.println(message);
}

// ======================================================
// Development tools (mirror, Serial commands, @DATA)
// ======================================================

#if VC_ENABLE_DEVTOOLS
SerialMirror mirror(Serial);
SerialRemote remote(Serial, mirror);
TelemetryPrinter telemetry(Serial, AppConfig::SERIAL_INTERVAL);
#endif

// ======================================================
// Setup
// ======================================================

void setup() {
    board.begin(
        AppConfig::SERIAL_BAUD,
        AppConfig::DISPLAY_ROTATION,
        AppConfig::DISPLAY_BRIGHTNESS,
        AppConfig::BUTTON_HOLD_MS
    );

    if (!ui.begin(AppConfig::CANVAS_WIDTH, AppConfig::CANVAS_HEIGHT)) {
        Serial.println("Cannot allocate canvas");
    }

#if VC_ENABLE_DEVTOOLS
    ui.setFrameListener(&mirror);
    remote.setTestPatternHandler([]() { ui.showTestPattern(); });

    // Key '0': stop simulation; '1'..'8': scenarios in VitalsPresets.h (SIM, or reported with Shift)
    remote.setSimulationHandler([](char key, bool reported) {
        if (key == '0') {
            app.stopVitalsSimulation();
            return;
        }

        VitalSigns vitals;
        const char* name = nullptr;

        if (findVitalsPreset(key, vitals, name)) {
            app.simulateVitals(vitals, name, reported);
        }
    });
#endif

    ui.showBoot();

    Serial.printf("Boot: reset reason = %s\n", StickS3Board::resetReason());

    app.setLogger(logLine);
    app.setAlerts(&alertService, &alarmOutput);
    alertService.setLogger(logLine);
    syncService.setLogger(logLine);
    syncService.setTemperatureEstimator(&bodyTemperature);

    configRepository.begin();
    logRepository.begin();
    syncService.begin();

    app.setBattery(board.batteryLevel(), board.isCharging());
    alarmOutput.setOnUsbPower(board.isCharging());

    // Initialize the SEN-15219 first, then the MAX30205
    measurementService.addSource(senSensor, AppConfig::BIO_INTERVAL);
    measurementService.addSource(maxSensor, AppConfig::TEMPERATURE_INTERVAL);

    app.begin(millis());

    // Hardware diagnostics: wiring and power of the sensor cluster on Hat2.
    // Runs after sensor initialization: the MAX32664 (SEN-15219) only responds on I2C
    // once it has been put into application mode via the RST/MFIO pins
    const uint8_t hatAddresses[] = {BoardPins::MAX_ADDRESS, BoardPins::SEN_ADDRESS};

    i2cBus.check(
        "Hat2",
        BoardPins::HAT_SDA,
        BoardPins::HAT_SCL,
        hatAddresses,
        sizeof(hatAddresses)
    );

    // Show the clock by default
    app.consumeRedrawRequest();
    ui.render(app.viewModel());

#if VC_ENABLE_DEVTOOLS
    Serial.println("Commands: n/c=click A/B, N/C=hold A/B, M/m=mirror on/off, s=capture, a=auto capture, t=test pattern");
    Serial.println("Alert sim: 0=off, 1=normal, 2=warning, 3=SpO2 90, 4=SpO2 84, 5=EWS 5, 6=T34.8 uncal, 7=worse, 8=no signal");
    telemetry.begin(millis());
#endif

    lastDisplayUpdate = millis();
}

// ======================================================
// Loop
// ======================================================

void loop() {
    board.update();

    // Physical buttons and simulator commands both become AppEvents
    AppEvent event;

    while (board.poll(event)) {
        app.handleEvent(event);
    }

#if VC_ENABLE_DEVTOOLS
    while (remote.poll(event)) {
        app.handleEvent(event);
    }
#endif

    uint32_t now = millis();

    if (now - lastBatteryRead >= AppConfig::BATTERY_INTERVAL) {
        lastBatteryRead = now;

        bool charging = board.isCharging();
        app.setBattery(board.batteryLevel(), charging);
        alarmOutput.setOnUsbPower(charging);
    }

    app.update(now);

    // Redraw immediately on page change, otherwise on the periodic cycle
    if (
        app.consumeRedrawRequest() ||
        now - lastDisplayUpdate >= AppConfig::DISPLAY_INTERVAL
    ) {
        lastDisplayUpdate = now;
        ui.render(app.viewModel());
    }

#if VC_ENABLE_DEVTOOLS
    telemetry.update(now, app.viewModel(), mirror.mirrorEnabled());
#endif

    delay(10);
}
