#include "delcom_safety_button/driver.hpp"
#include "delcom_safety_button/hidapi_transport.hpp"

#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace {
volatile std::sig_atomic_t keep_running = 1;
void stop_test(int) { keep_running = 0; }

const char* pin_level_name(bool high) {
    return high ? "HIGH" : "LOW";
}

bool wait_for_button_state(delcom::SafetyButton& button,
                           delcom::ButtonState wanted_state,
                           unsigned interval_ms,
                           bool& stable_level) {
    bool have_previous_sample = false;
    std::uint8_t previous_raw_port0 = 0;
    while (keep_running) {
        const auto sample = button.read_snapshot();
        if (sample.has_port_data &&
            (!have_previous_sample || sample.raw_port0 != previous_raw_port0)) {
            const bool pin_high =
                (sample.raw_port0 & delcom::SafetyButton::kButtonMask) != 0;
            std::cout << "Ingresso grezzo: P0.0=" << pin_level_name(pin_high)
                      << " raw_P0=" << static_cast<unsigned>(sample.raw_port0)
                      << '\n' << std::flush;
            previous_raw_port0 = sample.raw_port0;
            have_previous_sample = true;
        }
        if (sample.fault || !sample.has_port_data) {
            std::cerr << "FAIL: comunicazione/fault Delcom";
            if (!sample.error.empty()) std::cerr << ": " << sample.error;
            std::cerr << '\n';
            return false;
        }
        if (sample.state == wanted_state) {
            stable_level =
                (sample.raw_port0 & delcom::SafetyButton::kButtonMask) != 0;
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
    }
    return false;
}

void usage(const char* program) {
    std::cerr << "Uso: " << program
              << " [--serial SERIAL] [--interval-ms N] [--debounce-ms N]\n";
}
} // namespace

int main(int argc, char** argv) {
    std::string serial;
    unsigned interval_ms = delcom::device_config::kDefaultPollIntervalMs;
    unsigned debounce_ms = delcom::device_config::kDefaultDebounceMs;
    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--help" || arg == "-h") { usage(argv[0]); return 0; }
            if ((arg == "--serial" || arg == "--interval-ms" ||
                 arg == "--debounce-ms") && i + 1 >= argc)
                throw std::invalid_argument("valore mancante per " + arg);
            if (arg == "--serial") serial = argv[++i];
            else if (arg == "--interval-ms" || arg == "--debounce-ms") {
                const bool is_interval = arg == "--interval-ms";
                char* end = nullptr;
                const auto parsed = std::strtoul(argv[++i], &end, 10);
                if (!end || *end != '\0' || parsed == 0 || parsed > 60000)
                    throw std::invalid_argument(arg + " deve essere tra 1 e 60000 ms");
                (is_interval ? interval_ms : debounce_ms) =
                    static_cast<unsigned>(parsed);
            } else if (arg != "--serial" && arg != "--interval-ms" &&
                       arg != "--debounce-ms") {
                throw std::invalid_argument("opzione sconosciuta: " + arg);
            }
        }

        delcom::DeviceIdentity identity;
        identity.serial_number = serial;
        auto transport = delcom::open_hidapi_transport(identity);
        delcom::SafetyButton button(
            std::move(transport), std::chrono::milliseconds(debounce_ms));
        std::signal(SIGINT, stop_test);
        std::signal(SIGTERM, stop_test);

        std::cout << "Delcom Safety Button collegato; verifica comunicazione e fault.\n";
        if (!serial.empty()) std::cout << "Seriale USB selezionato: " << serial << '\n';
        std::cout << "Pulsante su P0.0, attivo basso. Assicurati che sia "
                     "fisicamente NON premuto, poi premi INVIO.\n"
                  << std::flush;
        std::string confirmation;
        if (!std::getline(std::cin, confirmation))
            return keep_running ? 1 : 130;

        bool released_level = false;
        if (!wait_for_button_state(button, delcom::ButtonState::Released,
                                   interval_ms, released_level))
            return keep_running ? 1 : 130;
        std::cout << "RILASCIATO stabile: P0.0="
                  << pin_level_name(released_level)
                  << ". Ora premi e mantieni il pulsante...\n" << std::flush;

        bool pressed_level = true;
        if (!wait_for_button_state(button, delcom::ButtonState::Pressed,
                                   interval_ms, pressed_level))
            return keep_running ? 1 : 130;
        std::cout << "PRESSIONE RILEVATA: P0.0="
                  << pin_level_name(pressed_level)
                  << " stabile. Ora rilascia il pulsante...\n" << std::flush;

        if (!wait_for_button_state(button, delcom::ButtonState::Released,
                                   interval_ms, released_level))
            return keep_running ? 1 : 130;
        std::cout << "RILASCIO RILEVATO: P0.0="
                  << pin_level_name(released_level) << " stabile.\n";
        std::cout << "TEST SUPERATO: P0.0 e' cambiato e poi e' tornato allo stato rilasciato.\n";
        button.close();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test pulsante: " << error.what() << '\n';
        usage(argv[0]);
        return 1;
    }
}
