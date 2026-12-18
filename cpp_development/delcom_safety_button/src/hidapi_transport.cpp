#include "delcom_safety_button/hidapi_transport.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef DELCOM_WITH_HIDAPI
#if __has_include(<hidapi/hidapi.h>)
#include <hidapi/hidapi.h>
#else
#include <hidapi.h>
#endif

namespace delcom {
namespace {

std::string narrow_serial(const wchar_t* serial) {
    if (!serial) return {};
    std::string value;
    while (*serial) {
        if (*serial > 0x7f) return {}; // Delcom serials are decimal ASCII.
        value.push_back(static_cast<char>(*serial++));
    }
    return value;
}

std::string hid_error_text(hid_device* device) {
    const wchar_t* wide = hid_error(device);
    if (!wide) return {};
    std::string message;
    for (; *wide; ++wide)
        message.push_back(*wide >= 0 && *wide <= 0x7f
                              ? static_cast<char>(*wide)
                              : '?');
    return message;
}

class HidApiTransport final : public ITransport {
public:
    explicit HidApiTransport(const DeviceIdentity& identity) {
        if (hid_init() != 0) throw std::runtime_error("hid_init failed");
        hid_device_info* list = hid_enumerate(identity.vendor_id, identity.product_id);
        std::vector<std::string> paths;
        std::vector<std::string> available_serials;
        for (auto* item = list; item; item = item->next) {
            const auto serial = narrow_serial(item->serial_number);
            if (!serial.empty() &&
                std::find(available_serials.begin(), available_serials.end(), serial) ==
                    available_serials.end()) {
                available_serials.push_back(serial);
            }
#ifdef _WIN32
            // Windows exposes the Delcom top-level HID collections separately;
            // select its vendor-defined collection (Col01 / usage page FF00).
            if (item->usage_page != identity.usage_page) continue;
#endif
            // Linux hidraw exposes a composite HID interface as one path and
            // reports the first top-level collection's usage page (keyboard).
            // VID/PID plus the exact serial identifies the same device there.
            if (!identity.serial_number.empty() && serial != identity.serial_number) continue;
            if (item->path) {
                const std::string path(item->path);
                // hidapi may return the same hidraw path once per top-level
                // collection. Deduplicate transport paths before deciding
                // whether more than one physical device matched.
                if (std::find(paths.begin(), paths.end(), path) == paths.end())
                    paths.push_back(path);
            }
        }
        hid_free_enumeration(list);
        if (paths.empty()) {
            hid_exit();
            std::ostringstream message;
            message << "Delcom HID interface not found for VID/PID";
            if (!identity.serial_number.empty()) {
                message << " and serial " << identity.serial_number;
                if (!available_serials.empty()) {
                    message << "; serial(s) currently detected: ";
                    for (std::size_t i = 0; i < available_serials.size(); ++i) {
                        if (i) message << ", ";
                        message << available_serials[i];
                    }
                }
            }
            throw std::runtime_error(message.str());
        }
        if (paths.size() != 1) {
            hid_exit();
            throw std::runtime_error("Multiple Delcom devices found; specify serial number");
        }
        device_ = hid_open_path(paths.front().c_str());
        if (!device_) {
            hid_exit();
            throw std::runtime_error("Unable to open Delcom HID interface");
        }
    }

    ~HidApiTransport() override { close(); }

    bool read_feature(std::uint8_t command, std::size_t length,
                      std::vector<std::uint8_t>& data, std::string& error) override {
        if (!device_) { error = "HID device is closed"; return false; }
        std::vector<unsigned char> buffer(length, 0);
        buffer[0] = command;
        const int received = hid_get_feature_report(device_, buffer.data(),
                                                    static_cast<std::size_t>(length));
        if (received < 0) {
            error = "HID feature read " + std::to_string(command) + " failed";
            const auto detail = hid_error_text(device_);
            if (!detail.empty()) error += ": " + detail;
            return false;
        }
        // The Delcom protocol uses the first returned byte as P0; the command
        // is the HID report selector supplied before the call.
        data.assign(buffer.begin(), buffer.begin() + received);
        return true;
    }

    void close() noexcept override {
        if (device_) {
            hid_close(device_);
            device_ = nullptr;
            hid_exit();
        }
    }

private:
    hid_device* device_ = nullptr;
};

} // namespace

std::unique_ptr<ITransport> open_hidapi_transport(const DeviceIdentity& identity) {
    return std::make_unique<HidApiTransport>(identity);
}

} // namespace delcom

#else
namespace delcom {
std::unique_ptr<ITransport> open_hidapi_transport(const DeviceIdentity&) {
    throw std::runtime_error("Build with DELCOM_ENABLE_HIDAPI=ON and install hidapi");
}
} // namespace delcom
#endif
