#pragma once

#include "BuildConfig.h"

#if VC_ENABLE_DEVTOOLS

#include <Arduino.h>

#include "SerialMirror.h"
#include "ports/IInputSource.h"

// Single-character commands from Serial (simulator / canvas_capture.py):
//   n / c = click A / B        N / C = hold A / B
//   M / m = mirror on / off    s = capture   a = auto-capture on page change
//   t = test color bars
//   0 = stop vitals simulation   1..8 = simulated scenarios for the alert engine (VitalsPresets.h)
class SerialRemote : public IInputSource {
public:
    using ActionFn = void (*)();

    // key = received key '0'..'9'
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
