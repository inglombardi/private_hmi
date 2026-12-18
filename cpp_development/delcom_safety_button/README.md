# Delcom 706601 Safety Button driver (C++17)

This library reads the Delcom 706601 button through USB HID. On the tested
unit (USB serial `240897`), report 100 byte 0 is Port 0 and P0.0 (`bit 0`,
mask `0x01`) is the button input. Captures show `P0=0xff` released and
`P0=0xfe` pressed, so the input is active-low. Report 103 provides device
error bytes.

## Safety behavior

`read_snapshot()` returns `Unknown`, sets `fault=true`, and makes
`permits_operation()` false if a port read, fault read, report validation, or
debounce confirmation fails. A reported device error also makes
`permits_operation()` false. The default debounce interval is 50 ms; until a
level remains unchanged for that interval, the state is `Unknown`. The caller
must request its system safe stop whenever `permits_operation()` is false and
must not keep using the last good sample.
The USB button and this driver are not a certified safety controller and do
not replace an independent safety circuit or risk assessment.

The mapping and polarity are confirmed for USB serial `240897` by the raw
capture in `python_development/PRINTOUT_test_1_cmds_py.txt`: five samples in
each physical state showed `CMD 100 byte 0` changing `FF -> FE -> FF`.
This confirms the input mapping and polarity, not safety certification or the
absence of contact bounce shorter than the 100 ms sample interval.

## Build and validate

Run the commands below from the repository root. C++17 is required. The
offline driver tests need only a C++ compiler; the USB transport additionally
needs hidapi development headers and library.

### Windows with Clang (offline tests)

In a VS Code terminal where `clang++` is on `PATH`:

```powershell
clang++ -std=c++17 -Wall -Wextra -Wpedantic `
  -I cpp_development/delcom_safety_button/include `
  cpp_development/delcom_safety_button/src/driver.cpp `
  cpp_development/delcom_safety_button/tests/driver_test.cpp `
  -o cpp_development/delcom_safety_button/driver_test.exe
.\cpp_development\delcom_safety_button\driver_test.exe
```

Or use CMake for the offline tests (no HIDAPI required):

```powershell
cmake -S cpp_development/delcom_safety_button `
  -B cpp_development/delcom_safety_button/build `
  -DDELCOM_ENABLE_HIDAPI=OFF
cmake --build cpp_development/delcom_safety_button/build
ctest --test-dir cpp_development/delcom_safety_button/build --output-on-failure
```

### WSL (offline tests)

From the mounted repository directory in WSL:

```bash
sudo apt update
sudo apt install build-essential cmake
cmake -S cpp_development/delcom_safety_button \
  -B cpp_development/delcom_safety_button/build \
  -DDELCOM_ENABLE_HIDAPI=OFF
cmake --build cpp_development/delcom_safety_button/build
ctest --test-dir cpp_development/delcom_safety_button/build --output-on-failure
```

### openSUSE (build, tests, and hardware monitor)

Install the compiler, Make, CMake, pkg-config, USB utilities, and hidapi
development package with the shared setup script. openSUSE publishes the
development package as `libhidapi-devel`; it provides HIDAPI headers and
backend libraries. [openSUSE package repository](https://download.opensuse.org/download/repositories/hardware/openSUSE_Tumbleweed/x86_64/)

```bash
cd cpp_development/target_test
bash ./install_deps.sh
cd ../delcom_safety_button
make test
make monitor
```

For the interactive hardware press/release test, use the dedicated
[`cpp_development/target_test`](../target_test/README.md) directory.

The monitor uses the confirmed active-low polarity. Run it from the driver
directory:

```bash
./build/delcom_safety_button_monitor --serial 240897
```

Or build and launch with the helper script:

```bash
bash ./run.sh --serial 240897
```

Omit `--serial` if only one matching Delcom unit is connected. The program
polls every 50 ms by default; `--interval-ms 100` sets another polling
interval. Stop it with Ctrl+C. `make test` needs no HID hardware and validates
button mapping, debounce, fault, and communication-failure handling.

This is USB HID communication, so there is no COM/tty port to configure. The
driver discovers the USB device by VID `0x0FC5` and PID `0xB080`; the selected
USB serial descriptor distinguishes identical devices. On the unit tested for
this task, the QR-code label says `240893`, but `iSerial` from
`sudo lsusb -v -d 0fc5:b080` is `240897`. Use the USB descriptor value with
`--serial`; see [`target_test/README_usb.md`](../target_test/README_usb.md) for
the discovery steps and openSUSE troubleshooting.

The Makefiles use HIDAPI's `hidapi-libusb` backend by default because it was
verified with this unit. If opening the device fails, check the permissions
and ACL on its `/dev/bus/usb/BBB/DDD` node. Grant the logged-in user access
through a narrowly matched udev/seat policy, then unplug and reconnect the
device. Avoid `chmod 777` and do not run the process permanently as root just
to bypass HID permissions.

### Build the USB transport

Install the hidapi development package for the selected compiler/toolchain,
then run the same CMake commands with `-DDELCOM_ENABLE_HIDAPI=ON`. If CMake
does not find the package automatically, set `HIDAPI_INCLUDE_DIR` and
`HIDAPI_LIBRARY` to its include directory and library file. For example, on
Debian/Ubuntu WSL install `libhidapi-dev` first. Building under WSL validates
the library, but accessing the physical USB device from WSL also requires USB
device passthrough to that WSL distribution; native Windows is the simpler
route for testing the connected button.

For an offline-only build, callers can supply their own `ITransport`
implementation and leave `DELCOM_ENABLE_HIDAPI` disabled.

## Critical files

- `include/delcom_safety_button/driver.hpp`: public API, button/fault states,
  and fail-closed `permits_operation()` decision.
- `include/delcom_safety_button/device_config.hpp`: VID/PID, report layout,
  confirmed P0.0 mapping/polarity, and debounce default.
- `src/driver.cpp`: report decoding, debounce, and fail-closed fault handling.
- `src/hidapi_transport.cpp`: USB HID enumeration and physical I/O.
- `src/monitor.cpp`: executable polling example; reports state and faults but
  does not connect to or command a Phoenix safe-stop circuit.
- `tests/driver_test.cpp`: hardware-independent protocol/logic checks.
- `Makefile` and `run.sh`: openSUSE build, offline test, and monitor launch.

## Example

```cpp
#include "delcom_safety_button/hidapi_transport.hpp"

delcom::DeviceIdentity id;
id.serial_number = "240897"; // USB descriptor serial for the tested unit
auto transport = delcom::open_hidapi_transport(id);
delcom::SafetyButton button(std::move(transport));
const auto sample = button.read_snapshot();
if (!sample.permits_operation()) {
    // Trigger Phoenix's defined safe-stop path; UNKNOWN is not a valid release.
}
```

## Device evidence and limits

Report 100 byte 0 is Port 0 per USBIOHID Rev. 8; the tested unit's P0.0
transition and active-low polarity were verified from physical press/release
captures. Report 103 bytes 4-6 are treated as SysErr, CmdErr and GenErr.
Debounce timing and the Phoenix safe-stop action must still be validated for
the target system. This USB button and software are not a certified safety
controller.
