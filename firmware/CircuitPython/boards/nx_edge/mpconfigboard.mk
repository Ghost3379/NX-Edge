# Official Open-Hardware USB identity (pid.codes PR #1513)
USB_VID = 0x1209
USB_PID = 0x4E45
USB_PRODUCT = "NX-Edge"
USB_MANUFACTURER = "Ghost3379"

IDF_TARGET = esp32s3

# ESP32-S3FN8: 8 MB internal Quad SPI Flash
CIRCUITPY_ESP_FLASH_MODE = qio
CIRCUITPY_ESP_FLASH_FREQ = 80m
CIRCUITPY_ESP_FLASH_SIZE = 8MB

# APS6404L-3SQR-ZR: 8 MB external Quad SPI PSRAM on SPICS1 (NOT Octal/OPI!)
CIRCUITPY_ESP_PSRAM_SIZE = 8MB
CIRCUITPY_ESP_PSRAM_MODE = qio
CIRCUITPY_ESP_PSRAM_FREQ = 80m

# Enable native 4-bit SDMMC (sdioio) and I2S audio (audiobusio)
CIRCUITPY_SDIOIO = 1
CIRCUITPY_AUDIOBUSIO = 1

# Freeze essential onboard-hardware libraries into flash
FROZEN_MPY_DIRS += $(TOP)/frozen/Adafruit_CircuitPython_NeoPixel
FROZEN_MPY_DIRS += $(TOP)/frozen/Adafruit_CircuitPython_BusDevice
FROZEN_MPY_DIRS += $(TOP)/frozen/Adafruit_CircuitPython_Register
