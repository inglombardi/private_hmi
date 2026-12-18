#include "delcom_safety_button/driver.hpp"

#include <stdexcept>
#include <utility>

namespace delcom {

SafetyButton::SafetyButton(std::unique_ptr<ITransport> transport,
                           std::chrono::milliseconds debounce)
    : transport_(std::move(transport)), debounce_duration_(debounce) {
    if (!transport_) throw std::invalid_argument("transport must not be null");
    if (debounce_duration_.count() < 0)
        throw std::invalid_argument("debounce duration must not be negative");
}

SafetyButton::~SafetyButton() { close(); }

void SafetyButton::reset_debounce() noexcept {
    candidate_pressed_.reset();
    candidate_since_ = {};
}

ButtonState SafetyButton::debounce(
    bool pressed, std::chrono::steady_clock::time_point now) noexcept {
    if (!candidate_pressed_ || *candidate_pressed_ != pressed) {
        candidate_pressed_ = pressed;
        candidate_since_ = now;
    }

    if (now - candidate_since_ < debounce_duration_)
        return ButtonState::Unknown;
    return pressed ? ButtonState::Pressed : ButtonState::Released;
}

SafetySnapshot SafetyButton::read_snapshot() {
    SafetySnapshot result;
    if (!transport_) {
        reset_debounce();
        result.error = "HID transport is closed";
        return result;
    }

    std::vector<std::uint8_t> ports;
    // The Delcom Linux HIDAPI example reads the 8-byte ports report. Requesting
    // 9 bytes can make hidraw reject the Feature Report ioctl on Linux.
    if (!transport_->read_feature(kPortsReport,
                                  device_config::kPortsReportLength,
                                  ports, result.error) ||
        ports.size() < device_config::kPortsReportLength) {
        reset_debounce();
        if (result.error.empty()) result.error = "Port report is incomplete";
        return result; // fail closed: Unknown + fault=true
    }

    result.raw_port0 = ports[kButtonByteOffset];
    result.has_port_data = true;
    const bool pin_level_high = (result.raw_port0 & kButtonMask) != 0;
    const bool pressed = pin_level_high == device_config::kButtonPressedLevelHigh;
    result.state = debounce(pressed, std::chrono::steady_clock::now());
    result.fault = false;

    std::vector<std::uint8_t> errors;
    std::string fault_error;
    if (!transport_->read_feature(kFaultReport,
                                  device_config::kFaultReportLength,
                                  errors, fault_error) ||
        errors.size() < 7) {
        reset_debounce();
        result.state = ButtonState::Unknown;
        result.fault = true;
        result.error = fault_error.empty() ? "Fault report is incomplete" : fault_error;
        return result;
    }

    result.has_fault_data = true;
    for (std::size_t i = 0; i < result.fault_bytes.size(); ++i)
        result.fault_bytes[i] = errors[i + device_config::kFaultDataOffset];
    result.fault = result.fault_bytes[0] || result.fault_bytes[1] || result.fault_bytes[2];
    if (result.fault) {
        reset_debounce();
        result.state = ButtonState::Unknown;
        result.error = "Delcom device reported error flags";
    }
    return result;
}

void SafetyButton::close() noexcept {
    if (transport_) {
        transport_->close();
        transport_.reset();
    }
}

} // namespace delcom
