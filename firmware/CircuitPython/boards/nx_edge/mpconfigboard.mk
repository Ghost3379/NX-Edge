# USB identity
# NOTE: 0x303A / 0x8200 are temporary local-development values (Espressif VID).
# Before opening an upstream PR to adafruit/circuitpython, register a free
# open-source PID at https://pid.codes (VID = 0x1209) and update these two lines.
USB_VID = 0x303A
USB_PID = 0x8200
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
