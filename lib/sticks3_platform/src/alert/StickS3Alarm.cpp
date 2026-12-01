#include "alert/StickS3Alarm.h"

// ======================================================
// High-priority sound pattern, in the spirit of IEC 60601-1-8:
// 10 pulses grouped 3–2–3–2, each pulse 150 ms, 100 ms apart, 3 s pause, then repeat.
// 2.7 kHz square wave: see the note below.
// Short pulses keep the average current low on battery
// ======================================================

namespace {

// The StickS3 speaker is very small: it is most efficient around 2–4 kHz (also where the ear is most sensitive).
// IEC 60601-1-8 recommends a fundamental of 150–1000 Hz, but at 880 Hz this speaker is very quiet,
// so audibility takes priority. Changing frequency does not increase current the way raising volume does
constexpr float PULSE_FREQUENCY_HZ = 2700.0f;
constexpr uint32_t PULSE_MS = 150;

// One square wave cycle (8-bit, 128 is the midpoint like M5Unified's default sine table).
// At the same amplitude, a square wave has twice the energy of a sine wave, so it sounds louder
constexpr uint8_t SQUARE_WAVE[16] = {
    255, 255, 255, 255, 255, 255, 255, 255,
    1, 1, 1, 1, 1, 1, 1, 1
};

// Start time of each pulse within one cycle (ms)
constexpr uint32_t PULSE_STARTS[] = {
    0, 250, 500,          // 3 pulses
    850, 1100,            // 2 pulses
    2100, 2350, 2600,     // 3 pulses
    2950, 3200            // 2 pulses
};

constexpr uint8_t PULSE_COUNT = sizeof(PULSE_STARTS) / sizeof(PULSE_STARTS[0]);

// Last pulse ends at 3350 ms, then a 3 s pause
constexpr uint32_t CYCLE_MS = 6350;

}  // namespace

StickS3Alarm::StickS3Alarm(uint8_t batteryVolume, uint8_t usbVolume)
    : batteryVolume_(batteryVolume), usbVolume_(usbVolume) {}

void StickS3Alarm::setPattern(AlarmPattern pattern) {
    if (pattern == pattern_) {
        return;
    }

    pattern_ = pattern;

    if (pattern_ == AlarmPattern::None) {
        stop();
    }
}

void StickS3Alarm::update(uint32_t nowMs) {
    if (pattern_ == AlarmPattern::None) {
        return;
    }

    if (!playing_) {
        start(nowMs);
    }

    uint32_t elapsed = nowMs - cycleStartMs_;

    // End of cycle: start a new cycle
    if (elapsed >= CYCLE_MS) {
        cycleStartMs_ += (elapsed / CYCLE_MS) * CYCLE_MS;
        elapsed = nowMs - cycleStartMs_;
        nextPulse_ = 0;
    }

    // Loop runs about every 10 ms; only play the most recent due pulse, do not queue up late pulses
    if (nextPulse_ < PULSE_COUNT && elapsed >= PULSE_STARTS[nextPulse_]) {
        while (nextPulse_ + 1 < PULSE_COUNT && elapsed >= PULSE_STARTS[nextPulse_ + 1]) {
            nextPulse_++;
        }

        if (elapsed < PULSE_STARTS[nextPulse_] + PULSE_MS) {
            M5.Speaker.setVolume(volume());
            M5.Speaker.tone(
                PULSE_FREQUENCY_HZ,
                PULSE_MS,
                -1,
                true,
                SQUARE_WAVE,
                sizeof(SQUARE_WAVE)
            );
        }

        nextPulse_++;
    }
}

void StickS3Alarm::setOnUsbPower(bool onUsb) {
    onUsb_ = onUsb;
}

void StickS3Alarm::start(uint32_t nowMs) {
    if (!M5.Speaker.isRunning()) {
        M5.Speaker.begin();
    }

    M5.Speaker.setVolume(volume());

    playing_ = true;
    cycleStartMs_ = nowMs;
    nextPulse_ = 0;
}

void StickS3Alarm::stop() {
    if (!playing_) {
        return;
    }

    M5.Speaker.stop();
    M5.Speaker.end();
    playing_ = false;
}

uint8_t StickS3Alarm::volume() const {
    return onUsb_ ? usbVolume_ : batteryVolume_;
}
