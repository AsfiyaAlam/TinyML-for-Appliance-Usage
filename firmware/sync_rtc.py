"""Set Karachi time via USB and verify advancing readings after dashboard restart."""
import configparser
import re
import sys
import time
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo

import serial

config = configparser.ConfigParser()
root = Path(__file__).resolve().parents[1]
config.read([root / "platformio.ini", root / "platformio.local.ini"])
port = sys.argv[1] if len(sys.argv) > 1 else config.get("env", "upload_port", fallback=None)
zone = ZoneInfo("Asia/Karachi")


def sync(usb):
    usb.reset_input_buffer()
    deadline = time.monotonic() + 32
    sent = confirmed = dashboard = False
    previous = None
    usb.write(b"I")
    while time.monotonic() < deadline:
        line = usb.readline().decode(errors="replace").strip()
        if line.startswith("HEALTH "):
            print(line)
            continue
        if line.startswith("RTC read failed") or line == "SYNC FAILED":
            sys.exit(line + " Check the RTC, LED states and stored timestamps.")
        status = re.match(r"RTC_local_seconds=(\d+) .*manual=(\d{3}) history=(\d)", line)
        if not sent and (status or line.startswith(("RTC=", "RTC responded"))):
            dashboard = bool(status)
            if dashboard and status[2] != "000":
                sys.exit("Switch all indicators off before syncing the RTC.")
            usb.write(f"SET {int(time.time())}\n".encode())
            sent = True
        elif line == "SYNC OK" and sent:
            confirmed = True
            print("RTC write confirmed. Waiting for two advancing readings.")
        elif confirmed and (status if dashboard else line.startswith("RTC=")):
            if dashboard:
                print(line)
                if status[3] != "1":
                    sys.exit("Clock or history unavailable after restart.")
                seconds = int(status[1])
                stamp = seconds - 5 * 3600
            else:
                print(line)
                if "|" in line:
                    sys.exit("Clock warning remains active.")
                stamp = datetime.fromisoformat(line[4:]).replace(tzinfo=zone).timestamp()
            if abs(time.time() - stamp) > 3:
                sys.exit("RTC differs from laptop by more than three seconds.")
            if previous is not None and stamp > previous:
                print("Verified advancing Karachi time", datetime.fromtimestamp(stamp, zone))
                return
            previous = stamp
    sys.exit("Sync timed out. Close Serial Monitor and check the dashboard or hardware_test firmware.")


if __name__ == "__main__":
    if not port:
        sys.exit("Pass the USB port, e.g. python firmware/sync_rtc.py /dev/ttyUSB0")
    usb = serial.Serial(None, 115200, timeout=0.6, exclusive=True)
    usb.port = port
    usb.dtr = usb.rts = False
    with usb:
        sync(usb)
