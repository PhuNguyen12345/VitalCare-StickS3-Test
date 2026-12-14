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

            default: {
                if (simulationHandler_ == nullptr) {
                    break;
                }

                // SIM scenarios: the digit itself
                if (command >= '0' && command <= '9') {
                    simulationHandler_(command, false);
                    break;
                }

                // Reported scenarios: Shift + digit on a US keyboard
                static const char SHIFTED_DIGITS[] = "!@#$%^&*";

                for (int i = 0; SHIFTED_DIGITS[i] != '\0'; i++) {
                    if (command == SHIFTED_DIGITS[i]) {
                        simulationHandler_((char)('1' + i), true);
                        break;
                    }
                }
                break;
            }
        }
    }

    return false;
}

#endif
