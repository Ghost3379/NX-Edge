SW:
[x] Circuit python support
[x] Arduino libary

[ ] Publish and pull reqwuest to espressif/arduino and adafruit/CircuitPython

HW:
[x] Silkscreen deisgn
[x] EN ¬ RST button e.g. Alps SKTAAAE010
[x] RST RC circuit

General:
[x] Redo manual text
    [x] Update graphics and block diagrams with drawio/kicad renders
[ ] KiCad [ symbol/ footprint/ 3d model] for people who want to implement it in their build
[ ] Test full board functionality

MK1 URGENT FIXES:
[x] IMPORTANT: Swap Oscillator footprint to have oscialtar pads diagonal (Y1, 40MHz for ESP)
[x] Clear psram gpios (IO33-IO37)
[x] Reroute GPIOs
[x] Pull SD_mode to IO45 for amplifier toggle



IDEAS for MK2:
[ ] Swap to ESP32-S31 (or S4 when out)
[ ] SW pads need pmos switch, so not all lipo power flows over switch
[ ] Have VN on M2 conector
[ ] More GPIOs on Edge conector and castalated holes
[ ] More flash or RAM, or both
[ ] Maybe motor driver?