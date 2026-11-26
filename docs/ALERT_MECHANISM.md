# Cơ chế cảnh báo trên phần cứng VitalCare IoMT

> Tài liệu tham chiếu hiện trạng firmware (nhánh `hieu/iomt_v1`, commit `21ac7a2`) và danh sách đề xuất bổ sung chức năng.

---

## 1. Tổng quan kiến trúc

```
SensorManager ──► EWSEngine::evaluate() ──► EWSResult {score, level}
  (HR, SpO2,          (main.cpp:565)                │
   Core Temp)                                       ├──► DisplayManager.update()  → banner / modal CRITICAL_ALERT
                                                    ├──► AudioAlarm.update()      → còi SOS (chỉ CRITICAL)
                                                    ├──► BleLivePacket            → cờ ALERT + ewsScore + alertLevel
                                                    └──► CsvRecord (cửa sổ 10s)   → cờ ALERT + maxEwsScore, urgent flush
```

| Thành phần | File | Vai trò |
|---|---|---|
| EWS Engine | `src/algorithms/ews_engine.cpp` | Tính điểm từng chỉ số và phân mức cảnh báo |
| Display Manager | `src/ui/display_manager.cpp` | Đổi màu banner, chuyển sang modal nguy kịch, giữ cờ tắt còi |
| Audio Alarm | `src/audio/audio_alarm.cpp` | Phát còi qua ES8311 + FM8002E (I2S), dự phòng bằng PWM |
| Main loop | `src/main.cpp` | Điều phối chu kỳ, đánh thức màn hình, đóng gói BLE và CSV |
| Kiểu dữ liệu | `include/types.h` | `AlertLevel`, `EWSResult`, `BleSampleFlags::ALERT` |

**Chu kỳ đánh giá:** 500ms khi màn hình bật (`UI_UPDATE_INTERVAL_MS`), 1000ms khi màn hình ngủ.

---

## 2. Thuật toán tính điểm EWS

### 2.1. Bảng điểm hiện tại

| Chỉ số | 0 điểm | 1 điểm | 2 điểm | 3 điểm |
|---|---|---|---|---|
| **HR** (bpm) | 51 – 100 | 40 – 50 hoặc 101 – 114 | 115 – 130 | < 40 hoặc > 130 |
| **SpO2** (%) | ≥ 96 | 94 – 95 | 92 – 93 | ≤ 91 |
| **Nhiệt lõi** (°C) | 35.5 – 37.7 | 34.0 – 35.4 hoặc 37.8 – 38.4 | 32.0 – 33.9 hoặc 38.5 – 39.4 | ≥ 39.5 |

Trường hợp đặc biệt:
- `hr <= 0` hoặc `spo2 <= 0`: điểm thành phần = 0 (coi như chưa có dữ liệu).
- `coreTemp < 32.0`: điểm = 0 (coi như cảm biến chưa ổn định hoặc chưa tiếp xúc da).
- `!fingerDetected` hoặc `hr == 0 && spo2 == 0`: trả về `NO_PATIENT`.

### 2.2. Phân mức cảnh báo

| Tổng điểm | `AlertLevel` | Tiêu đề hiển thị | Màu |
|---|---|---|---|
| (không đeo) | `NO_PATIENT` (0) | CHỜ ĐEO THIẾT BỊ | Xám chờ |
| 0 | `NORMAL` (1) | TÌNH TRẠNG ỔN ĐỊNH | Xanh lục |
| 1 – 2 | `WARNING` (2) | CẦN THEO DÕI | Hổ phách |
| ≥ 3 | `CRITICAL` (3) | CẢNH BÁO NGUY HIỂM! | Đỏ |

---

## 3. Hành vi theo từng mức

| Mức | Màn hình | Còi | BLE (`live` 16B) | Lưu trữ CSV |
|---|---|---|---|---|
| NO_PATIENT | Banner chờ | Tắt | `BIO_INVALID` | Bỏ qua cửa sổ nếu `hrCount == 0` |
| NORMAL | Banner xanh | Tắt | `ewsScore = 0` | Ghi bình thường (RAM 60s rồi xuống Flash) |
| WARNING | Banner hổ phách | **Không kêu** | Cờ `ALERT` (0x10), `ewsScore`, `alertLevel` | Cờ `ALERT`. Nếu EWS ≥ 2 thì **ghi ngay xuống Flash** (`urgentFlush`) |
| CRITICAL | Tự đánh thức màn hình, chuyển sang modal `CRITICAL_ALERT` | **Còi SOS** | Như WARNING, `alertLevel = 3` | Như WARNING + ghi ngay xuống Flash |

