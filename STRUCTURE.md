m5sticks3-health-device/
├── platformio.ini
├── .gitignore
├── README.md
│
├── include/
│   ├── AppConfig.h
│   ├── BoardPins.h
│   ├── BleConfig.h                     (*) UUID, tên quảng bá, MTU
│   └── BuildConfig.h
│
├── src/
│   └── main.cpp
│
├── lib/
│   ├── app_core/
│   │   └── src/
│   │       ├── app/
│   │       │   ├── App.h
│   │       │   ├── App.cpp
│   │       │   ├── AppState.h
│   │       │   ├── AppEvent.h
│   │       │   └── AppViewModel.h
│   │       │
│   │       ├── domain/
│   │       │   ├── HealthReading.h
│   │       │   ├── BodyTemperature.h       (*) trạng thái, ngưỡng, cờ nhiệt độ cơ thể
│   │       │   ├── EarlyWarning.h          (*) điểm cảnh báo sớm theo ngưỡng NEWS2
│   │       │   ├── MeasurementLog.h
│   │       │   ├── DeviceStatus.h
│   │       │   └── TimeInfo.h
│   │       │
│   │       ├── ports/
│   │       │   ├── ISensorProvider.h
│   │       │   ├── ITimeProvider.h
│   │       │   ├── IInputSource.h          (*)
│   │       │   ├── ILogRepository.h
│   │       │   ├── IConnectivity.h
│   │       │   ├── IConfigRepository.h     (*)
│   │       │   ├── IAlarmOutput.h          (*) còi báo động (thay cho IAlertService)
│   │       │   └── IDisplay.h
│   │       │
│   │       ├── protocol/                   (*)
│   │       │   ├── BleProtocol.h           mã hóa / giải mã gói BLE
│   │       │   └── BleProtocol.cpp
│   │       │
│   │       └── services/
│   │           ├── MeasurementService.h
│   │           ├── MeasurementService.cpp
│   │           ├── BodyTemperatureEstimator.h   (*)
│   │           ├── BodyTemperatureEstimator.cpp (*)
│   │           ├── TimeService.h
│   │           ├── TimeService.cpp
│   │           ├── LogService.h
│   │           ├── LogService.cpp
│   │           ├── SyncService.h
│   │           ├── SyncService.cpp
│   │           ├── AlertService.h           (*) lọc theo thời gian, tạm tắt còi
│   │           └── AlertService.cpp         (*)
│   │
│   ├── sticks3_platform/
│   │   └── src/
│   │       ├── board/
│   │       │   ├── StickS3Board.h
│   │       │   ├── StickS3Board.cpp
│   │       │   ├── I2cBusManager.h         (*)
│   │       │   └── I2cBusManager.cpp       (*)
│   │       │
│   │       ├── sensors/
│   │       │   ├── MockSensorProvider.h
│   │       │   ├── MockSensorProvider.cpp
│   │       │   ├── SenSensorProvider.h
│   │       │   ├── SenSensorProvider.cpp
│   │       │   ├── Max30205Provider.h
│   │       │   └── Max30205Provider.cpp
│   │       │
│   │       ├── time/
│   │       │   ├── RtcTimeProvider.h
│   │       │   ├── NtpTimeProvider.h
│   │       │   └── UptimeProvider.h
│   │       │
│   │       ├── connectivity/
│   │       │   ├── WiFiManager.h
│   │       │   ├── WiFiManager.cpp
│   │       │   ├── BleManager.h
│   │       │   └── BleManager.cpp
│   │       │
│   │       ├── storage/
│   │       │   ├── LittleFsLogRepository.h
│   │       │   ├── LittleFsLogRepository.cpp
│   │       │   ├── PreferencesConfigRepository.h
│   │       │   └── PreferencesConfigRepository.cpp
│   │       │
│   │       └── alert/
│   │           ├── StickS3Alarm.h          (*) còi trên loa có sẵn (M5.Speaker)
│   │           └── StickS3Alarm.cpp        (*)
│   │
│   ├── devtools/                       (*) chỉ build khi VC_ENABLE_DEVTOOLS
│   │   └── src/
│   │       ├── SerialMirror.h / .cpp       mirror canvas qua Serial (gói v2)
│   │       ├── SerialRemote.h / .cpp       lệnh Serial -> AppEvent (nút ảo)
│   │       ├── TelemetryPrinter.h / .cpp   log số liệu + dòng @DATA
│   │       └── VitalsPresets.h             (*) tình huống giả lập cho bộ cảnh báo (phím 0–8)
│   │
│   └── ui/
│       └── src/
│           ├── UiController.h
│           ├── UiController.cpp
│           ├── Theme.h
│           ├── assets/
│           │   ├── Icons.h
│           │   └── Fonts.h
│           └── screens/
│               ├── Screen.h                (*)
│               ├── BootScreen.h
│               ├── HomeScreen.h
│               ├── MeasuringScreen.h       (dùng chung cho Temperature / HeartRate / SpO2)
│               ├── AlertScreen.h           (*) màn hình báo động CRITICAL
│               ├── ResultScreen.h
│               ├── ConnectionScreen.h
│               ├── SettingsScreen.h
│               └── DiagnosticScreen.h
│
├── tools/                              (*) công cụ chạy trên máy tính
│   ├── vc_protocol.py                  giao thức frame / @DATA dùng chung
│   ├── vc_simulator.py                 app Tkinter: mirror màn hình + nút A/B ảo
│   ├── canvas_capture.py               Serial monitor + chụp PNG
│   ├── ble_client.py                   client BLE (bleak): scan / live / settime / sync
│   └── requirements.txt
│
├── docs/                               (*)
│   ├── BLE_PROTOCOL.md                 giao thức BLE cho nhóm app Flutter
│   ├── HARDWARE.md                     linh kiện, cấu tạo tầng, sơ đồ chân
│   └── hardware/                       hình SVG của HARDWARE.md
│
└── test/
    ├── test_app_state/
    ├── test_time_epoch/                (*)
    ├── test_measurement_log/           (*)
    ├── test_sample_quality/            (*)
    ├── test_body_temperature/          (*)
    ├── test_ble_protocol/              (*)
    ├── test_log_service/               (*)
    ├── test_sync_service/              (*)
    ├── test_early_warning/             (*)
    ├── test_alert_service/             (*)
    ├── test_time_service/
    └── test_measurement_service/

