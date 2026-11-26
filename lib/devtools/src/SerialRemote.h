#pragma once

#include "BuildConfig.h"

#if VC_ENABLE_DEVTOOLS

#include <Arduino.h>

#include "SerialMirror.h"
#include "ports/IInputSource.h"

// Lệnh một ký tự từ Serial (simulator / canvas_capture.py):
//   n / c = click A / B        N / C = giữ A / B
//   M / m = bật / tắt mirror   s = chụp   a = tự chụp khi đổi trang
//   t = dải màu kiểm tra
//   0 = tắt giả lập chỉ số   1..8 = tình huống giả lập cho bộ cảnh báo (VitalsPresets.h)
class SerialRemote : public IInputSource {
public:
    using ActionFn = void (*)();

    // key = phím '0'..'9' nhận được
    using SimulationFn = void (*)(char key);

    SerialRemote(Stream& serial, SerialMirror& mirror);

    void setTestPatternHandler(ActionFn handler) { testPatternHandler_ = handler; }
    void setSimulationHandler(SimulationFn handler) { simulationHandler_ = handler; }

    bool poll(AppEvent& out) override;

private:
    Stream& serial_;
    SerialMirror& mirror_;
    ActionFn testPatternHandler_ = nullptr;
    SimulationFn simulationHandler_ = nullptr;
};

#endif
