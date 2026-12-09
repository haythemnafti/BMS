#!/usr/bin/env python3
"""Passerelle LoRa -> MQTT/JSON -> ThingsBoard.

Lit sur un port série les trames reçues par un module LoRa « récepteur »
(une ligne par trame : ``<hex>[,rssi[,snr]]``), les décode (trame BMS de 18
octets) et les publie en JSON sur ThingsBoard (topic v1/devices/me/telemetry,
jeton d'accès du device en nom d'utilisateur MQTT).

Exemple :
    python3 gateway.py --port /dev/ttyUSB0 --host thingsboard.example.com --token XXXX
Test sans matériel :
    python3 gateway.py --hex 0101640ec10dc00d... --dry-run
"""
import argparse
import json
import struct
import sys
import time

FRAME = struct.Struct("<BB4HhhBBBB")  # 18 octets, little-endian
STATES = ["INIT", "IDLE", "CHARGING", "DISCHARGING", "FAULT"]
FAULTS = ["OV", "UV", "OC_CHG", "OC_DSG", "SC", "OT", "UT", "SENSOR"]


def decode(raw: bytes) -> dict:
    if len(raw) != FRAME.size:
        raise ValueError(f"longueur {len(raw)} != {FRAME.size}")
    node, seq, c1, c2, c3, c4, cur, temp, soc, state, faults, bal = FRAME.unpack(raw)
    return {
        "node": node,
        "seq": seq,
        "cell1_mv": c1, "cell2_mv": c2, "cell3_mv": c3, "cell4_mv": c4,
        "pack_v": round((c1 + c2 + c3 + c4) / 1000.0, 3),
        "cell_delta_mv": max(c1, c2, c3, c4) - min(c1, c2, c3, c4),
        "current_a": round(cur / 1000.0, 3),
        "temp_c": round(temp / 10.0, 1),
        "soc_pct": soc,
        "state": STATES[state] if state < len(STATES) else str(state),
        "fault_flags": faults,
        "faults": ",".join(n for i, n in enumerate(FAULTS) if faults & (1 << i)) or "NONE",
        "balancing": bal,
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("--port", help="port série du récepteur LoRa")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--host", default="localhost")
    ap.add_argument("--mqtt-port", type=int, default=1883)
    ap.add_argument("--token", default="", help="jeton d'accès ThingsBoard du device")
    ap.add_argument("--hex", help="décode une trame hexadécimale puis quitte")
    ap.add_argument("--dry-run", action="store_true", help="n'envoie rien en MQTT")
    args = ap.parse_args()

    if args.hex:
        print(json.dumps(decode(bytes.fromhex(args.hex)), indent=2))
        return 0

    if not args.port:
        ap.error("--port requis (ou --hex)")

    import serial  # pyserial
    client = None
    if not args.dry_run:
        import paho.mqtt.client as mqtt
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        client.username_pw_set(args.token)
        client.connect(args.host, args.mqtt_port, keepalive=60)
        client.loop_start()

    with serial.Serial(args.port, args.baud, timeout=1) as ser:
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            if not line:
                continue
            parts = line.split(",")
            try:
                values = decode(bytes.fromhex(parts[0]))
            except ValueError as exc:
                print(f"trame ignorée ({exc}): {line}", file=sys.stderr)
                continue
            if len(parts) > 1:
                values["rssi_dbm"] = float(parts[1])
            if len(parts) > 2:
                values["snr_db"] = float(parts[2])
            payload = json.dumps({"ts": int(time.time() * 1000), "values": values})
            print(payload)
            if client:
                client.publish("v1/devices/me/telemetry", payload, qos=1)


if __name__ == "__main__":
    sys.exit(main())
