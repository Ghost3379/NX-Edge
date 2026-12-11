# NX-Edge Arduino Library & Hardware Bring-Up Suite

Zero-dependency Arduino & PlatformIO board support library for the **NX-Edge MK1** (`ESP32-S3FN8` + `APS6404L` 8 MB QSPI PSRAM, M.2 2260 Key B).

---

## Included Drivers & Features

| Module | File(s) | Hardware Covered |
| :--- | :--- | :--- |
| **Pin Definitions** | `src/NXEdgePins.h` | All 48 ESP32-S3 GPIO mappings, M.2 / header free pins, and I2C addresses |
| **Board Controller** | `src/NXEdge.h/.cpp` | Safe low-power init, User LED (`D3`), switched `VN` NeoPixel rail + `U8` RGB LED, `BGS12WN6` RF switch, `BQ25170` `~PG` USB detect, `BNO085` probe, 4-bit `SD_MMC`, I2C scanner |
| **Fuel Gauge** | `src/NXEdgeFuelGauge.h/.cpp` | `MAX17048` (`0x36`): cell voltage, SOC %, charge/discharge rate, alert threshold, Quick-Start, sleep |
| **Real-Time Clock** | `src/NXEdgeRTC.h/.cpp` | `RV-3028-C7` (`0x52`): 24h BCD date/time, 32-bit UNIX timestamp, EEPROM backup switchover & trickle charger (`0x37`) |
| **Audio Amplifier** | `src/NXEdgeAudio.h/.cpp` | `MAX98357A` I2S Class-D mono amp (`GPIO33/34/35`), `GPIO45` hardware mute/shutdown (`0.6 µA`), sine tone & PCM playback (supports Arduino-ESP32 **3.x** `ESP_I2S` and **2.x** legacy I2S) |
| **Bring-Up Suite** | `examples/HardwareBringUp/` | Full Power-On Self-Test (POST) + interactive Serial bench test menu |
| **Quickstart** | `examples/BasicQuickstart/` | Minimal starter sketch |

> **Full 9-DOF Sensor Fusion (`BNO085`):** `NXEdge.probeIMU()` checks `0x4A` presence with zero external dependencies. For full quaternions, linear acceleration, and gesture fusion, install **Adafruit_BNO08x** or **SparkFun_BNO08x** and initialize it on `Wire` with `NX_ADDR_IMU_BNO085` (`0x4A`) and `NX_PIN_IMU_INT` (`5`).

---

## Critical Build Settings

> [!IMPORTANT]
> The NX-Edge uses an **`ESP32-S3FN8`** (8 MB internal **Quad** Flash) paired with an external **`APS6404L-3SQR-ZR`** (8 MB **Quad** SPI PSRAM on `SPICS1`).
> **You MUST select `QSPI PSRAM` — NOT `OPI PSRAM`!** Selecting OPI PSRAM will fail to detect PSRAM and conflicts with `GPIO33–37` (audio I2S & free GPIOs).

### Arduino IDE

1. Copy or zip this `firmware/Arduino` folder into your Arduino `libraries/NX-Edge` folder (or use **Sketch → Include Library → Add .ZIP Library...**).
2. Install the **esp32** board package by Espressif (v3.x recommended).
3. Select **Tools** settings:

| Setting | Value |
| :--- | :--- |
| **Board** | `ESP32S3 Dev Module` |
| **USB CDC On Boot** | `Enabled` |
| **Flash Size** | `8MB (64Mb)` |
| **Flash Mode** | `QIO 80MHz` |
| **PSRAM** | `QSPI PSRAM` |
| **Partition Scheme** | `8M with spiffs (3MB APP/1.5MB SPIFFS)` (or `Default 8MB`) |

4. Open **File → Examples → NX-Edge → HardwareBringUp**.
5. For the very first flash on a blank ESP32-S3FN8: hold **`SW2` (BOOT)** → tap **`SW1` (RST)** → release **`SW2`**, then click **Upload**.

### PlatformIO

From `firmware/Arduino/`:

```bash
# Build & flash the interactive Hardware Bring-Up Self-Test
pio run -e nx_edge_bringup -t upload
pio device monitor

# Or build & flash the minimal quickstart
pio run -e nx_edge_quickstart -t upload
```

---

## Bench Bring-Up Checklist (Before First Power-On)

1. **Continuity / Short Check (Power OFF):** Measure resistance to `GND` on `VBUS`, `VBAT`, `VIN`, `+3V3`, and `VN` with a multimeter. None should read a dead short (`< 50 Ω`).
2. **LiPo Polarity Check:** Before connecting a battery to `P1`, verify your JST-PH wire colors: looking into `P1` from the right board edge (top side up), **Pin 1 (`VBAT+`) is on the LEFT** (toward M.2) and **Pin 2 (`GND`) is on the RIGHT** (toward USB-C).
3. **RTC `VBACKUP` Check:** If leaving `C34` (supercap) unpopulated, tie `VBACKUP` to `GND` through `10 kΩ` (e.g., `10 kΩ` on `R22` + `0 Ω` across `C34`) to prevent CMOS floating leakage.
4. **First USB-C Power-On (No Battery):** Plug in USB-C (preferably through a current-limited supply or USB power meter). Check:
   * `+3V3` rail on `J9 Pin 2` ≈ `3.30–3.32 V`
   * `VIN` rail ≈ `4.6–4.8 V`
   * Native ESP32-S3 USB JTAG/Serial device enumerates on PC (hold `BOOT`, tap `RST` if needed)
5. **Flash `HardwareBringUp.ino`:** Open Serial Monitor at `115200` baud and verify all POST checks pass (`Flash 8 MB`, `PSRAM 8 MB R/W`, `I2C 0x36 / 0x4A / 0x52`, `RTC Tick`, `SDMMC 4-bit`, `NeoPixel`, `MAX98357A` chime, and `BGS12WN6` dual-antenna Wi-Fi scan).
