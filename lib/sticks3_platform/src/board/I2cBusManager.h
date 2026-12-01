#pragma once

#include <Arduino.h>
#include <Wire.h>

// Switches the Wire bus between pin pairs (Grove RTC <-> Hat2)
class I2cBusManager {
public:
    I2cBusManager(TwoWire& wire, uint32_t frequency, uint16_t timeoutMs);

    // Does not reinitialize if already on the right bus
    bool select(uint8_t sda, uint8_t scl);

    TwoWire& wire() { return wire_; }

    // ======================================================
    // Bus self-test (diagnoses broken wires / sensor power loss)
    // ======================================================

    struct BusCheck {
        bool sdaPulledUp = false;  // Pull-up present (sensor board is powered)
        bool sclPulledUp = false;
        uint8_t found = 0;         // Number of addresses in the list that responded
    };

    // Checks the idle level of SDA/SCL, then probes the addresses and prints results to Serial
    BusCheck check(
        const char* name,
        uint8_t sda,
        uint8_t scl,
        const uint8_t* addresses,
        size_t count
    );

private:
    static constexpr uint8_t NO_PIN = 255;

    TwoWire& wire_;
    uint32_t frequency_;
    uint16_t timeoutMs_;

    uint8_t currentSDA_ = NO_PIN;
    uint8_t currentSCL_ = NO_PIN;
};
