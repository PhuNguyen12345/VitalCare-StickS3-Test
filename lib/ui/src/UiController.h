#pragma once

#include <M5GFX.h>

#include "ports/IDisplay.h"
#include "screens/AlertScreen.h"
#include "screens/BootScreen.h"
#include "screens/HomeScreen.h"
#include "screens/MeasuringScreen.h"

// Receives each frame after drawing (e.g. mirroring over Serial)
class FrameListener {
public:
    virtual ~FrameListener() = default;

    // pixels: the canvas RGB565 buffer, high byte first
    virtual void onFrame(const uint8_t* pixels, uint16_t width, uint16_t height, const char* name) = 0;
};

class UiController : public IDisplay {
public:
    explicit UiController(M5GFX& display);

    bool begin(int16_t width, int16_t height);

    void showBoot();
    void render(const AppViewModel& model) override;

    // Color bars to check RGB565 byte order on the Python side
    void showTestPattern();

    void setFrameListener(FrameListener* listener) { frameListener_ = listener; }

private:
    Screen& screenFor(ScreenPage page);
    void drawWarningOverlay(const AlertStatus& alert, bool simulated);
    void present(const char* name);

    M5Canvas canvas_;
    FrameListener* frameListener_ = nullptr;

    AlertScreen alertScreen_;
    BootScreen bootScreen_;
    HomeScreen homeScreen_;
    MeasuringScreen temperatureScreen_{MeasuringScreen::Metric::Temperature};
    MeasuringScreen heartRateScreen_{MeasuringScreen::Metric::HeartRate};
    MeasuringScreen spo2Screen_{MeasuringScreen::Metric::SpO2};
};
