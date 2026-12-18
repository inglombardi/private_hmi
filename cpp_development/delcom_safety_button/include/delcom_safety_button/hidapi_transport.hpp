#pragma once

#include "driver.hpp"
#include <memory>

namespace delcom {

// Opens the vendor-defined HID collection for VID/PID/usage page and optional
// serial. Throws std::runtime_error if hidapi is unavailable or open fails.
std::unique_ptr<ITransport> open_hidapi_transport(
    const DeviceIdentity& identity = DeviceIdentity{});

} // namespace delcom