### 3.1. Modal nguy kịch (`ScreenMode::CRITICAL_ALERT`)
- Kích hoạt trong `DisplayManager::update()` (`display_manager.cpp:1445`) khi `level == CRITICAL && !_criticalSilenced`.
- Nếu màn hình đang ngủ hoặc giảm sáng thì gọi `wakeUp()`. `main.cpp:570` cũng gọi thêm `wakeScreenOnInteraction()`.
- Hiển thị 3 thẻ SpO2 / HR / Nhiệt độ và tiêu đề `CẢNH BÁO NGUY KỊCH (EWS: n)`.
- Khi còn cảnh báo chưa xác nhận, màn hình không tự giảm sáng hay ngủ (`main.cpp:347`).
- Khi EWS < 3: tự xóa `_criticalSilenced` và quay về màn hình trước đó (`_prevNormalMode`).

### 3.2. Còi báo (`AudioAlarm`)

| Thuộc tính | Giá trị |
|---|---|
| Điều kiện kêu | `screenMode == CRITICAL_ALERT && !isCriticalSilenced()` |
| Phần cứng chính | Codec ES8311 (I2C 0x18) → I2S (MCLK 4, BCLK 5, DOUT 6, LRCK 7) → ampli FM8002E (GPIO 1, kéo LOW để bật) |
| Dự phòng | PWM `ledc` kênh 0 trên GPIO 4 (khi không tìm thấy codec, ví dụ trên Wokwi) |
| Dạng sóng | Sóng vuông PCM 16-bit, 16kHz, biên độ ±10000 |
| Mẫu âm | 10 pha × 120ms = chu kỳ 1.2s: 3 tiếng 960Hz (pha 0, 2, 4) và 2 tiếng 770Hz (pha 6, 8), mỗi tiếng 90ms |
| Tiết kiệm điện | `enterStandby()`: tắt ampli, mute DAC, hạ nguồn analog, dừng clock ES8311, `i2s_stop()` |

### 3.3. Xác nhận / tắt còi
- Thao tác nào sau đây cũng tắt còi ngay (`acknowledgeCriticalAlert()`):
  - Chạm (TAP) bất kỳ vị trí nào (`main.cpp:219`)
  - Vuốt trái/phải (`nextScreen()` / `prevScreen()`)
  - Nhấn ngắn nút BOOT (GPIO 0)
- Sau khi tắt: `_criticalSilenced = true`, quay về màn hình trước. Cờ này **chỉ được xóa khi EWS < 3**.

---

## 4. Các vấn đề của firmware hiện tại

| # | Mức độ | Vấn đề | Vị trí | Hệ quả |
|---|---|---|---|---|
| 1 | Cao | Không lọc theo thời gian: chỉ 1 mẫu EWS ≥ 3 là còi kêu ngay | `display_manager.cpp:1445` | Báo động giả khi cổ tay lỏng hoặc SpO2 bị nhiễu trong thoáng chốc |
| 2 | Cao | Đã tắt còi thì không kêu lại, kể cả khi bệnh nhân xấu thêm | `display_manager.cpp:1452` | Bỏ sót tình trạng xấu đi (EWS 3 lên 7 vẫn im lặng) |
| 3 | Trung bình | Chạm hoặc vuốt bất kỳ đều tắt còi | `main.cpp:219`, `display_manager.cpp:110,119` | Tắt còi do vô tình (chạm tay áo, va chạm) |
| 4 | Trung bình | `outputTone()` chặn vòng lặp ~90ms (`i2s_write` với `portMAX_DELAY` hoặc `delay(90)`) | `audio_alarm.cpp:171,184` | Cảm biến, cảm ứng, BLE bị trễ trong lúc báo động |
| 5 | Thấp | `return 3` (hạ thân nhiệt nặng) không bao giờ chạy tới vì `< 32°C` đã trả về 0 | `ews_engine.cpp:22,30` | Nhánh code chết, dễ gây hiểu nhầm |
| 6 | Thấp | Ngưỡng HR / nhiệt độ không khớp NEWS2 chuẩn | `ews_engine.cpp` | Cần ghi rõ là "EWS tùy biến" nếu không chỉnh theo NEWS2 |
| 7 | Thấp | Đọc lại CSV thì điểm EWS chỉ dựng được thành 0 hoặc 2 (từ cờ `ALERT`) | `storage_manager.cpp:84` | Lịch sử sau khi khởi động lại không phân biệt WARNING với CRITICAL |
| 8 | Thấp | Không có cảnh báo pin yếu dù có `BatteryInfo.isLow` | `types.h` | Thiết bị có thể tắt giữa phiên theo dõi mà không báo trước |
| 9 | Thấp | WARNING không có tín hiệu âm thanh hay rung | `audio_alarm.cpp:211` | Người dùng không để ý nếu không nhìn màn hình |

