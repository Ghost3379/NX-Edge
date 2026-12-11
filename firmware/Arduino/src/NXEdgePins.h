#pragma once

#include <stdint.h>

/**
 * @file NXEdgePins.h
 * @brief Schematic-verified GPIO pinout and I2C address definitions for NX-Edge MK1.
 *
 * MCU:   ESP32-S3FN8 (8 MB internal QSPI Flash)
 * PSRAM: APS6404L-3SQR-ZR (8 MB external QSPI PSRAM on SPICS1)
 *
 * IMPORTANT: Select QSPI PSRAM (NOT OPI PSRAM) in your build settings!
 */

namespace NXEdgePins {

// --- Onboard Indicators & Controls ---
constexpr uint8_t BOOT_BUTTON   = 0;   // SW2 tactile button (active LOW, strapping pin)
constexpr uint8_t NEOPIXEL_DATA = 4;   // U8 XL-1010RGBC-WS2812B DIN (chained to NPDE_OUT)
constexpr uint8_t RF_CTRL       = 10;  // U3 BGS12WN6 SPDT RF switch (LOW=Ceramic Ant, HIGH=U.FL)
constexpr uint8_t NEOPIXEL_PWR  = 12;  // Q3/Q2 high-side P-FET for VN rail (HIGH=ON, LOW=0V cut)
constexpr uint8_t LED_USER      = 13;  // D3 onboard blue LED via 1k resistor (HIGH=ON)
constexpr uint8_t USB_DETECT    = 21;  // U1 BQ25170 ~PG open-drain w/ 4.7k pull-up (LOW=USB VBUS good)
constexpr uint8_t AMP_ENABLE    = 45;  // U9 MAX98357A SD_MODE via 680k (HIGH=Mono Mix ON, LOW=Shutdown)

// --- Shared Hardware I2C Bus (4.7k pull-ups on board) ---
constexpr uint8_t I2C_SDA       = 8;   // Shared with MAX17048, RV-3028-C7, BNO085, J5, M.2 Pin 52
constexpr uint8_t I2C_SCL       = 9;   // Shared with MAX17048, RV-3028-C7, BNO085, J5, M.2 Pin 54

// --- Active-Low Open-Drain Sensor Interrupts (4.7k pull-ups, RTC-wake capable) ---
constexpr uint8_t IMU_INT       = 5;   // U10 BNO085 ~H_INT
constexpr uint8_t RTC_INT       = 6;   // U7  RV-3028-C7 ~INT
constexpr uint8_t FUEL_ALERT    = 7;   // U6  MAX17048 ~ALERT

// --- Audio I2S Bus (U9 MAX98357A Class-D Mono Amplifier) ---
constexpr uint8_t I2S_BCLK      = 33;  // MAX98357A Pin 16 (BCLK)
constexpr uint8_t I2S_DIN       = 34;  // MAX98357A Pin 1  (DIN / ESP32 SDOUT)
constexpr uint8_t I2S_LRCLK     = 35;  // MAX98357A Pin 14 (LRCLK / WS)

// --- Native 4-Bit SDMMC MicroSD Slot (J1 Molex 105162, 4.7k pull-ups on CMD & D0-D3) ---
constexpr uint8_t SD_CMD        = 38;
constexpr uint8_t SD_CLK        = 39;  // MTCK (no external pull-up per SD spec)
constexpr uint8_t SD_DAT0       = 40;  // MTDO
constexpr uint8_t SD_DAT1       = 41;  // MTDI
constexpr uint8_t SD_DAT2       = 42;  // MTMS
constexpr uint8_t SD_DAT3       = 2;   // CD/DAT3

// --- Hardware UART0 Console (J5 & M.2 Pins 64/66) ---
constexpr uint8_t UART0_TX      = 43;
constexpr uint8_t UART0_RX      = 44;

// --- Native USB 2.0 Full-Speed (J3 USB-C & M.2 Pins 7/9) ---
constexpr uint8_t USB_DN        = 19;
constexpr uint8_t USB_DP        = 20;

// --- Free General-Purpose GPIOs (Routed to M.2 Key B & Edge Headers) ---
constexpr uint8_t FREE_IO1      = 1;   // J9 Pin 4, M.2 Pin 53 (ADC1_CH0)
constexpr uint8_t FREE_IO11     = 11;  // J9 Pin 5, M.2 Pin 55 (ADC2_CH0)
constexpr uint8_t FREE_IO14     = 14;  // M.2 Pin 60
constexpr uint8_t FREE_IO15     = 15;  // M.2 Pin 46
constexpr uint8_t FREE_IO16     = 16;  // M.2 Pin 40
constexpr uint8_t FREE_IO17     = 17;  // M.2 Pin 44
constexpr uint8_t FREE_IO18     = 18;  // M.2 Pin 62
constexpr uint8_t FREE_IO36     = 36;  // M.2 Pin 42
constexpr uint8_t FREE_IO37     = 37;  // M.2 Pin 38
constexpr uint8_t FREE_IO47     = 47;  // M.2 Pin 59
constexpr uint8_t FREE_IO48     = 48;  // M.2 Pin 61

// --- Onboard 7-Bit I2C Device Addresses ---
constexpr uint8_t ADDR_FUEL_GAUGE = 0x36;  // U6  MAX17048G+T10
constexpr uint8_t ADDR_IMU_BNO085 = 0x4A;  // U10 BNO085 (SA0 = GND)
constexpr uint8_t ADDR_RTC_3028   = 0x52;  // U7  RV-3028-C7

// --- Default I2C Bus Speed ---
constexpr uint32_t I2C_DEFAULT_FREQ_HZ = 400000;

}  // namespace NXEdgePins

