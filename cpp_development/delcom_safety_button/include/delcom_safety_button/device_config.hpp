#pragma once

#include <cstddef>
#include <cstdint>

namespace delcom::device_config {

inline constexpr std::uint16_t kVendorId = 0x0FC5;
inline constexpr std::uint16_t kProductId = 0xB080;
inline constexpr std::uint16_t kUsagePage = 0xFF00;

inline constexpr std::uint8_t kPortsReport = 100;
inline constexpr std::size_t kPortsReportLength = 8;
inline constexpr std::uint8_t kFaultReport = 103;
inline constexpr std::size_t kFaultReportLength = 8;
inline constexpr std::size_t kFaultDataOffset = 4;
inline constexpr std::size_t kFaultDataLength = 3;

// Capture on USB serial 240897: CMD 100 byte 0 changes FF -> FE on press.
inline constexpr std::size_t kButtonByteOffset = 0;
inline constexpr std::uint8_t kButtonMask = 0x01;
inline constexpr bool kButtonPressedLevelHigh = false;
inline constexpr unsigned kDefaultDebounceMs = 50;
inline constexpr unsigned kDefaultPollIntervalMs = 10;

} // namespace delcom::device_config
