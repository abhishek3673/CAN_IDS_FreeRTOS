# can_logger.py
# Reads Node B serial output, logs to timestamped CSV
# Usage: python can_logger.py --port COM3 --baud 115200

import serial
import csv
import argparse
from datetime import datetime
import re

def parse_args():
    p = argparse.ArgumentParser()
    p.add_argument("--port",  default="COM3",   help="Serial port")
    p.add_argument("--baud",  default=115200,    type=int)
    return p.parse_args()

def parse_line(line):
    """
    Expected format from task_serial:
    PKT:142 | ID:0x0C0 | D:07 D0 00 00 00 00 00 00 | AL:2 | FL:12
    """
    result = {
        "timestamp": datetime.now().isoformat(),
        "pkt":       None,
        "id":        None,
        "data":      None,
        "alerts":    None,
        "flood":     None,
        "raw":       line.strip()
    }
    try:
        pkt   = re.search(r"PKT:(\d+)",        line)
        id_   = re.search(r"ID:(0x[0-9A-Fa-f]+)", line)
        data  = re.search(r"D:([0-9A-Fa-f ]+)\|", line)
        alert = re.search(r"AL:(\d+)",          line)
        flood = re.search(r"FL:(\d+)",          line)

        if pkt:   result["pkt"]    = pkt.group(1)
        if id_:   result["id"]     = id_.group(1)
        if data:  result["data"]   = data.group(1).strip()
        if alert: result["alerts"] = alert.group(1)
        if flood: result["flood"]  = flood.group(1)
    except Exception:
        pass
    return result

def main():
    args = parse_args()
    filename = f"can_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
    
    print(f"[*] Opening {args.port} at {args.baud} baud")
    print(f"[*] Logging to {filename}")
    print("[*] Ctrl+C to stop\n")

    fields = ["timestamp", "pkt", "id", "data", "alerts", "flood", "raw"]

    with serial.Serial(args.port, args.baud, timeout=1) as ser, \
         open(filename, "w", newline="") as f:

        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()

        while True:
            try:
                line = ser.readline().decode("utf-8", errors="replace")
                if not line.strip():
                    continue

                row = parse_line(line)
                writer.writerow(row)
                f.flush()

                # Console print
                if row["id"]:
                    print(f"PKT:{row['pkt']} ID:{row['id']} DATA:{row['data']} AL:{row['alerts']} FL:{row['flood']}")
                elif "[ALERT]" in line:
                    print(f"  ⚠ {line.strip()}")
                else:
                    print(line.strip())

            except KeyboardInterrupt:
                print(f"\n[*] Stopped. Log saved: {filename}")
                break

if __name__ == "__main__":
    main()