---

## Ghi chú

`(*)` là phần bổ sung so với cấu trúc ban đầu:

- **`ports/IInputSource.h`**: nút thật (`StickS3Board`) và lệnh Serial từ simulator (`SerialRemote`) đều sinh ra `AppEvent` qua cùng một port. Nhờ vậy `App` không phân biệt được nút thật với nút ảo.
- **`board/I2cBusManager`**: RTC (Grove G9/G10) và Hat2 (G7/G6) dùng chung `Wire`, nên cần chuyển bus trước mỗi lần đọc. Các provider dùng chung một instance.
- **`screens/Screen.h`**: lớp cơ sở của các screen, chứa các hàm vẽ header (tiêu đề, Bluetooth, pin) và footer dùng chung.
- **`MeasuringScreen`**: một lớp có tham số `Metric` thay cho ba trang đo riêng, vì Heart Rate và SpO2 gần như trùng code.
- **`lib/devtools/`**: công cụ phát triển (mirror, nút ảo, `@DATA`), tách khỏi `ui` và `sticks3_platform` để bản build cho sản phẩm có thể tắt bằng `VC_ENABLE_DEVTOOLS=0`.
- **`tools/`**: script Python chạy trên máy tính, không build vào firmware.
- **`ports/ISensorProvider.h`** có thêm `reportStatus(DeviceStatus&)`, để mỗi cảm biến tự báo trạng thái của mình (SEN đã khởi tạo chưa, lần đọc MAX gần nhất có thành công không).

- **`protocol/BleProtocol`**: mã hóa/giải mã gói BLE nằm trong `app_core`, không phụ thuộc NimBLE, để test được trên máy tính. `BleManager` chỉ truyền byte.
- **`ports/IConfigRepository.h`**: cấu hình lưu bền (hiện là múi giờ), do `PreferencesConfigRepository` lưu trong NVS.
- **`docs/`**: tài liệu cho nhóm khác (app điện thoại).
- **Cảnh báo:** `EarlyWarning.h` tính điểm (hàm thuần), `AlertService` lọc theo thời gian và quản lý tạm tắt còi, cả hai test được trên máy tính. Phần cứng chỉ có `IAlarmOutput` (phát mẫu âm), nên `ports/IAlertService.h` ban đầu được thay bằng `IAlarmOutput.h`.

Hiện mới có những phần mà code đang dùng. Các file còn lại trong cây trên (WiFi/NTP, Settings/Connection/Diagnostic/Result screen, MockSensorProvider, `test_time_service`, `test_measurement_service`) sẽ thêm ở các đợt sau.