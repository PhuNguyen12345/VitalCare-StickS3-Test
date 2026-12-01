#pragma once

#include <stdint.h>

#include "domain/EarlyWarning.h"

// ======================================================
// Alert filter timing (docs/PLAN_POWER_AND_MODES.md, section 7)
// ======================================================

namespace AlertTiming {

// How long CRITICAL must persist before alarming (filters noise, loose wrist fit)
constexpr uint32_t CONFIRM_MS = 8000;

// CRITICAL caused only by temperature with an uncalibrated offset: wait longer
constexpr uint32_t UNCALIBRATED_TEMPERATURE_CONFIRM_MS = 300000;

// How long valid non-CRITICAL readings must last before exiting the alarm
constexpr uint32_t CLEAR_MS = 15000;

// Button hold: how long to silence the alarm
constexpr uint32_t SILENCE_MS = 120000;

}  // namespace AlertTiming

// Alert state for the screen, alarm, live packet and CSV
struct AlertStatus {
    // Filtered level. While CRITICAL awaits confirmation, WARNING is shown
    AlertLevel level = AlertLevel::None;

    // Input parameters and score of the latest update (unfiltered)
    VitalSigns vitals;
    EarlyWarningScore score;

    // Score and parameters of the latest CRITICAL reading (shown when the signal is lost)
    EarlyWarningScore alarmScore;
    VitalSigns alarmVitals;

    bool soundOn = false;
    bool silenced = false;
    uint32_t silenceRemainingMs = 0;

    // CRITICAL but no current reading of the causing parameter: re-measurement needed
    bool signalLost = false;

    // Temperature contributes to the alert but the offset is not calibrated
    bool temperatureUncalibrated = false;

    bool critical() const { return level == AlertLevel::Critical; }
};

// Filters the alert score over time and manages alarm silencing.
// Pure logic, hardware independent: the sounder is handled by IAlarmOutput
class AlertService {
public:
    using LogFn = void (*)(const char* message);

    void setLogger(LogFn logger) { logger_ = logger; }

    void update(uint32_t nowMs, const VitalSigns& vitals);

    // Button hold: silence the alarm. Returns true if there was an active alarm to acknowledge
    bool acknowledge(uint32_t nowMs);

    const AlertStatus& status() const { return status_; }

private:
    void updateNormal(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score);
    void updateCritical(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score);
    void raise(const VitalSigns& vitals, const EarlyWarningScore& score);
    void rememberAlarm(const VitalSigns& vitals, const EarlyWarningScore& score);
    bool alarmVitalsMissing(const VitalSigns& vitals) const;
    void log(const char* message) const;

    AlertStatus status_;
    LogFn logger_ = nullptr;

    bool pending_ = false;
    uint32_t pendingSinceMs_ = 0;

    bool clearing_ = false;
    uint32_t clearingSinceMs_ = 0;

    uint32_t silencedAtMs_ = 0;
    uint8_t scoreAtSilence_ = 0;
};
