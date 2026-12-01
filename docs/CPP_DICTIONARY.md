# Từ điển C++ cho project VitalCare StickS3

Tài liệu này liệt kê các kiểu dữ liệu, ký hiệu và kỹ thuật C++ **đang được dùng trong project**. Mỗi mục có ví dụ lấy từ code thật kèm đường dẫn file để bạn mở ra xem. Phần so sánh với Java giúp ai quen Java dễ hình dung hơn.

## Mục lục

1. [Kiểu dữ liệu cơ bản](#1-kiểu-dữ-liệu-cơ-bản)
2. [Hằng số: `const`, `constexpr`, `static constexpr`, `#define`](#2-hằng-số)
3. [Kiểu tự định nghĩa: `struct`, `class`, `enum class`, `namespace`](#3-kiểu-tự-định-nghĩa)
4. [Ký hiệu đặc biệt: `*`, `&`, `->`, `::`, `~`, `:`, …](#4-ký-hiệu-đặc-biệt)
5. [Toán tử bit: `|`, `&`, `|=`, `<<`, `>>`](#5-toán-tử-bit)
6. [Từ khóa hướng đối tượng: `virtual`, `override`, `= 0`, `explicit`, …](#6-từ-khóa-hướng-đối-tượng)
7. [File `.h` và `.cpp`: khai báo và định nghĩa](#7-file-h-và-cpp)
8. [Hàm: khai báo, định nghĩa, cách truyền tham số và cách gọi](#8-hàm)
9. [Dependency Injection (DI) trong project](#9-dependency-injection-di)
10. [Tiền xử lý: `#include`, `#pragma once`, `#if`](#10-tiền-xử-lý-preprocessor)
11. [Các kỹ thuật khác: template, lambda, con trỏ hàm, `auto`, …](#11-các-kỹ-thuật-khác)
12. [Bảng tra nhanh](#12-bảng-tra-nhanh)

---

## 1. Kiểu dữ liệu cơ bản

### Số nguyên có kích thước cố định (`<stdint.h>`)

Chữ `u` ở đầu nghĩa là *unsigned* (không âm), con số phía sau là số bit.

| Kiểu | Kích thước | Khoảng giá trị | Dùng ở đâu trong project |
|---|---|---|---|
| `uint8_t` | 1 byte | 0 … 255 | chân pin, địa chỉ I2C, `confidence`, `flags`, phần trăm pin |
| `int8_t` | 1 byte | −128 … 127 | (ít dùng) |
| `uint16_t` | 2 byte | 0 … 65 535 | `heartRate`, `spo2`, MTU của BLE, timeout I2C |
| `int16_t` | 2 byte | −32 768 … 32 767 | múi giờ (phút), `temperatureX100`, kích thước canvas |
| `uint32_t` | 4 byte | 0 … ~4,29 tỷ | thời gian ms (`millis()`), epoch, số byte |
| `int32_t` | 4 byte | ±2,1 tỷ | `daysFromCivil()` trong `TimeInfo.h` |
| `uint64_t` | 8 byte | rất lớn | địa chỉ MAC, biến trung gian khi ghép byte |

```cpp
// include/BoardPins.h
constexpr uint8_t RTC_ADDRESS = 0x51;          // địa chỉ I2C vừa trong 1 byte

// include/AppConfig.h
constexpr int16_t DEFAULT_TZ_MINUTES = 420;    // UTC+7, có thể âm nên dùng int16_t
constexpr uint32_t LOG_RESERVE_BYTES = 64 * 1024;
```

**Vì sao không dùng `int` cho mọi thứ như Java?** Trong Java, `int` luôn dài 32 bit. Trong C/C++, kích thước của `int` phụ thuộc vào chip. Trên vi điều khiển, RAM rất ít và dữ liệu thường được gửi đi từng byte qua I2C hoặc BLE, nên cần biết chính xác mỗi biến chiếm bao nhiêu byte.

> ⚠️ **Tràn số:** `uint32_t` chứa được khoảng 49,7 ngày tính bằng ms. Viết `now - lastSampleMs_ >= interval` như trong `LogService.cpp` vẫn đúng ngay cả khi `millis()` quay về 0, vì phép trừ số không dấu tự "quấn vòng". Ngược lại, viết `now >= lastSampleMs_ + interval` sẽ **sai** lúc tràn.

### Các kiểu khác

| Kiểu | Ý nghĩa | Ví dụ |
|---|---|---|
| `bool` | `true` / `false` | `bool temperatureValid = false;` (`HealthReading.h`) |
| `float` | số thực 32 bit | `float temperatureC = NAN;` (`HealthReading.h`) |
| `double` | số thực 64 bit | `(double)reading.heartRate` khi truyền vào `snprintf` (`MeasuringScreen.h`) |
| `char` | 1 ký tự (1 byte) | `char valueText[20];` dùng làm bộ đệm chuỗi (`MeasuringScreen.h`) |
| `const char*` | chuỗi kiểu C, tức con trỏ tới ký tự đầu tiên | `const char* name() const` (`Screen.h`) |
| `size_t` | số không dấu để đếm phần tử hoặc kích thước | `size_t sourceCount_` (`MeasurementService.h`) |
| `void` | không trả về gì | `void begin(uint32_t nowMs);` |

**`NAN`** (*Not a Number*) có nghĩa là "chưa có giá trị". Muốn kiểm tra thì dùng `isnan(x)`. Không được viết `x == NAN`, vì phép so sánh này luôn trả về `false`.

**Ép kiểu kiểu C `(T)value`:**
```cpp
// lib/sticks3_platform/src/sensors/Max30205Provider.cpp
int16_t raw = (int16_t)((msb << 8) | lsb);  // ghép 2 byte thành số có dấu
out.temperatureC = raw / 256.0f;            // 256.0f: hậu tố f nghĩa là hằng kiểu float
```

---

## 2. Hằng số

| Cách viết | Ý nghĩa | Tương đương Java |
|---|---|---|
| `const T x = …;` | gán xong thì không đổi được | `final` |
| `constexpr T x = …;` | giá trị được **tính lúc biên dịch**, không tốn RAM | `static final` hằng |
| `static constexpr T X = …;` (trong class) | hằng dùng chung cho cả class | `static final` trong class |
| `#define X 1` | macro, chỉ là thay thế văn bản | (không có) |

```cpp
// include/AppConfig.h: hằng cấu hình gom trong namespace
namespace AppConfig {
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t LOG_SEGMENT_MAX_BYTES = 16 * 1024;   // compiler tính sẵn = 16384
}

// lib/app_core/src/services/MeasurementService.h: hằng thuộc về class
class MeasurementService {
public:
    static constexpr size_t MAX_SOURCES = 4;
    static constexpr uint32_t RETRY_INTERVAL_MS = 10000;
};

// Cách dùng: TênClass::TÊN_HẰNG
MeasurementService::RETRY_INTERVAL_MS
```

```cpp
// include/BleConfig.h
constexpr const char* SERVICE_UUID = "06b40001-...";
// Đọc từ phải sang trái: SERVICE_UUID là con trỏ (*) tới các ký tự
// không được sửa (const char), và bản thân con trỏ cũng là hằng (constexpr).
```

**Quy tắc trong project:** dùng `constexpr` cho mọi hằng. `#define` chỉ dùng cho cờ build như `VC_ENABLE_DEVTOOLS` (xem [mục 10](#10-tiền-xử-lý-preprocessor)).

---

## 3. Kiểu tự định nghĩa

### `struct`: gói dữ liệu

`struct` và `class` gần như giống nhau. Khác biệt duy nhất là mọi thứ trong `struct` mặc định `public`, còn trong `class` mặc định `private`. Project dùng **`struct` cho dữ liệu thuần** và **`class` cho đối tượng có hành vi**.

```cpp
// lib/app_core/src/domain/HealthReading.h
struct HealthReading {
    float temperatureC = NAN;      // giá trị mặc định khi tạo
    bool temperatureValid = false;
    uint16_t heartRate = 0;
    uint16_t spo2 = 0;
    uint8_t confidence = 0;
    uint8_t fingerStatus = 0;
    bool bioValid = false;
};

HealthReading reading;           // tạo trên stack, KHÔNG cần new
reading.heartRate = 72;          // truy cập bằng dấu chấm
```

> **Khác Java:** `HealthReading reading;` tạo ngay một object thật, không phải biến tham chiếu đang `null`. Phép gán `a = b;` **copy toàn bộ** dữ liệu, chứ không phải hai biến cùng trỏ vào một object.

Ngoài ra còn có: `LogRecord` (`MeasurementLog.h`), `DeviceStatus`, `AppState`, `AppViewModel`, `BodyTemperature`, `BioSampleQuality`.

Có thể khai báo `struct` lồng bên trong class để dùng nội bộ:
```cpp
// MeasurementService.h
private:
    struct Source {
        ISensorProvider* provider = nullptr;
        uint32_t intervalMs = 0;
        uint8_t failures = 0;
    };
    Source sources_[MAX_SOURCES];   // mảng cố định 4 phần tử, không cấp phát động
```

### `enum class`: liệt kê có kiểm tra kiểu

```cpp
// lib/app_core/src/app/AppEvent.h
enum class AppEvent : uint8_t {   // ": uint8_t" nghĩa là mỗi giá trị chỉ chiếm 1 byte
    BtnAClick,   // = 0
    BtnAHold,    // = 1
    BtnBClick,   // = 2
    BtnBHold     // = 3
};

AppEvent e = AppEvent::BtnAClick;   // bắt buộc viết kèm tiền tố AppEvent::
```

Nên dùng `enum class` thay cho `enum` thường vì nó không tự chuyển sang `int` và các tên không bị lẫn sang phạm vi bên ngoài. Muốn đổi sang số thì phải ép kiểu rõ ràng: `(uint8_t)e`.

Các enum khác trong project: `ScreenPage` (`AppState.h`), `BodyTemperatureState`, `SyncType` và `ControlOp` (`BleProtocol.h`), `SyncService::State`.

### `namespace`: nhóm tên lại để tránh trùng

```cpp
// lib/app_core/src/domain/MeasurementLog.h
namespace LogFlags {
constexpr uint8_t TIME_INVALID = 0x01;
constexpr uint8_t TEMP_INVALID = 0x02;
constexpr uint8_t BIO_INVALID  = 0x04;
}

record.flags |= LogFlags::TIME_INVALID;   // truy cập bằng ::
```

`using namespace X;` cho phép bỏ tiền tố `X::`. Project chỉ dùng câu lệnh này trong file `.cpp` (ví dụ `SyncService.cpp` có `using namespace BleProtocol;`). **Không nên đặt nó trong file `.h`**, vì mọi file include header đó sẽ bị ảnh hưởng theo.

**Namespace ẩn danh** `namespace { … }` làm cho hàm bên trong chỉ thấy được trong file `.cpp` đó, giống `private` ở cấp file:
```cpp
// lib/app_core/src/protocol/BleProtocol.cpp
namespace BleProtocol {
namespace {
template <typename T> uint8_t* putLE(uint8_t* cursor, T value) { ... }  // hàm phụ nội bộ
}
}
```
Viết `static` trước một hàm ở cấp file có cùng tác dụng, ví dụ `static void runUntil(...)` trong `test/test_measurement_service/test_main.cpp`.

---

## 4. Ký hiệu đặc biệt

### `*`: con trỏ

Con trỏ là một biến **lưu địa chỉ bộ nhớ** của biến khác. Con trỏ có thể bằng `nullptr` (giống `null` trong Java).

```cpp
// lib/app_core/src/services/TimeService.h
IConfigRepository* config_;          // khai báo: config_ là con trỏ tới IConfigRepository

// TimeService.cpp
if (config_ != nullptr) {                       // luôn kiểm tra trước khi dùng
    tzMinutes_ = config_->tzMinutes(tzMinutes_); // -> : gọi hàm qua con trỏ
}
```

Dấu `*` có **hai nghĩa**, tùy vị trí:

| Vị trí | Nghĩa | Ví dụ |
|---|---|---|
| Trong **khai báo** | "đây là con trỏ" | `uint8_t* cursor` |
| Trước một **biểu thức** | "giá trị tại địa chỉ này" (dereference) | `*cursor = 5;` |

```cpp
// BleProtocol.cpp: ghi một byte rồi dời con trỏ sang ô kế tiếp
*cursor++ = (uint8_t)(value >> (8 * i));
//  ^ ghi vào ô cursor đang trỏ tới, sau đó cursor tăng thêm 1
```

### `&`: có **ba nghĩa**, tùy vị trí

| Vị trí | Nghĩa | Ví dụ trong project |
|---|---|---|
| Trong **khai báo** kiểu (`T&`) | **tham chiếu**: một tên khác của chính biến đó | `bool read(HealthReading& out)` |
| Trước **tên biến** khi dùng (`&x`) | **lấy địa chỉ** của biến | `source.provider = &provider;` |
| Giữa hai số (`a & b`) | **AND bit** | xem [mục 5](#5-toán-tử-bit) |

```cpp
// lib/app_core/src/services/MeasurementService.cpp
bool MeasurementService::addSource(ISensorProvider& provider, uint32_t intervalMs) {
    Source& source = sources_[sourceCount_++];  // source là tên khác của phần tử trong mảng
    source.provider = &provider;                // lấy địa chỉ, lưu vào con trỏ
    source.intervalMs = intervalMs;
    return true;
}
```

**Khi nào dùng tham chiếu `&`, khi nào dùng con trỏ `*`?** Quy ước trong project như sau:

| | Tham chiếu `T&` | Con trỏ `T*` |
|---|---|---|
| Có thể rỗng? | ❌ luôn phải gắn với một object | ✅ có thể là `nullptr` |
| Đổi sang object khác sau khi tạo? | ❌ | ✅ |
| Cú pháp gọi hàm | `ref.f()` | `ptr->f()` |
| Dùng khi | phụ thuộc **bắt buộc** phải có | phụ thuộc **tùy chọn**, hoặc phải lưu trong mảng |
| Ví dụ | `LogService(ILogRepository& repository, …)` | `App(TimeService* timeService = nullptr, …)` |

### `->`: gọi thành viên qua con trỏ

`p->f()` là cách viết gọn của `(*p).f()`.
```cpp
source.provider->read(reading_);   // provider là ISensorProvider*
```

### `.`: gọi thành viên qua object hoặc tham chiếu
```cpp
app.handleEvent(event);   // app là object
bus_.wire();              // bus_ là tham chiếu I2cBusManager&
```

### `::`: toán tử phạm vi

| Cách dùng | Ví dụ |
|---|---|
| Định nghĩa hàm của class trong file `.cpp` | `void LogService::begin(uint32_t nowMs) { … }` |
| Truy cập namespace | `AppConfig::I2C_FREQUENCY`, `BoardPins::HAT_SDA` |
| Giá trị của enum | `ScreenPage::Clock`, `AppEvent::BtnAClick` |
| Hằng `static` của class | `MeasurementService::RETRY_INTERVAL_MS`, `DeviceStatus::BATTERY_UNKNOWN` |
| Hàm `static` | `StickS3Board::resetReason()` |
| Thư viện chuẩn | `std::min<size_t>(…)` (`BleManager.cpp`) |

### `:`: có nhiều nghĩa

```cpp
class Max30205Provider : public ISensorProvider { … };   // 1. kế thừa (giống extends/implements)

LogService::LogService(ILogRepository& repository, …)
    : repository_(repository), sampleIntervalMs_(…) {}   // 2. danh sách khởi tạo thành viên

enum class AppEvent : uint8_t { … };                      // 3. kiểu nền của enum

case AppEvent::BtnAClick:                                 // 4. nhãn trong switch

public:   private:                                        // 5. phạm vi truy cập
```

### `~`: destructor (hàm hủy)

Destructor được gọi tự động khi object bị hủy. Java dựa vào garbage collector nên không có khái niệm tương ứng.
```cpp
virtual ~ISensorProvider() = default;   // ISensorProvider.h
```

### `? :`: toán tử ba ngôi
```cpp
// LogService.cpp
record.epoch = epochUtc != 0 ? epochUtc : nowMs / 1000;
//             điều kiện     ? nếu đúng  : nếu sai
```

### `[]` và `{}`

```cpp
Source sources_[MAX_SOURCES];                       // mảng cố định
const uint8_t hatAddresses[] = {BoardPins::MAX_ADDRESS, BoardPins::SEN_ADDRESS};  // main.cpp
sizeof(hatAddresses)                                // tổng số byte của mảng = 2

MeasuringScreen temperatureScreen_{MeasuringScreen::Metric::Temperature};  // khởi tạo bằng {}
[]() { ui.showTestPattern(); }                      // lambda, xem mục 11
```

---

## 5. Toán tử bit

Các toán tử này dùng để gói nhiều cờ đúng/sai vào một byte, hoặc để ghép và tách byte khi giao tiếp I2C và BLE.

| Toán tử | Tên | Ví dụ |
|---|---|---|
| `a \| b` | OR: bật bit | `0x01 \| 0x04 == 0x05` |
| `a & b` | AND: kiểm tra hoặc lọc bit | `flags & 0x04` khác 0 nghĩa là bit đó đang bật |
| `a ^ b` | XOR | dùng trong tính CRC |
| `~a` | đảo toàn bộ bit | `flags &= ~X;` tắt bit X |
| `a << n` | dịch trái n bit | `msb << 8` |
| `a >> n` | dịch phải n bit | `value >> 8` |
| `\|=`, `&=` | phép gán gộp | `flags \|= X;` tương đương `flags = flags \| X;` |

**Cờ trạng thái** trong `MeasurementLog.h` và `LogService.cpp`:
```cpp
// Mỗi cờ chiếm 1 bit riêng:   0x01=0000_0001   0x02=0000_0010   0x04=0000_0100 ...
record.flags |= LogFlags::TIME_INVALID;   // bật bit 0
record.flags |= LogFlags::BIO_INVALID;    // bật bit 2  →  flags = 0000_0101

if (record.flags & LogFlags::BIO_INVALID) { /* nhịp tim không hợp lệ */ }
```

**Ghép 2 byte** trong `Max30205Provider.cpp`:
```cpp
uint8_t msb = 0x17, lsb = 0x80;
int16_t raw = (int16_t)((msb << 8) | lsb);   // 0x1780 = 6016 → 6016 / 256 = 23.5 °C
```

**Tách và ghép số theo little-endian** trong `BleProtocol.cpp`:
```cpp
*cursor++ = (uint8_t)((uint64_t)value >> (8 * i));   // lấy byte thứ i
value |= (uint64_t)data[i] << (8 * i);               // đặt byte thứ i trở lại
```

---

## 6. Từ khóa hướng đối tượng

### `virtual`, `= 0`, `override`: interface và đa hình

```cpp
// lib/app_core/src/ports/ISensorProvider.h: "interface"
class ISensorProvider {
public:
    virtual ~ISensorProvider() = default;
    virtual bool begin() = 0;                                    // = 0: hàm thuần ảo, không có thân
    virtual bool read(HealthReading& out) = 0;
    virtual void reportStatus(DeviceStatus& status) const = 0;
};

// lib/sticks3_platform/src/sensors/Max30205Provider.h: "implements"
class Max30205Provider : public ISensorProvider {
public:
    bool begin() override { return true; }
    bool read(HealthReading& out) override;
    void reportStatus(DeviceStatus& status) const override;
};
```

| Từ khóa | Ý nghĩa | Java |
|---|---|---|
| `virtual` | lớp con được phép ghi đè, và khi gọi sẽ chạy phiên bản của object thật | mọi hàm đều như vậy sẵn |
| `= 0` | hàm thuần ảo, class chứa nó trở thành lớp trừu tượng | `abstract` hoặc hàm trong `interface` |
| `override` | báo compiler kiểm tra xem hàm này có thật sự ghi đè hàm của lớp cha không | `@Override` |
| `virtual ~X()` | destructor ảo. **Bắt buộc** với class được dùng qua con trỏ lớp cha | (không có) |
| `: public Base` | kế thừa | `extends` / `implements` |

> Đa hình **chỉ hoạt động khi gọi qua `&` hoặc `*`**. Nếu copy một `Max30205Provider` vào biến kiểu `ISensorProvider` (không có `&` hay `*`), object sẽ bị "cắt" (*object slicing*). Thực ra ở đây compiler sẽ báo lỗi luôn, vì không thể tạo object của lớp trừu tượng.

Các interface (port) trong project: `ISensorProvider`, `ILogRepository`, `IConfigRepository`, `ITimeProvider`, `IConnectivity`, `IDisplay`, `IInputSource`, cùng lớp cơ sở `Screen` trong UI.

### `const` đứng sau tên hàm

```cpp
uint32_t recordsWritten() const { return recordsWritten_; }   // LogService.h
```
`const` ở vị trí này là lời hứa rằng hàm **không sửa** trạng thái của object. Chỉ những hàm như vậy mới gọi được qua `const&`.

### `public` / `private`

```cpp
class LogService {
public:            // ai cũng gọi được
    void begin(uint32_t nowMs);
private:           // chỉ dùng bên trong class
    void resetWindow();
    uint32_t windowMs_;   // quy ước của project: biến thành viên có dấu _ ở cuối
};
```

### `explicit`

Từ khóa này chặn compiler **tự động** chuyển kiểu thông qua constructor có một tham số.
```cpp
// lib/ui/src/UiController.h
explicit UiController(M5GFX& display);
// lib/app_core/src/services/BodyTemperatureEstimator.h
explicit BodyTemperatureEstimator(IConfigRepository* config);
```
Nếu không có `explicit`, một hàm nhận `BodyTemperatureEstimator` có thể vô tình nhận vào một con trỏ `IConfigRepository*`, và compiler sẽ âm thầm tạo object mới từ con trỏ đó.

### `static` trong class

```cpp
static constexpr size_t MAX_SOURCES = 4;              // hằng dùng chung, không thuộc riêng object nào
static uint32_t intervalFor(const Source& source);    // hàm không cần this (MeasurementService.h)
static const char* resetReason();                     // gọi: StickS3Board::resetReason()
```

### `= default`

```cpp
virtual ~ISensorProvider() = default;   // để compiler tự sinh phần thân mặc định
```

### Giá trị mặc định cho tham số

```cpp
// lib/app_core/src/app/App.h
App(
    TimeService* timeService = nullptr,
    MeasurementService* measurementService = nullptr,
    ...
);
App app;   // hợp lệ: mọi tham số đều là nullptr (dùng khi test)
```
Java không có tính năng này và phải dùng overload. Giá trị mặc định chỉ được ghi **trong `.h`**, không ghi lại ở `.cpp`.

---

## 7. File `.h` và `.cpp`

### Khai báo và định nghĩa

| | Khai báo (declaration) | Định nghĩa (definition) |
|---|---|---|
| Nói lên điều gì | "có một hàm hoặc class tên là X, với chữ ký như thế này" | "đây là phần thân, code thật của X" |
| Thường đặt ở | `.h` | `.cpp` |
| Số lần xuất hiện | nhiều lần cũng được | **đúng một lần** trong toàn chương trình |

```cpp
// lib/app_core/src/services/LogService.h: KHAI BÁO
class LogService {
public:
    LogService(ILogRepository& repository, uint32_t sampleIntervalMs, uint32_t windowMs);
    void begin(uint32_t nowMs);
    uint32_t recordsWritten() const { return recordsWritten_; }   // hàm ngắn: định nghĩa luôn tại đây
private:
    ILogRepository& repository_;
    ...
};
```

```cpp
// lib/app_core/src/services/LogService.cpp: ĐỊNH NGHĨA
#include "services/LogService.h"

LogService::LogService(ILogRepository& repository, uint32_t sampleIntervalMs, uint32_t windowMs)
    : repository_(repository), sampleIntervalMs_(sampleIntervalMs), windowMs_(windowMs) {}

void LogService::begin(uint32_t nowMs) {     // LogService:: chỉ ra hàm này thuộc class nào
    lastSampleMs_ = nowMs;
    windowStartMs_ = nowMs;
    resetWindow();
}
```

### Vì sao phải tách đôi?

1. **Mỗi file `.cpp` được biên dịch độc lập.** `#include` thực chất là copy nguyên nội dung header vào file. Nhờ có khai báo, compiler biết hàm `LogService::begin` tồn tại mà không cần thấy phần thân của nó. Sau đó **linker** sẽ nối các phần lại với nhau.
2. **Biên dịch nhanh hơn.** Khi sửa logic trong `LogService.cpp`, chỉ file đó phải biên dịch lại.
3. **Tách phụ thuộc.** `Max30205Provider.cpp` dùng `Wire` của Arduino, nhưng `ISensorProvider.h` không include gì của Arduino. Nhờ vậy `lib/app_core` có thể chạy test trên máy tính bằng `pio test -e native`.
4. **Tránh lỗi định nghĩa trùng.** Nếu viết thân hàm trong `.h` mà không có `inline`, rồi hai file `.cpp` cùng include header đó, linker sẽ báo lỗi *multiple definition*.

### Khi nào được viết luôn trong `.h`?

| Trường hợp | Ví dụ trong project |
|---|---|
| Hàm viết **bên trong** thân class (tự động `inline`) | `bool begin() override { return true; }`, `ScreenPage page() const { … }` |
| Hàm tự do có `inline` | `inline BioSampleQuality evaluateBioSample(...)` (`HealthReading.h`), `inline const char* appEventName(...)` (`AppEvent.h`) |
| Hằng `constexpr` | `AppConfig.h`, `BoardPins.h`, `BleConfig.h` |
| Interface (chỉ có hàm `= 0`) | `ISensorProvider.h` và các file trong `ports/` |
| Class nhỏ, chỉ dùng ở một nơi | `HomeScreen.h`, `MeasuringScreen.h` |
| Template | phải đặt ở nơi dùng nó (project đặt trong `.cpp` vì chỉ dùng nội bộ) |

---

## 8. Hàm

### Cấu trúc một hàm

```cpp
   bool       Max30205Provider::read  (HealthReading& out)   override;
//  ^ kiểu trả về  ^ class::tên hàm     ^ tham số             ^ từ khóa bổ sung
```

### Năm cách truyền tham số

| Cách viết | Hàm nhận được gì | Sửa được biến gốc? | Copy? | Dùng khi | Ví dụ |
|---|---|---|---|---|---|
| `T x` | bản sao | ❌ | ✅ | kiểu nhỏ (số, bool, enum) | `void begin(uint32_t nowMs)` |
| `T& x` | chính biến gốc | ✅ | ❌ | **trả kết quả qua tham số** | `bool read(HealthReading& out)` |
| `const T& x` | chính biến gốc, chỉ đọc | ❌ | ❌ | **struct hoặc class lớn, chỉ cần đọc** | `void update(…, const HealthReading& reading)` |
| `T* x` | địa chỉ, có thể `nullptr` | ✅ | ❌ | phụ thuộc tùy chọn | `TimeService(…, IConfigRepository* config, …)` |
| `const T* x` | địa chỉ, chỉ đọc | ❌ | ❌ | mảng byte đầu vào | `T getLE(const uint8_t* data)` |

**Trả kết quả qua tham số `&`** là kiểu viết rất phổ biến trong project:
```cpp
// Gọi hàm (main.cpp, loop)
AppEvent event;                     // biến chưa có giá trị
while (board.poll(event)) {         // poll() trả về true/false và ghi sự kiện vào event
    app.handleEvent(event);
}
```

**Truyền mảng:** mảng được truyền dưới dạng con trỏ và **không mang theo độ dài**, nên luôn phải truyền kèm kích thước:
```cpp
i2cBus.check("Hat2", BoardPins::HAT_SDA, BoardPins::HAT_SCL, hatAddresses, sizeof(hatAddresses));
size_t encodeLive(const LiveSample& sample, uint8_t* out);   // trả về số byte đã ghi vào out
```

### Các cách gọi hàm

```cpp
app.update(now);                          // qua object:      object.hàm()
bus_.wire();                              // qua tham chiếu:  ref.hàm()
config_->tzMinutes(tzMinutes_);           // qua con trỏ:     ptr->hàm()
StickS3Board::resetReason();              // hàm static:      Class::hàm()
evaluateBioSample(reading);               // hàm tự do (không thuộc class)
BleProtocol::encodeLive(sample, buffer);  // hàm trong namespace
std::min<size_t>(a, b);                   // hàm template, ghi rõ kiểu T = size_t
```

### Constructor (hàm khởi tạo)

```cpp
// Khai báo trong .h
Max30205Provider(I2cBusManager& bus, uint8_t sda, uint8_t scl, uint8_t address);

// Định nghĩa trong .cpp, dùng danh sách khởi tạo thành viên
Max30205Provider::Max30205Provider(I2cBusManager& bus, uint8_t sda, uint8_t scl, uint8_t address)
    : bus_(bus), sda_(sda), scl_(scl), address_(address) {}
```

Phải dùng `: member_(value)` thay vì gán trong `{}` vì **biến tham chiếu (`I2cBusManager& bus_`) và biến `const` bắt buộc được khởi tạo ngay lúc tạo object**. Chúng không thể gán sau. Với các kiểu khác thì cách này cũng nhanh hơn.

### Tạo object: không cần `new`

```cpp
// src/main.cpp: object toàn cục, tồn tại suốt chương trình
Max30205Provider maxSensor(i2cBus, BoardPins::HAT_SDA, BoardPins::HAT_SCL, BoardPins::MAX_ADDRESS);

// Biến cục bộ trên stack, tự hủy khi ra khỏi { }
HealthReading reading;
```
Project **không dùng `new`/`delete`** (cấp phát động). Trên vi điều khiển, cấp phát động dễ làm phân mảnh heap, nên mọi object được tạo sẵn trong `main.cpp` hoặc dùng mảng có kích thước cố định (`Source sources_[MAX_SOURCES]`).

---

## 9. Dependency Injection (DI)

### Ý tưởng

Một class **không tự tạo** các thứ nó cần dùng mà **nhận chúng từ bên ngoài**, thường qua constructor. Class đó chỉ biết đến **interface** chứ không biết lớp cài đặt cụ thể.

```
              biết đến                       cài đặt
LogService ───────────▶ ILogRepository ◀────────────── LittleFsLogRepository   (thiết bị thật)
                        (interface)    ◀────────────── FakeLogRepository        (unit test)
```

### Ba cách inject trong project

**① Inject qua constructor bằng tham chiếu `&`**: phụ thuộc **bắt buộc**
```cpp
// LogService.h
LogService(ILogRepository& repository, uint32_t sampleIntervalMs, uint32_t windowMs);
private:
    ILogRepository& repository_;
```

**② Inject qua constructor bằng con trỏ `*`**: phụ thuộc **tùy chọn** (có thể `nullptr`)
```cpp
// TimeService.h: bắt buộc có RTC, còn config thì không
TimeService(ITimeProvider& rtc, IConfigRepository* config, uint32_t intervalMs, int16_t tzMinutes);

// App.h: mọi service đều tùy chọn để dễ test
App(TimeService* timeService = nullptr, MeasurementService* measurementService = nullptr, ...);
```

**③ Inject qua hàm setter hoặc hàm đăng ký**
```cpp
// MeasurementService: thêm bao nhiêu cảm biến cũng được (tối đa MAX_SOURCES)
measurementService.addSource(senSensor, AppConfig::BIO_INTERVAL);
measurementService.addSource(maxSensor, AppConfig::TEMPERATURE_INTERVAL);

// SyncService
syncService.setTemperatureEstimator(&bodyTemperature);
app.setLogger(logLine);   // inject một hàm (con trỏ hàm)
```

### Composition root: `src/main.cpp`

`main.cpp` là **nơi duy nhất** tạo object thật và "nối dây" giữa chúng:

```cpp
// 1. Tạo các driver phần cứng (adapter)
I2cBusManager i2cBus(Wire, AppConfig::I2C_FREQUENCY, AppConfig::I2C_TIMEOUT_MS);
Max30205Provider maxSensor(i2cBus, BoardPins::HAT_SDA, BoardPins::HAT_SCL, BoardPins::MAX_ADDRESS);
RtcTimeProvider rtc(i2cBus, BoardPins::RTC_SDA, BoardPins::RTC_SCL, BoardPins::RTC_ADDRESS);
PreferencesConfigRepository configRepository;
LittleFsLogRepository logRepository(AppConfig::LOG_SEGMENT_MAX_BYTES, AppConfig::LOG_RESERVE_BYTES);

// 2. Tạo service và inject driver vào
TimeService timeService(rtc, &configRepository, AppConfig::RTC_INTERVAL, AppConfig::DEFAULT_TZ_MINUTES);
//                      ^ rtc truyền thẳng vì tham số kiểu &    ^ &configRepository vì tham số kiểu *
LogService logService(logRepository, AppConfig::LOG_SAMPLE_INTERVAL, AppConfig::LOG_WINDOW);

// 3. Tạo App và inject các service
App app(&timeService, &measurementService, &logService, &syncService, &bodyTemperature);
```

> **Lưu ý về thứ tự:** object được inject phải **sống lâu hơn** object nhận nó. Trong `main.cpp` mọi thứ là biến toàn cục nên tồn tại suốt chương trình. Không được inject một biến cục bộ sắp bị hủy, vì khi đó tham chiếu sẽ trỏ vào vùng nhớ đã bị giải phóng.

### Lợi ích thấy ngay: test bằng object giả

```cpp
// test/test_measurement_service/test_main.cpp
class FakeSensor : public ISensorProvider {
public:
    bool begin() override { return true; }
    bool read(HealthReading& out) override {
        reads++;
        out.temperatureValid = ok;
        return ok;
    }
    void reportStatus(DeviceStatus&) const override {}

    bool ok = true;
    int reads = 0;
};

void test_failing_sensor_backs_off() {
    FakeSensor sensor;
    sensor.ok = false;                 // giả lập cảm biến hỏng
    MeasurementService service;
    service.addSource(sensor, 1000);   // inject cảm biến giả thay cho MAX30205
    service.begin(0);
    runUntil(service, 100, 30000);
    TEST_ASSERT_EQUAL_INT(5, sensor.reads);
}
```
`MeasurementService` không hề biết nó đang làm việc với cảm biến giả. Nhờ vậy logic giãn chu kỳ đọc khi cảm biến lỗi (backoff) được test trên máy tính mà không cần phần cứng.

### Cấu trúc thư mục theo kiến trúc ports & adapters

| Thư mục | Vai trò | Include Arduino? |
|---|---|---|
| `lib/app_core/src/ports/` | interface `I*` (cổng) | ❌ |
| `lib/app_core/src/domain/` | struct dữ liệu, quy tắc nghiệp vụ | ❌ |
| `lib/app_core/src/services/` | logic, chỉ phụ thuộc vào `ports/` | ❌ |
| `lib/sticks3_platform/` | adapter: cài đặt các interface bằng phần cứng thật | ✅ |
| `lib/ui/` | vẽ màn hình | ✅ |
| `src/main.cpp` | composition root, nơi nối mọi thứ | ✅ |

---

## 10. Tiền xử lý (preprocessor)

Các dòng bắt đầu bằng `#` được xử lý **trước khi biên dịch**. Bước này chỉ thao tác trên văn bản.

| Chỉ thị | Ý nghĩa | Ví dụ |
|---|---|---|
| `#include "x.h"` | chèn nội dung file của project | `#include "services/LogService.h"` |
| `#include <x.h>` | chèn file của thư viện hoặc hệ thống | `#include <stdint.h>`, `#include <Arduino.h>` |
| `#pragma once` | chỉ include file này **một lần** trong mỗi file `.cpp` | dòng đầu tiên của mọi file `.h` |
| `#define X 1` | định nghĩa macro | `#define VC_ENABLE_DEVTOOLS 1` |
| `#ifndef X` … `#endif` | chỉ chạy khối này nếu X **chưa** được định nghĩa | `BuildConfig.h` |
| `#if X` … `#endif` | biên dịch có điều kiện | `#if VC_ENABLE_DEVTOOLS` |

```cpp
// include/BuildConfig.h: giá trị mặc định là 1, có thể ghi đè bằng -D VC_ENABLE_DEVTOOLS=0 trong platformio.ini
#ifndef VC_ENABLE_DEVTOOLS
#define VC_ENABLE_DEVTOOLS 1
#endif

// src/main.cpp: khi tắt, đoạn code dưới đây bị loại hẳn khỏi firmware
#if VC_ENABLE_DEVTOOLS
SerialMirror mirror(Serial);
SerialRemote remote(Serial, mirror);
#endif
```

---

## 11. Các kỹ thuật khác

### Template: hàm dùng được cho nhiều kiểu

Template gần giống generics `<T>` của Java, nhưng compiler sinh ra một bản code riêng cho từng kiểu cụ thể.
```cpp
// lib/app_core/src/protocol/BleProtocol.cpp
template <typename T>
T getLE(const uint8_t* data) {
    uint64_t value = 0;
    for (size_t i = 0; i < sizeof(T); i++) {     // sizeof(T): số byte của kiểu T
        value |= (uint64_t)data[i] << (8 * i);
    }
    return (T)value;
}

// Cách dùng putLE trong encodeLive(): compiler tự suy ra T từ kiểu của đối số
cursor = putLE(cursor, sample.epoch);                       // T = uint32_t, ghi 4 byte
cursor = putLE(cursor, (uint16_t)sample.temperatureX100);   // T = uint16_t, ghi 2 byte
cursor = putLE(cursor, sample.confidence);                  // T = uint8_t,  ghi 1 byte

// getLE thì phải ghi rõ T, vì không có đối số nào để suy ra, ví dụ: getLE<uint32_t>(data)
```

### `sizeof`

`sizeof` cho biết số byte của một kiểu hoặc một biến. Giá trị được tính lúc biên dịch.
```cpp
snprintf(valueText, sizeof(valueText), "%.1f BPM", (double)reading.heartRate);
// truyền kích thước bộ đệm để snprintf không ghi tràn ra ngoài
```

### Con trỏ hàm và `using` để đặt bí danh kiểu

```cpp
// lib/app_core/src/app/App.h
using LogFn = void (*)(const char* message);
// LogFn là "con trỏ tới một hàm nhận const char* và trả về void"

void setLogger(LogFn logger) { logger_ = logger; }

// src/main.cpp
void logLine(const char* message) { Serial.println(message); }
app.setLogger(logLine);          // truyền tên hàm, không có ()
```
Nhờ cách này `App` ghi được log mà không cần biết `Serial` là gì. Đây cũng là một dạng DI.

### Lambda: hàm vô danh

```cpp
// src/main.cpp
remote.setTestPatternHandler([]() { ui.showTestPattern(); });
//                           ^[] danh sách capture, ở đây rỗng
//                             ^() tham số
//                                ^{ } thân hàm
```
Lambda có `[]` rỗng chuyển được sang con trỏ hàm (`ActionFn` trong `SerialRemote.h`). Nó gọi được `ui` vì `ui` là biến toàn cục, không cần capture.

### `auto`: để compiler tự suy ra kiểu

```cpp
// lib/sticks3_platform/src/board/StickS3Board.cpp
auto config = M5.config();   // tương đương `var` trong Java
```

### `switch` với `enum class`

```cpp
// lib/app_core/src/app/AppEvent.h
switch (event) {
    case AppEvent::BtnAClick:
        return "BtnAClick";
    ...
}
```
Nếu thiếu một giá trị enum trong `switch`, compiler sẽ cảnh báo. Nhờ đó khi thêm nút mới bạn khó bỏ sót.

### `volatile`

```cpp
// lib/sticks3_platform/src/connectivity/BleManager.h
volatile uint16_t mtu_ = DEFAULT_MTU;
```
`volatile` báo compiler rằng biến này **có thể bị thay đổi từ nơi khác**, ở đây là callback BLE chạy trên một task khác của FreeRTOS. Vì vậy compiler sẽ không tối ưu bằng cách giữ giá trị cũ trong thanh ghi.

### `memcpy` và hàng đợi FreeRTOS

```cpp
// lib/sticks3_platform/src/connectivity/BleManager.cpp, callback chạy trên task BLE
message.length = (uint8_t)std::min<size_t>(value.size(), sizeof(message.data));
memcpy(message.data, value.data(), message.length);   // copy từng byte
xQueueSend(owner_.controlQueue_, &message, 0);        // gửi sang loop() một cách an toàn
```
Callback BLE không gọi thẳng vào `SyncService`. Nó đẩy message vào hàng đợi, và `loop()` sẽ lấy ra xử lý sau. Cách này tránh việc hai task cùng sửa một dữ liệu tại cùng thời điểm.

---

## 12. Bảng tra nhanh

### Ký hiệu

| Ký hiệu | Nghĩa ngắn gọn | Ví dụ |
|---|---|---|
| `T*` | kiểu con trỏ | `IConfigRepository* config_` |
| `*p` | giá trị tại địa chỉ p | `*cursor++ = b;` |
| `T&` | kiểu tham chiếu | `HealthReading& out` |
| `&x` | địa chỉ của x | `&configRepository` |
| `a & b` | AND bit | `flags & LogFlags::BIO_INVALID` |
| `->` | gọi thành viên qua con trỏ | `config_->tzMinutes()` |
| `.` | gọi thành viên qua object hoặc tham chiếu | `app.update(now)` |
| `::` | phạm vi (class, namespace, enum) | `AppConfig::SERIAL_BAUD` |
| `:` | kế thừa hoặc danh sách khởi tạo | `class A : public B`, `: bus_(bus)` |
| `~` | destructor, hoặc đảo bit | `~ISensorProvider()` |
| `\|=` | bật bit | `flags \|= LogFlags::ALERT` |
| `<<` `>>` | dịch bit | `msb << 8` |
| `? :` | if-else trên một dòng | `x != 0 ? x : y` |
| `[]` | mảng, hoặc phần capture của lambda | `sources_[i]`, `[]() {…}` |
| `<T>` | tham số template | `getLE<uint32_t>(data)` |
| `#` | chỉ thị tiền xử lý | `#include`, `#if` |

### Từ khóa

| Từ khóa | Nghĩa ngắn gọn |
|---|---|
| `const` | không được sửa |
| `constexpr` | hằng tính lúc biên dịch |
| `static` | dùng chung cho class, hoặc chỉ thấy được trong file |
| `inline` | cho phép định nghĩa hàm trong `.h` mà không bị lỗi trùng |
| `virtual` | cho phép lớp con ghi đè (đa hình) |
| `= 0` | hàm thuần ảo, tạo thành interface |
| `override` | kiểm tra rằng hàm thật sự ghi đè hàm của lớp cha |
| `= default` | để compiler tự sinh phần thân |
| `explicit` | chặn tự động chuyển kiểu qua constructor |
| `nullptr` | con trỏ rỗng |
| `enum class` | kiểu liệt kê an toàn |
| `struct` / `class` | kiểu tự định nghĩa (mặc định `public` / `private`) |
| `namespace` | nhóm tên |
| `using` | bí danh kiểu, hoặc bỏ tiền tố namespace |
| `template` | code dùng chung cho nhiều kiểu |
| `auto` | compiler tự suy ra kiểu |
| `volatile` | biến có thể bị task hoặc ngắt khác thay đổi |
| `sizeof` | số byte |

### So sánh nhanh với Java

| Java | C++ (trong project) |
|---|---|
| `interface ISensor { boolean read(); }` | `class ISensorProvider { virtual bool read(HealthReading&) = 0; };` |
| `class A implements I` | `class A : public I` |
| `@Override` | `override` |
| `static final int X = 1;` | `static constexpr int X = 1;` / `constexpr` trong namespace |
| `new Foo(...)` | `Foo foo(...);` (không cần `new`) |
| `null` | `nullptr` |
| Biến object luôn là tham chiếu | Biến là object thật, muốn chia sẻ thì dùng `&` hoặc `*` |
| `var x = ...` | `auto x = ...` |
| `package` | `namespace` |
| Generics `<T>` | `template <typename T>` |
| Một file `.java` | `.h` (khai báo) + `.cpp` (định nghĩa) |
| `import` | `#include` |
