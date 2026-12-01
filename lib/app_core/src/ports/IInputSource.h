#pragma once

#include "app/AppEvent.h"

// Input event source: physical buttons, Serial commands from the simulator...
class IInputSource {
public:
    virtual ~IInputSource() = default;

    // Returns true and writes to out if there is a pending event
    virtual bool poll(AppEvent& out) = 0;
};
