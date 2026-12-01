#pragma once

#include <stddef.h>
#include <stdint.h>

// Status bits for log records and live packets
namespace LogFlags {

constexpr uint8_t TIME_INVALID = 0x01;
constexpr uint8_t TEMP_INVALID = 0x02;
constexpr uint8_t BIO_INVALID = 0x04;   // Invalid heart rate: no finger / low confidence
constexpr uint8_t LOOSE = 0x08;         // Not worn / worn loosely (skin temperature too low)
constexpr uint8_t ALERT = 0x10;         // Device is in a CRITICAL alarm (AlertService)
constexpr uint8_t SPO2_INVALID = 0x20;  // Invalid SpO2 (not computed yet / invalid heart rate)
constexpr uint8_t TEMP_UNSTABLE = 0x40;      // No body temperature yet: not at thermal equilibrium / not worn
constexpr uint8_t TEMP_UNCALIBRATED = 0x80;  // Body temperature uses the default offset

}  // namespace LogFlags

// One record in LittleFS (average over one measurement window)
struct LogRecord {
    uint32_t epoch = 0;
    int16_t temperatureX100 = 0;      // Skin temperature (raw)
    int16_t bodyTemperatureX100 = 0;  // Estimated body temperature, 0 if TEMP_UNSTABLE
    uint16_t heartRate = 0;
    uint8_t spo2 = 0;
    uint8_t confidence = 0;
    uint8_t flags = 0;
};

// At the start of each segment file: a format version line, then a column header line
// (kept separate so Excel / pandas read the columns correctly when skipping the first line)
constexpr const char* LOG_CSV_HEADER = "#v3\nts,t100,tb100,hr,spo2,conf,flags\n";

// Writes "ts,t100,tb100,hr,spo2,conf,flags\n" into the buffer, returns the byte count (0 if the buffer is too small)
size_t formatCsvLine(const LogRecord& record, char* buffer, size_t size);

// Parses one CSV record line (returns false for the version line and the header line)
bool parseCsvLine(const char* line, LogRecord& out);
