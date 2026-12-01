#pragma once

#include <stddef.h>
#include <stdint.h>

#include "protocol/BleProtocol.h"

// Connection channel to the phone (BLE). Only carries encoded bytes;
// encoding/decoding lives in protocol/BleProtocol.
class IConnectivity {
public:
    virtual ~IConnectivity() = default;

    virtual bool begin() = 0;
    virtual bool isConnected() const = 0;

    // Maximum size in bytes of one sync packet (MTU - 3)
    virtual size_t syncPayloadSize() const = 0;

    virtual bool publishLive(const uint8_t* data, size_t length) = 0;
    virtual bool publishStatus(const uint8_t* data, size_t length) = 0;

    // false if the buffer is full: retry later
    virtual bool sendSync(const uint8_t* data, size_t length) = 0;

    // Command from the phone (decoded)
    virtual bool poll(BleProtocol::ControlCommand& out) = 0;
};
