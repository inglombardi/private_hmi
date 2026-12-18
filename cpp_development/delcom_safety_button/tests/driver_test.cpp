#include "delcom_safety_button/driver.hpp"

#include <cassert>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

class FakeTransport final : public delcom::ITransport {
public:
    bool port_ok = true;
    bool fault_ok = true;
    bool short_port_report = false;
    std::uint8_t p0 = 0xFF;
    std::vector<std::uint8_t> errors{0, 0, 0, 0, 0, 0, 0, 0};

    bool read_feature(std::uint8_t command, std::size_t,
                      std::vector<std::uint8_t>& data,
                      std::string& error) override {
        if (command == delcom::device_config::kPortsReport) {
            if (!port_ok) { error = "port read failed"; return false; }
            data = short_port_report
                ? std::vector<std::uint8_t>{p0}
                : std::vector<std::uint8_t>{p0, 0, 0, 0, 0, 0, 0, 0};
            return true;
        }
        if (command == delcom::device_config::kFaultReport) {
            if (!fault_ok) { error = "fault read failed"; return false; }
            data = errors;
            return true;
        }
        error = "unexpected command";
        return false;
    }

    void close() noexcept override {}
};

int main() {
    auto fake = std::make_unique<FakeTransport>();
    auto* raw = fake.get();
    delcom::SafetyButton button(std::move(fake), std::chrono::milliseconds(20));

    auto snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown);
    assert(snapshot.has_port_data && snapshot.raw_port0 == 0xFF);
    assert(!snapshot.fault && !snapshot.permits_operation());
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Released);
    assert(snapshot.permits_operation());

    raw->p0 = 0xFE;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown);
    assert(snapshot.has_port_data && snapshot.raw_port0 == 0xFE);
    assert(!snapshot.permits_operation());
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Pressed);
    assert(!snapshot.permits_operation());

    raw->p0 = 0xFF;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Released);
    assert(snapshot.permits_operation());

    raw->errors[5] = 1;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown);
    assert(snapshot.fault && snapshot.has_fault_data);
    assert(!snapshot.permits_operation());
    raw->errors[5] = 0;

    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Released);

    raw->port_ok = false;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown && snapshot.fault);
    assert(!snapshot.permits_operation());
    raw->port_ok = true;
    raw->fault_ok = false;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown && snapshot.fault);

    raw->fault_ok = true;
    raw->short_port_report = true;
    snapshot = button.read_snapshot();
    assert(snapshot.state == delcom::ButtonState::Unknown && snapshot.fault);
    assert(!snapshot.has_port_data);
}
