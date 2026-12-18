# Delcom USB HID I/O Protocol, PDU Parsing, and Command Guide

This document explains how **PDU (Protocol Data Unit) / HID report parsing** and **Read / Write request–reply commands** work for Delcom USB HID I/O devices (`VID = 0x0FC5`, `PID = 0xB080`), with special focus on `test_button_loop.py` and how it compares with `DelcomPython.py` and the *USB IO HID Datasheet* (Rev. 8).

---

## 1. High-Level Communication Model

There are two ways to talk to a Delcom USB HID device from Python:

1. **HID Feature Reports via `hidapi` (`test_button_loop.py`)**
   * Enumerates HID interfaces matching `VENDOR_ID = 0x0FC5` and `PRODUCT_ID = 0xB080`, filtering by `usage_page == 0xFF00` (`TARGET_USAGE_PAGE`).
   * Opens the interface by path (`dev.open_path(info["path"])`) and reads feature reports using `device.get_feature_report(report_id, length)`.
2. **USB Control Transfers via `PyUSB` (`DelcomPython.py`)**
   * Finds the USB device (`idVendor=0x0FC5`, `idProduct=0xB080`), claims interface `0`, and sends raw USB control requests (`ctrl_transfer`):
     * **Write (OUT)**: `bmRequestType = 0x21`, `bRequest = 0x09` (`SET_REPORT`), `wValue = 0`, `wIndex = 0x0000`, `data = <packed PDU>`.
     * **Read (IN)**: `bmRequestType = 0xA1`, `bRequest = 0x01` (`GET_REPORT`), `wValue = RxCmd`, `wIndex = 0`, `wLength = RxLen` (typically `8` or `16`).

---

## 2. PDU (Packet / Report) Structure

### A. TX Write Packet Format (Host → Device)
Per Section 6.2 & 6.4 of the datasheet, write commands use `MajorCmd = 101` (8-byte command) or `MajorCmd = 102` (16-byte command):

| Offset | Field | Size | Description |
| :--- | :--- | :--- | :--- |
| `0` | `MajorCmd` | 1 byte | `101` for 8-byte write command; `102` for 16-byte write command |
| `1` | `MinorCmd` | 1 byte | Specific write sub-command (e.g., `1` = Write Port 0, `12` = Set/Reset Port 1 pins, `20` = Clock/Flash enable/disable, `34` = PWM duty) |
| `2` | `DataLSB` | 1 byte | Command-specific LSB parameter |
| `3` | `DataMSB` | 1 byte | Command-specific MSB parameter |
| `4..7` | `DataHID[0..3]` | 4 bytes | Additional HID parameters (used by commands such as `63` and `77`) |
| `8..15` | `DataExt[0..7]` | 8 bytes | Optional extension bytes (included when `MajorCmd == 102`) |

In `DelcomPython.py`, `SendPacket(...)` packs this binary PDU in **little-endian** format:
* `MajorCmd == 101`: `struct.pack('<BBBBI', MajorCmd, MinorCmd, DataLSB, DataMSB, DataHID)` (8 bytes).
* `MajorCmd == 102`: `struct.pack('<BBBBIQ', MajorCmd, MinorCmd, DataLSB, DataMSB, DataHID, DataExt)` (16 bytes).

### B. RX Read Packet / Feature Report & PDU Parsing
Per Section 6.3 & 6.5 of the datasheet, read commands return **8 to 16 bytes** (`ReadData[0..15]`) depending on the command.

#### How `test_button_loop.py` Parses the PDU
In `test_button_loop.py`, the loop polls the button state by issuing a feature read for command `100` (`Read ports 0 and port 1`):

```python
BUTTON_MASK = 0x08  # Bit 3 of byte P2 (res[3])

def read_bit3(device: hid.device) -> int:
    res = device.get_feature_report(100, 9)
    if not res or len(res) < 4:
        raise RuntimeError("Risposta feature report incompleta dal dispositivo")
    p2 = res[3]
    return 1 if (p2 & BUTTON_MASK) else 0
