#!/usr/bin/env python3
"""Interactively dump Delcom HID reports with the button released and pressed."""

import argparse
import ctypes
import ctypes.util
import sys
import time


VENDOR_ID = 0x0FC5
PRODUCT_ID = 0xB080
DEFAULT_SERIAL = "240897"
REPORTS = ((100, 8), (104, 16))


def positive_int(value):
    parsed = int(value)
    if parsed < 1:
        raise argparse.ArgumentTypeError("must be greater than zero")
    return parsed


def load_hidapi():
    errors = []
    for backend in ("hidapi-libusb", "hidapi-hidraw"):
        library_name = ctypes.util.find_library(backend)
        if not library_name:
            continue
        try:
            library = ctypes.CDLL(library_name)
        except OSError as error:
            errors.append(f"{library_name}: {error}")
            continue

        library.hid_init.restype = ctypes.c_int
        library.hid_open.argtypes = [
            ctypes.c_ushort,
            ctypes.c_ushort,
            ctypes.c_wchar_p,
        ]
        library.hid_open.restype = ctypes.c_void_p
        library.hid_get_feature_report.argtypes = [
            ctypes.c_void_p,
            ctypes.POINTER(ctypes.c_ubyte),
            ctypes.c_size_t,
        ]
        library.hid_get_feature_report.restype = ctypes.c_int
        library.hid_error.argtypes = [ctypes.c_void_p]
        library.hid_error.restype = ctypes.c_wchar_p
        library.hid_close.argtypes = [ctypes.c_void_p]
        library.hid_exit.restype = ctypes.c_int
        return library, library_name

    details = "; ".join(errors)
    message = "Could not load HIDAPI (tried hidapi-libusb and hidapi-hidraw)"
    if details:
        message += f": {details}"
    raise RuntimeError(message)


def error_text(library, device):
    return library.hid_error(device) or "no HIDAPI error details"


def read_feature_report(library, device, command, length):
    buffer = (ctypes.c_ubyte * length)()
    buffer[0] = command
    received = library.hid_get_feature_report(device, buffer, length)
    if received < 0:
        raise RuntimeError(
            f"Feature report {command} read failed: {error_text(library, device)}"
        )
    return bytes(buffer[:received])


def capture_stage(library, device, label, prompt, samples, interval_ms):
    input(f"\n{prompt}\nPremi INVIO per acquisire lo stato {label}...")
    latest = {}
    for sample_number in range(1, samples + 1):
        print(f"  Campione {sample_number}/{samples}")
        for command, length in REPORTS:
            data = read_feature_report(library, device, command, length)
            latest[command] = data
            encoded = " ".join(f"{byte:02X}" for byte in data)
            print(f"    CMD {command}: len={len(data)} bytes={encoded}")
        if sample_number < samples:
            time.sleep(interval_ms / 1000)
    return latest


def print_differences(label, before, after):
    print(f"\nDifferenze: {label}")
    found_difference = False
    for command, _ in REPORTS:
        old = before[command]
        new = after[command]
        if len(old) != len(new):
            print(
                f"  CMD {command}: lunghezze diverse "
                f"({len(old)} -> {len(new)} byte)"
            )
        for index in range(max(len(old), len(new))):
            old_byte = old[index] if index < len(old) else None
            new_byte = new[index] if index < len(new) else None
            if old_byte != new_byte:
                found_difference = True
                old_text = "--" if old_byte is None else f"{old_byte:02X}"
                new_text = "--" if new_byte is None else f"{new_byte:02X}"
                xor_text = (
                    "--"
                    if old_byte is None or new_byte is None
                    else f"{old_byte ^ new_byte:02X}"
                )
                print(
                    f"  CMD {command} byte[{index}]: "
                    f"{old_text} -> {new_text}, XOR={xor_text}"
                )
    if not found_difference:
        print("  Nessuna differenza nei byte acquisiti.")


def parse_args():
    parser = argparse.ArgumentParser(
        description=(
            "Read-only interactive dump of Delcom HID reports 100 and 104. "
            "The script prints raw bytes and does not assume the button bit."
        )
    )
    parser.add_argument(
        "--serial",
        default=DEFAULT_SERIAL,
        help=f"USB serial number (default: {DEFAULT_SERIAL})",
    )
    parser.add_argument(
        "--samples",
        type=positive_int,
        default=5,
        help="number of samples to capture per state (default: 5)",
    )
    parser.add_argument(
        "--interval-ms",
        type=positive_int,
        default=100,
        help="delay between samples in milliseconds (default: 100)",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    library, library_name = load_hidapi()
    initialized = False
    device = None
    try:
        if library.hid_init() != 0:
            raise RuntimeError("hid_init failed")
        initialized = True

        serial = args.serial or None
        device = library.hid_open(VENDOR_ID, PRODUCT_ID, serial)
        if not device:
            raise RuntimeError(
                f"Could not open VID=0x{VENDOR_ID:04X} PID=0x{PRODUCT_ID:04X} "
                f"serial={args.serial!r}: {error_text(library, None)}"
            )

        print(f"HIDAPI: {library_name}")
        print(
            f"Connesso a VID=0x{VENDOR_ID:04X} PID=0x{PRODUCT_ID:04X}, "
            f"seriale USB={args.serial or '(primo dispositivo trovato)'}"
        )
        print(
            "Verranno acquisiti CMD 100 (8 byte richiesti) e CMD 104 "
            "(16 byte richiesti). I dati sono mostrati grezzi: lo script "
            "non interpreta CMD 104 né identifica un pin."
        )

        released = capture_stage(
            library,
            device,
            "RILASCIATO",
            "Lascia il pulsante fisicamente non premuto.",
            args.samples,
            args.interval_ms,
        )
        pressed = capture_stage(
            library,
            device,
            "PREMUTO",
            "Premi e mantieni premuto il pulsante.",
            args.samples,
            args.interval_ms,
        )
        released_again = capture_stage(
            library,
            device,
            "RILASCIATO DOPO LA PRESSIONE",
            "Rilascia il pulsante.",
            args.samples,
            args.interval_ms,
        )

        print_differences("rilasciato -> premuto", released, pressed)
        print_differences("premuto -> rilasciato", pressed, released_again)
        print_differences("rilasciato iniziale -> finale", released, released_again)
        print("\nAcquisizione completata.")
        return 0
    except (RuntimeError, OSError, EOFError) as error:
        print(f"Errore: {error}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("\nInterrotto dall'utente.")
        return 130
    finally:
        if device:
            library.hid_close(device)
        if initialized:
            library.hid_exit()


if __name__ == "__main__":
    raise SystemExit(main())
