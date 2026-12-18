#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "delcom_safety_button/device_config.hpp"

namespace delcom {

enum class ButtonState { Released, Pressed, Unknown };

struct DeviceIdentity {
    std::uint16_t vendor_id = device_config::kVendorId;
    std::uint16_t product_id = device_config::kProductId;
    std::uint16_t usage_page = device_config::kUsagePage;
    // Set this when more than one matching Delcom unit is connected.
    std::string serial_number;
};

struct SafetySnapshot {
    ButtonState state = ButtonState::Unknown;
    std::uint8_t raw_port0 = 0;
    bool has_port_data = false;
    bool fault = true;
    std::array<std::uint8_t, device_config::kFaultDataLength> fault_bytes{{0, 0, 0}};
    bool has_fault_data = false;
    std::string error;

    // False for pressed, unknown, or faulted states: callers must stop safely.
    bool permits_operation() const noexcept {
        return state == ButtonState::Released && !fault;
    }
};

// Transport owns all HID specific details. read_feature returns report payload
// bytes (P0 starts at index 0), matching Delcom's feature report data layout.
class ITransport {
public:
    virtual ~ITransport() = default;
    virtual bool read_feature(std::uint8_t command, std::size_t length,
                              std::vector<std::uint8_t>& data,
                              std::string& error) = 0;
    virtual void close() noexcept = 0;
};

class SafetyButton {
public:
    static constexpr auto kPortsReport = device_config::kPortsReport;
    static constexpr auto kFaultReport = device_config::kFaultReport;
    static constexpr auto kButtonByteOffset = device_config::kButtonByteOffset;
    static constexpr auto kButtonMask = device_config::kButtonMask;

    explicit SafetyButton(std::unique_ptr<ITransport> transport,
                          std::chrono::milliseconds debounce =
                              std::chrono::milliseconds(
                                  device_config::kDefaultDebounceMs));
    ~SafetyButton();
    SafetyButton(const SafetyButton&) = delete;
    SafetyButton& operator=(const SafetyButton&) = delete;

    SafetySnapshot read_snapshot();
    void close() noexcept;

private:
    void reset_debounce() noexcept;
    ButtonState debounce(bool pressed,
                         std::chrono::steady_clock::time_point now) noexcept;

    std::unique_ptr<ITransport> transport_;
    std::chrono::milliseconds debounce_duration_;
    std::optional<bool> candidate_pressed_;
    std::chrono::steady_clock::time_point candidate_since_{};
};

} // namespace delcom