// Convenience C-style macros matching docs/HARDWARE_MANUAL.md
#define NX_PIN_BOOT          NXEdgePins::BOOT_BUTTON
#define NX_PIN_LED_USER      NXEdgePins::LED_USER
#define NX_PIN_NEO_PWR       NXEdgePins::NEOPIXEL_PWR
#define NX_PIN_NEO_DATA      NXEdgePins::NEOPIXEL_DATA
#define NX_PIN_RF_CTRL       NXEdgePins::RF_CTRL
#define NX_PIN_AMP_EN        NXEdgePins::AMP_ENABLE
#define NX_PIN_USB_DETECT    NXEdgePins::USB_DETECT
#define NX_PIN_I2C_SDA       NXEdgePins::I2C_SDA
#define NX_PIN_I2C_SCL       NXEdgePins::I2C_SCL
#define NX_PIN_IMU_INT       NXEdgePins::IMU_INT
#define NX_PIN_RTC_INT       NXEdgePins::RTC_INT
#define NX_PIN_FUEL_ALERT    NXEdgePins::FUEL_ALERT
#define NX_PIN_I2S_BCLK      NXEdgePins::I2S_BCLK
#define NX_PIN_I2S_DIN       NXEdgePins::I2S_DIN
#define NX_PIN_I2S_LRCLK     NXEdgePins::I2S_LRCLK
#define NX_PIN_SD_CMD        NXEdgePins::SD_CMD
#define NX_PIN_SD_CLK        NXEdgePins::SD_CLK
#define NX_PIN_SD_DAT0       NXEdgePins::SD_DAT0
#define NX_PIN_SD_DAT1       NXEdgePins::SD_DAT1
#define NX_PIN_SD_DAT2       NXEdgePins::SD_DAT2
#define NX_PIN_SD_DAT3       NXEdgePins::SD_DAT3

#define NX_ADDR_FUEL_GAUGE   NXEdgePins::ADDR_FUEL_GAUGE
#define NX_ADDR_IMU_BNO085   NXEdgePins::ADDR_IMU_BNO085
#define NX_ADDR_RTC_3028     NXEdgePins::ADDR_RTC_3028
