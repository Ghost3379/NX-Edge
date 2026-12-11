# NX-Edge CircuitPython Board Support & Bring-Up Kit

Pre-built **CircuitPython** ESP32-S3 board definition (`boards/nx_edge/`) plus a zero-dependency Python helper library (`examples/lib/nx_edge.py`) and bring-up self-test (`examples/code.py`) for the **NX-Edge MK1** (`ESP32-S3FN8` + `APS6404L` 8 MB **QSPI** PSRAM).

---

## Directory Contents

```text
firmware/CircuitPython/
├── boards/nx_edge/             # Upstream-ready CircuitPython board definition
│   ├── mpconfigboard.h         # Board/MCU name, NEOPIXEL + NEOPIXEL_POWER, I2C, UART, BOOT
│   ├── mpconfigboard.mk        # ESP32-S3, 8 MB QIO Flash, 8 MB QSPI PSRAM, sdioio, audiobusio
│   ├── pins.c                  # Full `board.*` pinout & bus singletons
│   ├── board.c                 # Safe defaults (AMP_ENABLE=LOW, RF_CTRL=LOW) on boot/reload/sleep
│   └── sdkconfig               # ESP-IDF Quad PSRAM @ 80 MHz & 40 MHz XTAL config
└── examples/
    ├── lib/nx_edge.py          # Zero-dependency helper (MAX17048, RV-3028, MAX98357A, RF, 4-bit SDIO)
    └── code.py                 # Plug-and-play CIRCUITPY hardware self-test
```

---

## Building the Custom `nx_edge` CircuitPython Firmware

CircuitPython builds cleanly on **Linux**, **macOS**, or **Windows via WSL2 (Ubuntu)**:

```bash
# 1. Clone CircuitPython and fetch ESP-IDF submodules (first time only)
git clone --depth 1 https://github.com/adafruit/circuitpython.git
cd circuitpython
make fetch-submodules
cd ports/espressif
esp-idf/install.sh esp32s3
source esp-idf/export.sh

# 2. Copy the NX-Edge board definition into the CircuitPython tree
cp -r /path/to/NX-Edge/firmware/CircuitPython/boards/nx_edge ports/espressif/boards/nx_edge

# 3. Build firmware (.bin + .uf2)
make -C ports/espressif BOARD=nx_edge -j$(nproc)
```

Outputs are generated in `ports/espressif/build-nx_edge/`:
* `firmware.bin` — Full combined flash image (flash at address `0x0`)
* `firmware.uf2` — Drag-and-drop UF2 image (once TinyUF2 bootloader is installed)

### Flashing via USB-C

1. Put the NX-Edge into ROM bootloader mode: hold **`SW2` (BOOT)** → tap **`SW1` (RST)** → release **`SW2`**.
2. Flash the combined image:
   ```bash
   esptool.py --chip esp32s3 -p COMx --baud 460800 write_flash -z 0x0 build-nx_edge/firmware.bin
   ```
3. Tap **`SW1` (RST)** — the **`CIRCUITPY`** USB drive will mount automatically.
4. Copy `examples/lib/nx_edge.py` → `CIRCUITPY/lib/nx_edge.py` and `examples/code.py` → `CIRCUITPY/code.py`, then open the USB serial REPL at `115200` baud.

> [!TIP]
> `examples/lib/nx_edge.py` automatically falls back to `microcontroller.pin.GPIO*` if a named alias isn't in `board`, so you can even test it on Day 1 using any generic ESP32-S3 **8 MB Flash + QSPI PSRAM** CircuitPython `.bin` before building from source.

---

## Upstream PR Checklist (After MK1 Hardware Bring-Up)

Before opening a Pull Request to [`adafruit/circuitpython`](https://github.com/adafruit/circuitpython):

1. **Verify physical hardware:** Confirm `CIRCUITPY` mounts over USB-C, `gc.mem_free()` shows the 8 MB QSPI PSRAM heap, `board.NEOPIXEL` + `board.NEOPIXEL_POWER` show status colors, `board.I2C()` sees `0x36`/`0x4A`/`0x52`, `sdioio` mounts a 4-bit MicroSD card, and `audiobusio.I2SOut` plays cleanly on `MAX98357A`.
2. **Register a free Open-Hardware USB PID:** Open a PR at [pidcodes/pidcodes.github.com](https://github.com/pidcodes/pidcodes.github.com) referencing this CERN-OHL-S repository to receive a permanent PID under VID `0x1209`.
3. **Update `boards/nx_edge/mpconfigboard.mk`:** Replace the temporary development `USB_VID = 0x303A` / `USB_PID = 0x8200` with your assigned `0x1209` / `0xXXXX` pair.
4. **Add board metadata:** Include the NX-Edge photo and `board.toml` metadata for [circuitpython.org/downloads](https://circuitpython.org/downloads) when opening the upstream PR.
