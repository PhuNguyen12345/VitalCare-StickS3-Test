#include "UiController.h"

UiController::UiController(M5GFX& display) : canvas_(&display) {}

bool UiController::begin(int16_t width, int16_t height) {
    canvas_.setColorDepth(16);

    // Fixed canvas size, independent of LCD detection
    if (!canvas_.createSprite(width, height)) {
        return false;
    }

    canvas_.setTextWrap(false);

    return true;
}

void UiController::showBoot() {
    AppViewModel emptyModel;

    bootScreen_.draw(canvas_, emptyModel);
    present(bootScreen_.name());
}

void UiController::render(const AppViewModel& model) {
    // CRITICAL alarm replaces the current page
    if (model.alert.critical()) {
        alertScreen_.draw(canvas_, model);
        present(alertScreen_.name());
        return;
    }

    Screen& screen = screenFor(model.page);
    screen.draw(canvas_, model);

    // WARNING: on-screen only, no sound
    if (model.alert.level == AlertLevel::Warning) {
        drawWarningOverlay(model.alert, model.vitalsSimulated && !model.vitalsReported);
    }

    present(screen.name());
}

// Amber border and a hint line replace the page footer
void UiController::drawWarningOverlay(const AlertStatus& alert, bool simulated) {
    constexpr int32_t FOOTER_HEIGHT = 18;
    constexpr int32_t BORDER = 2;

    const int32_t width = canvas_.width();
    const int32_t height = canvas_.height();

    canvas_.fillRect(0, height - FOOTER_HEIGHT, width, FOOTER_HEIGHT, Theme::BACKGROUND);

    for (int32_t i = 0; i < BORDER; i++) {
        canvas_.drawRect(i, i, width - 2 * i, height - 2 * i, Theme::ALERT_WARNING);
    }

    char text[24];
    snprintf(text, sizeof(text), simulated ? "SIM  EWS %u" : "CHECK VITALS  EWS %u", alert.score.total);

    canvas_.setTextDatum(bottom_center);
    canvas_.setTextSize(Theme::FONT_SMALL);
    canvas_.setTextColor(Theme::ALERT_WARNING, Theme::BACKGROUND);
    canvas_.drawString(text, width / 2, height - 4);
}

void UiController::showTestPattern() {
    constexpr uint16_t colors[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE, TFT_YELLOW, TFT_CYAN};
    constexpr int16_t bandCount = sizeof(colors) / sizeof(colors[0]);

    int16_t bandWidth = canvas_.width() / bandCount;

    for (int16_t i = 0; i < bandCount; i++) {
        canvas_.fillRect(
            i * bandWidth,
            0,
            bandWidth,
            canvas_.height(),
            colors[i]
        );
    }

    present("test_pattern");
}

Screen& UiController::screenFor(ScreenPage page) {
    switch (page) {
        case ScreenPage::Clock:
            return homeScreen_;

        case ScreenPage::Temperature:
            return temperatureScreen_;

        case ScreenPage::HeartRate:
            return heartRateScreen_;

        case ScreenPage::SpO2:
            return spo2Screen_;
    }

    return homeScreen_;
}

void UiController::present(const char* name) {
    canvas_.pushSprite(0, 0);

    const uint8_t* pixels = (const uint8_t*)canvas_.getBuffer();

    if (frameListener_ != nullptr && pixels != nullptr) {
        frameListener_->onFrame(pixels, canvas_.width(), canvas_.height(), name);
    }
}
