"""
code.py — NX-Edge MK1 CircuitPython Hardware Bring-Up & Self-Test.

Copy `examples/lib/nx_edge.py` to `CIRCUITPY/lib/nx_edge.py` and this file to
`CIRCUITPY/code.py`, then open the USB Serial REPL (115200 baud).
"""

import gc
import os
import time
import wifi

from nx_edge import (
    ADDR_FUEL_GAUGE,
    ADDR_IMU_BNO085,
    ADDR_RTC_3028,
    NXEdge,
)

print("\n============================================================")
print("       NX-Edge MK1 — CircuitPython Bring-Up Self-Test       ")
print("============================================================")

edge = NXEdge()

# 1. Heap / PSRAM check
gc.collect()
free_kb = gc.mem_free() / 1024.0
print(f"[INFO] Free Python heap (incl. PSRAM): {free_kb:.1f} KB")

# 2. Power & USB Detect
print(f"[PASS] USB VBUS (~PG GPIO21): {'Connected' if edge.usb_connected else 'Battery Only'}")
print(f"[PASS] BOOT button (GPIO0):   {'PRESSED' if edge.boot_pressed else 'Released'}")

# 3. Shared I2C Bus Scan
addrs = edge.scan_i2c()
print(f"[{'PASS' if len(addrs) >= 3 else 'WARN'}] I2C scan ({len(addrs)} found): "
      + ", ".join(f"0x{a:02X}" for a in addrs))

# 4. MAX17048 Fuel Gauge
if ADDR_FUEL_GAUGE in addrs:
    fg = edge.fuel_gauge
    print(f"[PASS] MAX17048 @ 0x36: Ver=0x{fg.version:04X} | "
          f"Vcell={fg.voltage:.3f} V | SOC={fg.percent:.1f}% | Rate={fg.charge_rate:+.2f}%/h")
else:
    print("[FAIL] MAX17048 @ 0x36 not found (note: powered from VBAT)")

# 5. RV-3028-C7 RTC + live 1.15s oscillator tick check
if ADDR_RTC_3028 in addrs:
    rtc = edge.rtc
    t1 = rtc.unix_time
    time.sleep(1.15)
    t2 = rtc.unix_time
    y, mo, d, h, mi, s, _ = rtc.datetime_tuple
    tick_ok = t2 > t1
    print(f"[{'PASS' if tick_ok else 'WARN'}] RV-3028-C7 @ 0x52: ID=0x{rtc.hardware_id:02X} | "
          f"Bkup(0x37)=0x{rtc.backup_config:02X} | "
          f"{y:04d}-{mo:02d}-{d:02d} {h:02d}:{mi:02d}:{s:02d} | Tick={'OK' if tick_ok else 'STALLED'}")
else:
    print("[FAIL] RV-3028-C7 @ 0x52 not found")

# 6. BNO085 9-DOF IMU ACK
if ADDR_IMU_BNO085 in addrs:
    print("[PASS] BNO085 @ 0x4A ACKed (use adafruit_bno08x for full 9-DOF fusion)")
else:
    print("[FAIL] BNO085 @ 0x4A not found")

# 7. Native 4-Bit MicroSD (sdioio)
try:
    edge.mount_sd("/sd")
    files = os.listdir("/sd")
    print(f"[PASS] MicroSD (4-bit SDIO) mounted at /sd ({len(files)} top-level item(s))")
except Exception as err:
    print(f"[SKIP] MicroSD not mounted ({err})")

# 8. Dual-Antenna BGS12WN6 Wi-Fi RSSI comparison
for use_ufl, label in ((False, "Ceramic (RF_CTRL=LOW)"), (True, "U.FL (RF_CTRL=HIGH)")):
    edge.external_antenna = use_ufl
    time.sleep(0.05)
    nets = sorted(wifi.radio.start_scanning_networks(), key=lambda n: n.rssi, reverse=True)
    wifi.radio.stop_scanning_networks()
    top = f"{nets[0].ssid!r} @ {nets[0].rssi} dBm" if nets else "none"
    print(f"[INFO] Wi-Fi {label}: {len(nets)} AP(s) | strongest: {top}")
edge.external_antenna = False

# 9. Indicators + VN power-cut test
print("[TEST] Cycling User LED (D3) & onboard NeoPixel (U8)...")
edge.led = True
for rgb in ((32, 0, 0), (0, 32, 0), (0, 0, 32)):
    edge.set_pixel(*rgb)
    time.sleep(0.25)
edge.clear_pixel(cut_power=True)
edge.led = False

# 10. Optional speaker chime (uncomment when 4-8 Ohm speaker is connected to J2!)
# edge.play_tone(587, 0.09, volume=0.18)
# edge.play_tone(880, 0.14, volume=0.18)

print("=== Bring-Up Complete — entering LED heartbeat loop ===")
while True:
    edge.led = not edge.led
    time.sleep(0.5)