### Tham chiếu NEWS2 (Royal College of Physicians, 2017)

| Chỉ số | 3 | 2 | 1 | 0 | 1 | 2 | 3 |
|---|---|---|---|---|---|---|---|
| HR | ≤ 40 | – | 41–50 | 51–90 | 91–110 | 111–130 | ≥ 131 |
| SpO2 (Scale 1) | ≤ 91 | 92–93 | 94–95 | ≥ 96 | | | |
| Nhiệt độ | ≤ 35.0 | – | 35.1–36.0 | 36.1–38.0 | 38.1–39.0 | ≥ 39.1 | – |

> NEWS2 còn có nhịp thở, huyết áp tâm thu, mức ý thức và oxy hỗ trợ. Thiết bị hiện chỉ đo được 3 chỉ số. NEWS2 cũng quy định **một chỉ số đơn lẻ đạt 3 điểm** là mức "red score", cần phản ứng khẩn. Firmware hiện tại đã đạt được điều này gián tiếp vì tổng ≥ 3 là CRITICAL.

---

## 5. Đề xuất bổ sung chức năng

Thứ tự ưu tiên: **P1** (an toàn, nên làm trước), **P2** (trải nghiệm), **P3** (mở rộng).

### P1-1. Bộ lọc xác nhận theo thời gian (alarm debounce)
Chỉ chuyển sang CRITICAL khi điều kiện kéo dài liên tục, và chỉ thoát khi đã ổn định một khoảng thời gian (có độ trễ).

```cpp
// config.h
constexpr uint32_t ALERT_CONFIRM_MS   = 8000;   // EWS >= 3 liên tục 8s mới báo động
constexpr uint32_t ALERT_CLEAR_MS     = 15000;  // EWS < 3 liên tục 15s mới thoát báo động
constexpr uint8_t  ALERT_MIN_CONF     = 50;     // Bỏ qua mẫu có độ tin cậy < 50%

// AlertManager (module mới, ví dụ src/algorithms/alert_manager.*)
AlertLevel AlertManager::filter(const EWSResult& raw, int confidence, uint32_t now) {
    if (confidence < ALERT_MIN_CONF) return _stableLevel;      // Giữ nguyên mức cũ
    if (raw.level == AlertLevel::CRITICAL) {
        if (_critSince == 0) _critSince = now;
        _clearSince = 0;
        if (now - _critSince >= ALERT_CONFIRM_MS) _stableLevel = AlertLevel::CRITICAL;
    } else {
        _critSince = 0;
        if (_stableLevel == AlertLevel::CRITICAL) {
            if (_clearSince == 0) _clearSince = now;
            if (now - _clearSince >= ALERT_CLEAR_MS) _stableLevel = raw.level;
        } else {
            _stableLevel = raw.level;
        }
    }
    return _stableLevel;
}
```

**Ngoại lệ an toàn:** với giá trị cực đoan (ví dụ SpO2 ≤ 85, HR < 35 hoặc > 160) có thể bỏ qua thời gian chờ để báo ngay.

### P1-2. Tắt còi có thời hạn (audio pause) và kêu lại khi xấu đi
- Tắt còi chỉ tạm dừng âm thanh trong `ALARM_SILENCE_MS` (ví dụ 120s). Modal và đèn báo vẫn giữ.
- Kêu lại ngay nếu `ews.score > scoreAtSilence` (bệnh nhân xấu đi).

```cpp
constexpr uint32_t ALARM_SILENCE_MS = 120000;

void DisplayManager::acknowledgeCriticalAlert(int currentScore) {
    _silencedAt       = millis();
    _scoreAtSilence   = currentScore;
    _criticalSilenced = true;
}

bool DisplayManager::isCriticalSilenced(int currentScore) const {
    if (!_criticalSilenced) return false;
    if (millis() - _silencedAt >= ALARM_SILENCE_MS) return false;  // Hết thời gian tạm dừng
    if (currentScore > _scoreAtSilence) return false;              // Bệnh nhân xấu đi
    return true;
}
```

