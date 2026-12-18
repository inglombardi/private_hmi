# Delcom Safety Button USB Setup and Troubleshooting

This note records the openSUSE Leap 15.5 hardware test, the HIDAPI issue that
prevented the first runs, and the changes made to get the test connected.

## Device identity: QR label versus USB serial

The QR-code label on the tested button reads `240893`. The USB serial
descriptor reported by the connected unit is `240897`. The program's
`--serial` option matches the USB descriptor, so use `240897` for this unit.
The reason for the difference between the label and USB descriptor has not
been established.

`lsusb -t` does **not** show the USB serial. It shows USB topology, interface
classes, and kernel drivers. It showed the Delcom attached as a HID device
managed by `usbhid`. To read the USB descriptor serial, use:

```bash
lsusb -d 0fc5:b080
sudo lsusb -v -d 0fc5:b080 |
  grep -E 'iManufacturer|iProduct|iSerial'
```

The observed output included:

```text
iManufacturer           1 Delcom Products
iProduct                2 USB FS IO
iSerial                 3 240897
```

The project directory and QR label include `SN_240893`; do not assume that
value is the USB serial accepted by `--serial`. Check the descriptor on the
machine where the button is connected.

## What the programs do

The Delcom is a USB HID device (VID `0x0FC5`, PID `0xB080`), not a serial/COM
device. The C++ driver reads feature report 100 for the port state and feature
report 103 for device error flags. On the tested unit, the button is bit
`0x01` (P0.0) in byte 0 of report 100, active low: `0xFF` released and `0xFE`
pressed.

The interactive `button_test` uses this active-low mapping. The operator
confirms that the button is physically unpressed before starting; the test
waits for the driver to confirm RELEASED, then requires a debounced press and
release. Its default polling interval is 10 ms and debounce period is 50 ms.
It prints raw P0.0 changes and reports success only after detecting both
transitions without a communication error or device fault.
The test only reads the button and fault reports; it does not send a callback
to NEOS, command the LEDs, or trigger the machine's safe stop.

`make logic-test` is a separate offline test using a fake transport. It checks
driver logic and fault handling, not USB discovery, permissions, wiring, or
the physical button. A successful hardware connection message confirms that
the HID device opened; the final `TEST SUPERATO` message is needed to confirm
that physical press and release changed the raw input as expected.

## Dependencies and offline test

From `cpp_development/target_test`:

```bash
bash ./install_deps.sh
make logic-test && echo "Offline logic test passed"
```

The openSUSE package name is `pkg-config` (not `pkgconf-pkg-config` on the
tested Leap 15.5 repositories). HIDAPI development files are provided by
`libhidapi-devel`. The setup script invokes itself through `sudo bash`, so it
does not require the script's executable bit.

The offline test passed when the `driver_logic_test` executable returned
successfully to the shell prompt. The `&& echo` form above makes that result
explicit. It still does not test the connected hardware.

## HIDAPI backend finding and Makefile fix

The Makefiles initially selected HIDAPI's `hidraw` backend
(`hidapi-hidraw`). The USB device appeared in `lsusb`, but HIDAPI reported
`Delcom HID interface not found`. The existing `/dev/hidraw0` through
`/dev/hidraw2` nodes were identified as Logitech and Dell devices; no Delcom
hidraw node was exposed for this unit.

The installed `hidapi-libusb` backend was then tested. It first reported that
the interface could not be opened. That was a different stage: libusb could
enumerate the Delcom, but the device node had permissions:

```text
crw-rw-r-- 1 root root ... /dev/bus/usb/003/012
```

The logged-in user was not in group `root`, and "other" users had no write
permission. Opening a USB device through libusb requires read/write access.
After USB access was resolved, the hardware test successfully opened the
device and printed:

```text
Delcom Safety Button collegato; verifica comunicazione e fault.
Seriale USB selezionato: 240897
Pulsante su P0.0, attivo basso. Assicurati che sia fisicamente NON premuto, poi premi INVIO.
Ingresso grezzo: P0.0=HIGH raw_P0=255
RILASCIATO stabile: P0.0=HIGH. Ora premi e mantieni il pulsante...
Ingresso grezzo: P0.0=LOW raw_P0=254
PRESSIONE RILEVATA: P0.0=LOW stabile. Ora rilascia il pulsante...
Ingresso grezzo: P0.0=HIGH raw_P0=255
RILASCIO RILEVATO: P0.0=HIGH stabile.
TEST SUPERATO: P0.0 e' cambiato e poi e' tornato allo stato rilasciato.
```

Because `hidapi-libusb` is the backend verified with this hardware, both
Makefiles now default to `hidapi-libusb`. Override it if another target needs
the hidraw backend:

```bash
make HIDAPI_PACKAGE=hidapi-hidraw button-test
```

An older Delcom example found online uses the separate `libhid` API and
libusb-compat. That legacy route is not required here: the existing HIDAPI
transport works with its libusb backend. In the old sample, the return value
from the feature-report calls is also not assigned before it is checked, so
those checks do not reliably report I/O failures.

## USB permissions on openSUSE

If the test reports `Unable to open Delcom HID interface`, inspect the USB
device node. Its bus/device numbers can change after reconnecting:

```bash
lsusb -d 0fc5:b080
ls -l /dev/bus/usb/BBB/DDD
getfacl /dev/bus/usb/BBB/DDD
id
```

For the tested unit, a seat-scoped rule matching VID, PID, and the USB serial
grants access to the active desktop user without making the node world
writable. Create `/etc/udev/rules.d/70-delcom-safety-button.rules` with:

```udev
SUBSYSTEM=="usb", ENV{DEVTYPE}=="usb_device", ATTR{idVendor}=="0fc5", ATTR{idProduct}=="b080", ATTR{serial}=="240897", TAG+="uaccess"
```

Then reload rules and unplug/replug the button:

```bash
sudo udevadm control --reload-rules
```

Check `getfacl` again; the active user should have read/write access. Do not
use `chmod 777` on the USB node or run the program permanently as root.

## Build and run the physical button test

The Makefile now selects `hidapi-libusb` by default:

```bash
cd cpp_development/target_test
make button-test
make run
```

If the shell is already in `cpp_development/delcom_safety_button`, move to
the sibling test directory with `cd ../target_test`; do not repeat the
`cpp_development/` prefix from inside that directory.

No command-line arguments are needed when only one compatible Delcom is
connected. If more than one is present, select the intended device explicitly:
`make run ARGS="--serial 240897"`.

Before starting, ensure the physical button is unpressed. The test asks for
Enter, waits for a debounced RELEASED state on P0.0, then waits for debounced
press and release states. If P0.0 does not change when pressing, check the
button wiring and capture the port report again.

Do not concatenate the build and execution commands without a separator. For
example, `make button-test ./build/...` passes the program path to `make`. Use
the `make run ARGS="..."` target above, or run the executable as a separate
command after building.

## Continuous monitor

The separate monitor reports state and fault changes continuously. It does
not implement a NEOS callback or command a machine safe stop:

```bash
cd cpp_development/delcom_safety_button
make test
bash ./run.sh --serial 240897
```

The continuous monitor uses the confirmed active-low P0.0 mapping. Stop it
with Ctrl+C. The Delcom button and this software are not a certified
safety controller and do not replace the machine's independent safety
hardware or a validated risk assessment.
