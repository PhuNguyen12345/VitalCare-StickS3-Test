#pragma once

#include <stddef.h>
#include <stdint.h>

// Bit trạng thái của bản ghi log và gói live
namespace LogFlags {

constexpr uint8_t TIME_INVALID = 0x01;
constexpr uint8_t TEMP_INVALID = 0x02;
constexpr uint8_t BIO_INVALID = 0x04;   // Nhịp tim không hợp lệ: không có ngón tay / độ tin cậy thấp
constexpr uint8_t LOOSE = 0x08;         // Không đeo / đeo lỏng (nhiệt độ da quá thấp)
constexpr uint8_t ALERT = 0x10;         // Thiết bị đang báo động mức CRITICAL (AlertService)
constexpr uint8_t SPO2_INVALID = 0x20;  // SpO2 không hợp lệ (chưa tính xong / nhịp tim không hợp lệ)
constexpr uint8_t TEMP_UNSTABLE = 0x40;      // Chưa có nhiệt độ cơ thể: chưa cân bằng nhiệt / không đeo
constexpr uint8_t TEMP_UNCALIBRATED = 0x80;  // Nhiệt độ cơ thể dùng độ lệch mặc định

}  // namespace LogFlags

// Một bản ghi trong LittleFS (trung bình của một cửa sổ đo)
struct LogRecord {
    uint32_t epoch = 0;
    int16_t temperatureX100 = 0;      // Nhiệt độ da (thô)
    int16_t bodyTemperatureX100 = 0;  // Nhiệt độ cơ thể ước tính, 0 nếu TEMP_UNSTABLE
    uint16_t heartRate = 0;
    uint8_t spo2 = 0;
    uint8_t confidence = 0;
    uint8_t flags = 0;
};

// Đầu mỗi file segment: dòng phiên bản định dạng, rồi dòng tên cột
// (tách riêng để Excel / pandas đọc đúng cột khi bỏ qua dòng đầu)
constexpr const char* LOG_CSV_HEADER = "#v3\nts,t100,tb100,hr,spo2,conf,flags\n";

// Ghi "ts,t100,tb100,hr,spo2,conf,flags\n" vào buffer, trả về số byte (0 nếu buffer quá nhỏ)
size_t formatCsvLine(const LogRecord& record, char* buffer, size_t size);

// Đọc một dòng bản ghi CSV (trả về false với dòng phiên bản và dòng tên cột)
bool parseCsvLine(const char* line, LogRecord& out);
