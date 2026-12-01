#include "SerialRemote.h"

#if VC_ENABLE_DEVTOOLS

SerialRemote::SerialRemote(Stream& serial, SerialMirror& mirror)
    : serial_(serial), mirror_(mirror) {}

bool SerialRemote::poll(AppEvent& out) {
    while (serial_.available() > 0) {
        char command = (char)serial_.read();

        switch (command) {
            // Simulated buttons: handled exactly like real buttons
            case 'n':
                out = AppEvent::BtnAClick;
                return true;

            case 'c':
                out = AppEvent::BtnBClick;
                return true;

            case 'N':
                out = AppEvent::BtnAHold;
                return true;

            case 'C':
                out = AppEvent::BtnBHold;
                return true;

            // Continuous mirroring
            case 'M':
                mirror_.setMirrorEnabled(true);
                serial_.println("Mirror: ON");
                break;

            case 'm':
                mirror_.setMirrorEnabled(false);
                serial_.println("Mirror: OFF");
                break;

            // Capture the next frame
            case 's':
                mirror_.requestCapture();
                break;

            // Toggle auto-capture on page change
            case 'a':
                serial_.printf(
                    "Auto capture: %s\n",
                    mirror_.toggleAutoCapture() ? "ON" : "OFF"
                );
                break;

            // RGB565 test color bars
            case 't':
                mirror_.requestCapture();

                if (testPatternHandler_ != nullptr) {
                    testPatternHandler_();
                }
                break;

            default:
                // Simulated vitals for the alert engine
                if (command >= '0' && command <= '9' && simulationHandler_ != nullptr) {
                    simulationHandler_(command);
                }
                break;
        }
    }

    return false;
}

#endif
