import time
import hid

VENDOR_ID = 0x0FC5
PRODUCT_ID = 0xB080
TARGET_USAGE_PAGE = 0xFF00
BUTTON_MASK = 0x08  # Bit 3 del byte P2 (res[3])
DEBOUNCE_SEC = 0.05


def find_delcom_vendor_collection():
    devs = [
        d for d in hid.enumerate(VENDOR_ID, PRODUCT_ID)
        if d.get("usage_page") == TARGET_USAGE_PAGE
    ]
    return devs[0] if devs else None


def read_bit3(device: hid.device) -> int:
    res = device.get_feature_report(100, 9)
    if not res or len(res) < 4:
        raise RuntimeError("Risposta feature report incompleta dal dispositivo")
    p2 = res[3]
    return 1 if (p2 & BUTTON_MASK) else 0


def on_button_change(new_state: int):
    print(f"\n>>> È successo qualcosa! Nuovo stato bit3 = {new_state}")
    if new_state == 1:
        print(">>> Azione: stato BIT3=1 attivo (verifica se nel tuo cablaggio è premuto o rilasciato).")
    else:
        print(">>> Azione: stato BIT3=0 attivo.")


def main():
    info = find_delcom_vendor_collection()
    if not info:
        print("Dispositivo Delcom (Col01 / 0xFF00) non trovato.")
        return

    dev = hid.device()
    try:
        dev.open_path(info["path"])
        dev.set_nonblocking(1)

        stable_state = read_bit3(dev)
        candidate_state = stable_state
        last_change_time = time.monotonic()

        print(f"Connesso a: {info.get('product_string')} (SN: {info.get('serial_number')})")
        print(f"Stato iniziale bit3 = {stable_state}")

        last_prompt_time = 0.0
        while True:
            now = time.monotonic()

            if now - last_prompt_time >= 1.5:
                print(f"Schiaccia il pulsante... (stato attuale bit3={stable_state})", end="\r", flush=True)
                last_prompt_time = now

            current_state = read_bit3(dev)

            if current_state != candidate_state:
                candidate_state = current_state
                last_change_time = now
            elif (now - last_change_time) >= DEBOUNCE_SEC and candidate_state != stable_state:
                stable_state = candidate_state
                on_button_change(stable_state)
                last_prompt_time = 0.0  # Forza ristampa pulita del prompt dopo l'evento

            time.sleep(0.01)

    except KeyboardInterrupt:
        print("\nUscita richiesta dall'utente.")
    except Exception as exc:
        print(f"\n[FAULT / ERRORE COMUNICAZIONE] {exc}")
    finally:
        dev.close()
        print("Dispositivo chiuso.")


if __name__ == "__main__":
    main()