- Hiển thị đếm ngược trên modal, ví dụ `Đã tạm tắt còi • 1:45`.

### P1-3. Xác nhận có chủ đích (tránh tắt nhầm)
- Bỏ chuyện vuốt hay chạm bất kỳ đều tắt còi.
- Chỉ tắt khi **nhấn giữ ≥ 1.5s** vào nút "TẮT CÒI" vẽ trên modal, hoặc giữ nút BOOT ≥ 1s (phân biệt với giữ 2.5s để tắt nguồn).
- Có thanh tiến trình khi đang giữ để người dùng biết.

### P1-4. Phát âm không chặn vòng lặp
Phương án khuyến nghị: chạy âm thanh trong một FreeRTOS task riêng.

```cpp
// audio_alarm.cpp
void AudioAlarm::startTask() {
    xTaskCreatePinnedToCore(audioTask, "alarm", 4096, this, 2, &_task, 0); // Core 0, loop() chạy Core 1
}
void AudioAlarm::audioTask(void* arg) {
    auto* self = static_cast<AudioAlarm*>(arg);
    for (;;) {
        if (self->_requestPlay) self->playPatternStep();   // i2s_write chặn ở đây, không ảnh hưởng loop()
        else { self->stop(); vTaskDelay(pdMS_TO_TICKS(50)); }
    }
}
// loop(): chỉ đặt cờ
audioAlarm.setActive(isCrit && !isSilenced);   // std::atomic<bool> _requestPlay
```

Phương án nhẹ hơn: ghi trước một chu kỳ PCM vào DMA buffer lớn và dùng `i2s_write` với timeout = 0.

### P2-1. Âm báo cho mức WARNING (ưu tiên trung bình)
- Theo IEC 60601-1-8, cảnh báo mức trung bình là **3 tiếng bíp, lặp lại mỗi khoảng 15–30s**, nhẹ hơn mức cao.
- Có thể bật/tắt trong màn hình cài đặt hoặc qua lệnh BLE.

```cpp
enum class AlarmPattern : uint8_t { NONE, MEDIUM_PRIORITY, HIGH_PRIORITY, LOW_BATTERY };
void AudioAlarm::setPattern(AlarmPattern p);
```

### P2-2. Chỉnh mẫu âm cho đúng IEC 60601-1-8 (mức cao)
- Mức cao chuẩn: **10 xung** theo nhóm `3 – 2 – 3 – 2`, khoảng cách xung ~100–150ms, nghỉ ≥ 2.5s giữa các chu kỳ, lặp lại tối đa mỗi 15s.
- Hiện tại là 3 + 2 xung, chu kỳ 1.2s (dày hơn chuẩn, dễ gây khó chịu). Nên cập nhật comment cho khớp với cài đặt thực tế.

### P2-3. Cảnh báo pin yếu
| Ngưỡng | Hành vi |
|---|---|
| ≤ 20% (`isLow`) | Biểu tượng pin đỏ + 1 tiếng bíp mỗi 5 phút |
| ≤ 10% | Banner "PIN YẾU – CẮM SẠC" + 2 tiếng bíp mỗi 60s, ghi ngay bộ đệm RAM xuống Flash |
| ≤ 5% | Ghi Flash, gửi gói `status` cuối, tự tắt nguồn |

Thêm bit `LOW_BATTERY = 0x10` vào `BleStatusFlags` để app Flutter hiển thị.

### P2-4. Cảnh báo mất tiếp xúc khi đang theo dõi
- Nếu `patientDetected` chuyển từ true sang false trong lúc đang ở WARNING/CRITICAL, phát cảnh báo mức thấp "MẤT TÍN HIỆU" sau 10s.
- Lý do: tháo thiết bị hoặc tuột ra trong lúc nguy kịch không được tự động xóa báo động một cách im lặng.

### P3-1. Đồng bộ sự kiện cảnh báo qua BLE
- Thêm characteristic `alert` (notify) hoặc gói sự kiện riêng, gửi ngay khi mức thay đổi, không chờ chu kỳ `live` 1s:

```cpp
#pragma pack(push, 1)
struct BleAlertEvent {          // 12 bytes
    uint32_t epochUtc;
    uint8_t  eventType;         // 0=RAISED, 1=SILENCED, 2=CLEARED, 3=ESCALATED
    uint8_t  level;             // AlertLevel
    uint8_t  ewsScore;
    uint8_t  hrScore;           // Điểm thành phần để app biết nguyên nhân
    uint8_t  spo2Score;
    uint8_t  tempScore;
    uint16_t seq;
};
#pragma pack(pop)
```

