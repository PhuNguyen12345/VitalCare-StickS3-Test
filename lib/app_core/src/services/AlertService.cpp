#include "services/AlertService.h"

#include <stdio.h>

// ======================================================
// Update
// ======================================================

void AlertService::update(uint32_t nowMs, const VitalSigns& vitals) {
    EarlyWarningScore score = scoreEarlyWarning(vitals);
    status_.vitals = vitals;
    status_.score = score;

    if (status_.critical()) {
        updateCritical(nowMs, vitals, score);
    } else {
        updateNormal(nowMs, vitals, score);
    }

    // Alarm: sounds while CRITICAL, except when silenced.
    // When the silence period ends, sound again only if the current reading is still CRITICAL;
    // if the signal is lost, stay quiet and wait for a new reading
    if (status_.critical() && status_.silenced) {
        uint32_t elapsed = nowMs - silencedAtMs_;

        if (elapsed < AlertTiming::SILENCE_MS) {
            status_.silenceRemainingMs = AlertTiming::SILENCE_MS - elapsed;
        } else {
            status_.silenceRemainingMs = 0;

            if (score.level == AlertLevel::Critical) {
                status_.silenced = false;
                log("Alert: silence expired, still critical");
            }
        }
    } else {
        status_.silenceRemainingMs = 0;
    }

    status_.soundOn = status_.critical() && !status_.silenced;
}

void AlertService::updateNormal(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score) {
    if (score.level != AlertLevel::Critical) {
        pending_ = false;
        status_.level = score.level;
        return;
    }

    if (!pending_) {
        pending_ = true;
        pendingSinceMs_ = nowMs;
    }

    // CRITICAL caused only by uncalibrated temperature: wait 5 minutes; otherwise wait 8 seconds
    uint32_t required = AlertTiming::CONFIRM_MS;

    if (!score.criticalWithoutTemperature && !vitals.temperatureCalibrated) {
        required = AlertTiming::UNCALIBRATED_TEMPERATURE_CONFIRM_MS;
    }

    if (score.extreme || nowMs - pendingSinceMs_ >= required) {
        raise(vitals, score);
        return;
    }

    // Not yet confirmed: show on screen as WARNING only
    status_.level = AlertLevel::Warning;
}

void AlertService::updateCritical(uint32_t nowMs, const VitalSigns& vitals, const EarlyWarningScore& score) {
    if (score.level == AlertLevel::Critical) {
        clearing_ = false;
        status_.signalLost = false;

        // Worsened while silenced: sound again immediately
        if (status_.silenced && score.total > scoreAtSilence_) {
            status_.silenced = false;

            char message[48];
            snprintf(message, sizeof(message), "Alert: escalated, EWS %u -> %u", scoreAtSilence_, score.total);
            log(message);
        }

        rememberAlarm(vitals, score);
        return;
    }

    // No longer CRITICAL: only exit once the parameters that caused the alert have real readings again.
    // Removing the finger or taking off the device must not make the alarm disappear by itself
    status_.signalLost = alarmVitalsMissing(vitals);

    if (status_.signalLost) {
        clearing_ = false;
        return;
    }

    if (!clearing_) {
        clearing_ = true;
        clearingSinceMs_ = nowMs;
    }

    if (nowMs - clearingSinceMs_ < AlertTiming::CLEAR_MS) {
        return;
    }

    clearing_ = false;
    pending_ = false;
    status_.level = score.level;
    status_.silenced = false;
    status_.signalLost = false;
    status_.temperatureUncalibrated = false;
    status_.alarmScore = EarlyWarningScore();
    status_.alarmVitals = VitalSigns();

    log("Alert: cleared");
}

bool AlertService::acknowledge(uint32_t nowMs) {
    if (!status_.critical()) {
        return false;
    }

    status_.silenced = true;
    status_.silenceRemainingMs = AlertTiming::SILENCE_MS;
    status_.soundOn = false;
    silencedAtMs_ = nowMs;
    scoreAtSilence_ = status_.alarmScore.total;

    char message[40];
    snprintf(message, sizeof(message), "Alert: silenced at EWS %u", scoreAtSilence_);
    log(message);

    return true;
}

// ======================================================
// Helpers
// ======================================================

void AlertService::raise(const VitalSigns& vitals, const EarlyWarningScore& score) {
    pending_ = false;
    clearing_ = false;
    status_.level = AlertLevel::Critical;
    status_.silenced = false;
    status_.signalLost = false;
    rememberAlarm(vitals, score);

    char message[72];
    snprintf(
        message,
        sizeof(message),
        "Alert: CRITICAL, EWS %u (HR %d, SpO2 %d, T %d)%s",
        score.total,
        score.heartRate,
        score.spo2,
        score.temperature,
        score.extreme ? ", extreme" : ""
    );
    log(message);
}

void AlertService::rememberAlarm(const VitalSigns& vitals, const EarlyWarningScore& score) {
    status_.alarmScore = score;
    status_.alarmVitals = vitals;
    status_.temperatureUncalibrated = score.temperature > 0 && !vitals.temperatureCalibrated;
}

// Any parameter that scored during the alarm must be re-measured before exiting
bool AlertService::alarmVitalsMissing(const VitalSigns& vitals) const {
    const EarlyWarningScore& alarm = status_.alarmScore;

    if (alarm.heartRate > 0 && !vitals.heartRateValid) {
        return true;
    }

    if (alarm.spo2 > 0 && !vitals.spo2Valid) {
        return true;
    }

    if (alarm.temperature > 0 && !vitals.temperatureValid) {
        return true;
    }

    return false;
}

void AlertService::log(const char* message) const {
    if (logger_ != nullptr) {
        logger_(message);
    }
}
