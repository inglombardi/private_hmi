import time

VID = 0x0FC5
PID = 0xB080


def send_cmd_8(dev, minor, lsb=0, msb=0, hid_data=(0, 0, 0, 0)):
    pkt = bytes([101, minor, lsb, msb, *hid_data[:4]])
    dev.send_feature_report(pkt)


def read_cmd_buf_8(dev):
    # ReadCmd 101 restituisce gli ultimi 8 byte del command buffer
    buf = bytearray([101] + [0] * 7)
    res = dev.get_feature_report(101, 8)
    return bytes(res) if res else bytes(buf)


def test_command_buffer_loop(dev, iterations=100):
    for i in range(iterations):
        lsb = i & 0xFF
        msb = (0xA0 + (i & 0x0F)) & 0xFF
        hid = (1, 2, 3, i & 0xFF)
        send_cmd_8(dev, minor=0, lsb=lsb, msb=msb, hid_data=hid)
        time.sleep(0.012)
        echo = read_cmd_buf_8(dev)
        expected = bytes([101, 0, lsb, msb, *hid])
        assert echo == expected, f"Mismatch all'iterazione {i}: atteso {expected.hex()}, letto {echo.hex()}"
    print(f"OK: {iterations} cicli di echo sul command buffer completati.")


def test_scratchpad(dev):
    pattern = [0x11, 0x22, 0x44, 0x88, 0xAA, 0x55, 0xF0, 0x0F]

    for addr, val in enumerate(pattern):
        send_cmd_8(dev, minor=37, lsb=val, msb=addr)
        time.sleep(0.012)

    # ReadCmd 7 legge gli 8 byte dello scratch pad
    raw = dev.get_feature_report(7, 8)
    assert raw is not None and len(raw) >= 8, "Lettura scratch pad fallita"
    read_back = list(raw[:8])
    assert read_back == pattern, f"Scratch pad errato: {read_back} != {pattern}"

    # Pulizia a zero
    for addr in range(8):
        send_cmd_8(dev, minor=37, lsb=0x00, msb=addr)
        time.sleep(0.012)

    print("OK: scrittura, verifica e reset dello scratch pad riuscita.")


def test_event_counter_poll(dev, pin_mask=0x01, duration_s=5.0, poll_interval_s=0.5):
    # Abilita event counter sui pin in pin_mask, disabilita gli altri (0xFF ^ pin_mask)
    disable_mask = (~pin_mask) & 0xFF
    send_cmd_8(dev, minor=38, lsb=pin_mask, msb=disable_mask)
    time.sleep(0.012)

    total_events = 0
    deadline = time.monotonic() + duration_s

    try:
        while time.monotonic() < deadline:
            time.sleep(poll_interval_s)
            raw = dev.get_feature_report(8, 8)
            assert raw is not None and len(raw) >= 5, "Lettura event counter fallita"
            # Byte 0..3: contatore 32-bit (verifica endianness sul tuo hardware), byte 4: overflow
            count = int.from_bytes(raw[0:4], byteorder="little")
            overflow = raw[4]
            if overflow == 0xFF:
                print("ATTENZIONE: overflow dell'event counter rilevato!")
            if count > 0:
                total_events += count
                print(f"Rilevati {count} eventi (totale: {total_events})")
    finally:
        # Disabilita tutti i pin dell'event counter
        send_cmd_8(dev, minor=38, lsb=0x00, msb=0xFF)

    print(f"OK: test event counter terminato. Eventi totali: {total_events}")



def test_system_and_ports_read(dev):
    ports = dev.get_feature_report(100, 8)
    sys_vars = dev.get_feature_report(9, 8)
    fw_info = dev.get_feature_report(10, 8)
    errors = dev.get_feature_report(103, 8)

    assert ports and len(ports) >= 4, "ReadCmd 100 non valido"
    assert sys_vars and len(sys_vars) >= 8, "ReadCmd 9 non valido"
    assert fw_info and len(fw_info) >= 8, "ReadCmd 10 non valido"
    assert errors and len(errors) >= 7, "ReadCmd 103 non valido"

    print(f"Port0=0x{ports[0]:02X}, Port1=0x{ports[1]:02X}, ClkEn=0x{ports[2]:02X}, Port2=0x{ports[3]:02X}")
    print(f"FW ver={fw_info[4]} ({fw_info[5]}/{fw_info[6]}/{fw_info[7]}), Serial={fw_info[0:4].hex()}")
    print(f"System errors -> SysErr=0x{errors[4]:02X}, CmdErr=0x{errors[5]:02X}, GenErr=0x{errors[6]:02X}")


def test_pwm_sweep(dev, pin=0, steps=(10, 50, 90, 100), delay_s=0.4):
    assert 0 <= pin <= 3, "Il PWM è supportato solo sui pin P1.0..P1.3"
    for duty in steps:
        assert 0 <= duty <= 100
        send_cmd_8(dev, minor=34, lsb=pin, msb=duty)
        time.sleep(delay_s)
    # Duty 100 riporta il pin allo stato normale / disabilita PWM
    send_cmd_8(dev, minor=34, lsb=pin, msb=100)
    print(f"OK: sweep PWM su P1.{pin} completato.")