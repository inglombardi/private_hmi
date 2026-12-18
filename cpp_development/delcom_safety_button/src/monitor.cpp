#include "delcom_safety_button/driver.hpp"
#include "delcom_safety_button/hidapi_transport.hpp"

#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
volatile std::sig_atomic_t keep_running = 1;

void stop_monitor(int) { keep_running = 0; }

const char* state_name(delcom::ButtonState state) {
    switch (state) {
    case delcom::ButtonState::Released: return "RELEASED";
    case delcom::ButtonState::Pressed: return "PRESSED";
    default: return "UNKNOWN";
    }
}

void usage(const char* program) {
    std::cerr << "Usage: " << program
              << " [--serial SERIAL] [--interval-ms N]\n"
              << "Reads the Delcom USB HID button and reports state/faults.\n";
}
} // namespace

int main(int argc, char** argv) {
    std::string serial;
    unsigned interval_ms = 50;
    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--help" || arg == "-h") { usage(argv[0]); return 0; }
            if ((arg == "--serial" || arg == "--interval-ms") && i + 1 >= argc) {
                throw std::invalid_argument("missing value for " + arg);
            }
            if (arg == "--serial") serial = argv[++i];
            else if (arg == "--interval-ms") {
                char* end = nullptr;
                const auto parsed = std::strtoul(argv[++i], &end, 10);
                if (!end || *end != '\0' || parsed == 0 || parsed > 60000)
                    throw std::invalid_argument("interval must be 1..60000 ms");
                interval_ms = static_cast<unsigned>(parsed);
            } else {
                throw std::invalid_argument("unknown option: " + arg);
            }
        }

        delcom::DeviceIdentity identity;
        identity.serial_number = serial;
        auto transport = delcom::open_hidapi_transport(identity);
        delcom::SafetyButton button(std::move(transport));

        std::signal(SIGINT, stop_monitor);
        std::signal(SIGTERM, stop_monitor);
        std::cout << "Delcom HID monitor connected";
        if (!serial.empty()) std::cout << " (serial " << serial << ')';
        std::cout << ". Ctrl+C to stop.\n";

        bool have_previous = false;
        delcom::SafetySnapshot previous;
        while (keep_running) {
            const auto current = button.read_snapshot();
            const bool changed = !have_previous || current.state != previous.state ||
                current.fault != previous.fault || current.raw_port0 != previous.raw_port0 ||
                current.fault_bytes != previous.fault_bytes || current.error != previous.error;
            if (changed) {
                std::cout << "state=" << state_name(current.state)
                          << " fault=" << (current.fault ? "YES" : "NO")
                          << " permits_operation=" << (current.permits_operation() ? "YES" : "NO");
                if (current.has_port_data)
                    std::cout << " P0=0x" << std::hex << static_cast<unsigned>(current.raw_port0)
                              << std::dec;
                if (current.has_fault_data) {
                    std::cout << " SysErr/CmdErr/GenErr=" << std::hex
                              << static_cast<unsigned>(current.fault_bytes[0]) << '/'
                              << static_cast<unsigned>(current.fault_bytes[1]) << '/'
                              << static_cast<unsigned>(current.fault_bytes[2]) << std::dec;
                }
                if (!current.error.empty()) std::cout << " error=\"" << current.error << '"';
                std::cout << '\n' << std::flush;
                previous = current;
                have_previous = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
        }
        button.close();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Delcom monitor: " << error.what() << '\n';
        usage(argv[0]);
        return 1;
    }
}