- Cho phép app gửi lệnh tắt còi từ xa: opcode `ACK_ALERT = 0x06` trên characteristic `control`.
- Cập nhật `BLE_PROTOCOL.md` tương ứng.

### P3-2. Lưu nhật ký sự kiện cảnh báo
- File riêng `/alerts.csv` trên LittleFS: `ts,event,level,ews,hr,spo2,t100`.
- Ghi đúng điểm EWS thật vào CSV (thêm cột `ews` vào định dạng `#v2` hoặc bump lên `#v3`) để sửa vấn đề #7.

### P3-3. Ngưỡng có thể cấu hình
- Lưu bảng ngưỡng trong NVS (`Preferences`), cho phép app ghi qua BLE (ví dụ bệnh nhân COPD dùng SpO2 Scale 2 của NEWS2: mục tiêu 88–92%).
- Giữ bảng mặc định trong `config.h` làm giá trị dự phòng.

### P3-4. Trả về điểm thành phần trong `EWSResult`
```cpp
struct EWSResult {
    int score;
    int hrScore, spo2Score, tempScore;   // Mới: phục vụ UI tô đỏ đúng thẻ gây cảnh báo
    bool redFlag;                        // Mới: có một chỉ số đơn lẻ đạt 3 điểm (NEWS2 red score)
    ...
};
```
Trên modal nguy kịch, tô viền đỏ nhấp nháy cho đúng thẻ gây cảnh báo.

### P3-5. Kênh báo hiệu phụ (cần thêm phần cứng)
- **Motor rung** (GPIO tự do + MOSFET): rung theo nhịp còi, hữu ích khi môi trường ồn hoặc ban đêm.
- **LED RGB / WS2812**: đỏ nhấp nháy khi CRITICAL, vàng khi WARNING. Nhìn thấy được kể cả khi màn hình tắt.

---

## 6. Sửa lỗi nhỏ nên làm kèm

| Vấn đề | Cách sửa |
|---|---|
| Nhánh chết trong `calculateTempScore` | Xác định rõ: `< 32°C` là chưa hợp lệ (để `tempValid = false` ở `SensorManager`) hay là hạ thân nhiệt nặng. Xóa nhánh còn lại |
| Ngưỡng không khớp NEWS2 | Chọn một trong hai: chỉnh theo bảng NEWS2 ở mục 4, hoặc đổi tên/comment thành "EWS tùy biến cho thiết bị đeo cổ tay" |
| Comment "IEC 60601-1-8" không khớp mẫu âm | Cập nhật comment hoặc sửa mẫu âm theo P2-2 |
| Logic đánh thức màn hình bị lặp | `main.cpp:570` và `DisplayManager::update()` cùng gọi wake. Gom về một chỗ (nên là AlertManager) |

---

## 7. Checklist kiểm thử đề xuất

- [ ] Chỉ 1 mẫu EWS = 3 (nhiễu) thì **không** báo động
- [ ] EWS ≥ 3 liên tục ≥ `ALERT_CONFIRM_MS` thì báo động, màn hình tự bật từ trạng thái ngủ
- [ ] Giá trị cực đoan (SpO2 ≤ 85) thì báo động ngay, không chờ
- [ ] Chạm hoặc vuốt ngẫu nhiên thì **không** tắt còi
- [ ] Nhấn giữ nút "TẮT CÒI" thì còi tắt, modal vẫn còn và có đếm ngược
- [ ] Hết `ALARM_SILENCE_MS` mà vẫn CRITICAL thì còi kêu lại
- [ ] Đang tạm tắt mà EWS tăng thì còi kêu lại ngay
- [ ] EWS < 3 liên tục ≥ `ALERT_CLEAR_MS` thì thoát modal
- [ ] Trong lúc còi kêu, gói BLE `live` vẫn đều 1Hz (kiểm tra `seq` không bị dồn)
- [ ] Tháo thiết bị khi đang CRITICAL thì có cảnh báo "MẤT TÍN HIỆU"
- [ ] Pin ≤ 20% / 10% / 5% thì đúng hành vi ở mục P2-3
- [ ] Khởi động lại thiết bị thì lịch sử vẫn hiển thị đúng điểm EWS thật
- [ ] Wokwi (không có ES8311) thì còi PWM trên GPIO 4 vẫn hoạt động
