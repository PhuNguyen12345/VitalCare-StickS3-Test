#pragma once

// ======================================================
// BLE configuration — must match docs/BLE_PROTOCOL.md and the phone app
// ======================================================

namespace BleConfig {

// Advertised name: "VitalCare-XXXX" (last 4 hex characters of the MAC address)
constexpr const char* NAME_PREFIX = "VitalCare-";

constexpr const char* SERVICE_UUID = "06b40001-765e-4d79-a126-f95ef3affd61";
constexpr const char* LIVE_UUID = "06b40002-765e-4d79-a126-f95ef3affd61";
constexpr const char* CONTROL_UUID = "06b40003-765e-4d79-a126-f95ef3affd61";
constexpr const char* SYNC_UUID = "06b40004-765e-4d79-a126-f95ef3affd61";
constexpr const char* STATUS_UUID = "06b40005-765e-4d79-a126-f95ef3affd61";

// Preferred MTU; Android must call requestMtu(185)
constexpr uint16_t PREFERRED_MTU = 185;

}  // namespace BleConfig
