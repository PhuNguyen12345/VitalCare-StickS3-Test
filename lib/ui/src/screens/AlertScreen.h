#pragma once

#include <stdio.h>

#include "screens/Screen.h"

// CRITICAL alarm screen: replaces the current page until the alarm ends.
// 3 parameter rows, colored by each parameter's score to show which one caused the alert
class AlertScreen : public Screen {
public:
    const char* name() const override { return "alert"; }

    void draw(M5Canvas& canvas, const AppViewModel& model) override {
        const AlertStatus& alert = model.alert;

        canvas.fillSprite(Theme::BACKGROUND);
        // Reported simulation looks like a real alarm; SIM-only is labeled
        drawTitle(canvas, alert, model.vitalsSimulated && !model.vitalsReported);

        // Exactly the parameters AlertService evaluated (including when simulated over Serial).
        // Current value if available; on signal loss show the value at alarm time (gray)
        const VitalSigns& current = alert.vitals;
        const VitalSigns& last = alert.alarmVitals;
        char text[20];

        // Pulse
        if (current.heartRateValid) {
            snprintf(text, sizeof(text), "%u bpm", current.heartRate);
            drawRow(canvas, ROW_HEART_RATE_Y, "HR", text, scoreColor(alert.score.heartRate));
        } else if (last.heartRateValid) {
            snprintf(text, sizeof(text), "%u bpm", last.heartRate);
            drawRow(canvas, ROW_HEART_RATE_Y, "HR", text, TFT_DARKGREY);
        } else {
            drawRow(canvas, ROW_HEART_RATE_Y, "HR", "--", TFT_DARKGREY);
        }

        // SpO2
        if (current.spo2Valid) {
            snprintf(text, sizeof(text), "%u %%", current.spo2);
            drawRow(canvas, ROW_SPO2_Y, "SpO2", text, scoreColor(alert.score.spo2));
        } else if (last.spo2Valid) {
            snprintf(text, sizeof(text), "%u %%", last.spo2);
            drawRow(canvas, ROW_SPO2_Y, "SpO2", text, TFT_DARKGREY);
        } else {
            drawRow(canvas, ROW_SPO2_Y, "SpO2", "--", TFT_DARKGREY);
        }

        // Estimated body temperature (equilibrium values only)
        if (current.temperatureValid) {
            snprintf(text, sizeof(text), "~%.1f C", current.bodyC);
            drawRow(canvas, ROW_TEMPERATURE_Y, "Temp", text, scoreColor(alert.score.temperature));
        } else if (last.temperatureValid) {
            snprintf(text, sizeof(text), "~%.1f C", last.bodyC);
            drawRow(canvas, ROW_TEMPERATURE_Y, "Temp", text, TFT_DARKGREY);
        } else {
            drawRow(canvas, ROW_TEMPERATURE_Y, "Temp", "--", TFT_DARKGREY);
        }

        drawNote(canvas, alert);
        drawFooterLine(canvas, alert);
    }

private:
    static constexpr int32_t TITLE_HEIGHT = 24;
    static constexpr int32_t LABEL_X = 10;
    static constexpr int32_t VALUE_X = 78;
    static constexpr int32_t ROW_HEART_RATE_Y = 30;
    static constexpr int32_t ROW_SPO2_Y = 52;
    static constexpr int32_t ROW_TEMPERATURE_Y = 74;
    static constexpr int32_t NOTE_Y = 98;

    // Red while sounding, dark red while silenced
    static void drawTitle(M5Canvas& canvas, const AlertStatus& alert, bool simulated) {
        const uint16_t background = alert.silenced ? 0x7800 : TFT_RED;

        canvas.fillRect(0, 0, canvas.width(), TITLE_HEIGHT, background);

        // Simulated over Serial: labeled clearly so it is not mistaken for a real alarm during demos
        char title[24];
        snprintf(title, sizeof(title), simulated ? "SIM  EWS %u" : "CRITICAL  EWS %u", alert.alarmScore.total);

        canvas.setTextDatum(middle_center);
        canvas.setTextSize(Theme::FONT_MESSAGE);
        canvas.setTextColor(TFT_WHITE, background);
        canvas.drawString(title, canvas.width() / 2, TITLE_HEIGHT / 2 + 1);
    }

    static void drawRow(M5Canvas& canvas, int32_t y, const char* label, const char* value, uint16_t color) {
        canvas.setTextDatum(top_left);

        canvas.setTextSize(Theme::FONT_SMALL);
        canvas.setTextColor(TFT_LIGHTGREY, Theme::BACKGROUND);
        canvas.drawString(label, LABEL_X, y + 3);

        canvas.setTextSize(Theme::FONT_MESSAGE);
        canvas.setTextColor(color, Theme::BACKGROUND);
        canvas.drawString(value, VALUE_X, y);
    }

    // Most important note first: signal lost, then uncalibrated temperature
    static void drawNote(M5Canvas& canvas, const AlertStatus& alert) {
        const char* note = nullptr;

        if (alert.signalLost) {
            note = "No signal - measure again";
        } else if (alert.temperatureUncalibrated) {
            note = "Temp uncalibrated";
        }

        if (note == nullptr) {
            return;
        }

        canvas.setTextDatum(top_center);
        canvas.setTextSize(Theme::FONT_SMALL);
        canvas.setTextColor(TFT_YELLOW, Theme::BACKGROUND);
        canvas.drawString(note, canvas.width() / 2, NOTE_Y);
    }

    static void drawFooterLine(M5Canvas& canvas, const AlertStatus& alert) {
        char text[28];

        if (alert.silenced) {
            uint32_t seconds = (alert.silenceRemainingMs + 999) / 1000;
            snprintf(text, sizeof(text), "Silenced %lu:%02lu", (unsigned long)(seconds / 60), (unsigned long)(seconds % 60));
        } else {
            snprintf(text, sizeof(text), "Hold A: silence");
        }

        drawFooter(canvas, text);
    }

    // Color by the parameter's NEWS2 score
    static uint16_t scoreColor(int8_t score) {
        if (score >= 3) {
            return TFT_RED;
        }

        if (score == 2) {
            return TFT_ORANGE;
        }

        if (score == 1) {
            return TFT_YELLOW;
        }

        if (score == 0) {
            return TFT_WHITE;
        }

        return TFT_DARKGREY;
    }
};
