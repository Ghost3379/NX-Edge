// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2026 Ghost3379
//
// SPDX-License-Identifier: MIT

#pragma once

#define MICROPY_HW_BOARD_NAME       "NX-Edge"
#define MICROPY_HW_MCU_NAME         "ESP32S3"

// Onboard XL-1010RGBC-WS2812B (U8) on GPIO4 powered by switched VN rail (Q2/Q3 on GPIO12).
// CircuitPython automatically enables NEOPIXEL_POWER when needed and cuts it in deep sleep.
#define MICROPY_HW_NEOPIXEL         (&pin_GPIO4)
#define CIRCUITPY_STATUS_LED_POWER  (&pin_GPIO12)

// Hardware BOOT button (SW2 / GPIO0, active LOW)
#define CIRCUITPY_BOOT_BUTTON       (&pin_GPIO0)

// Shared hardware I2C bus (MAX17048 @ 0x36, BNO085 @ 0x4A, RV-3028-C7 @ 0x52, J5, M.2)
#define DEFAULT_I2C_BUS_SDA         (&pin_GPIO8)
#define DEFAULT_I2C_BUS_SCL         (&pin_GPIO9)

// Hardware UART0 console (J5 & M.2 pins 64/66)
#define DEFAULT_UART_BUS_TX         (&pin_GPIO43)
#define DEFAULT_UART_BUS_RX         (&pin_GPIO44)
