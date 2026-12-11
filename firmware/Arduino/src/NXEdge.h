#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <SD_MMC.h>

#include "NXEdgePins.h"
#include "NXEdgeFuelGauge.h"
#include "NXEdgeRTC.h"
#include "NXEdgeAudio.h"

/**
 * @file NXEdge.h
 * @brief Main board support library for the NX-Edge MK1 (ESP32-S3FN8 M.2 2260).
 */

enum class NXEdgeAntenna : uint8_t {
    OnboardCeramic = 0,  // RF_CTRL = LOW  -> Ignion NN02-201 ceramic chip antenna
    ExternalUFL    = 1   // RF_CTRL = HIGH -> Hirose U.FL coaxial connector
};

struct NXEdgeInitOptions {
    bool     initI2C        = true;
    uint32_t i2cFreqHz      = NXEdgePins::I2C_DEFAULT_FREQ_HZ;
    bool     enableNeoPower = false;
    bool     initAudio      = false;
    uint32_t audioRateHz    = 22050;
    NXEdgeAntenna antenna   = NXEdgeAntenna::OnboardCeramic;
};

class NXEdgeBoard {
public:
    NXEdgeBoard() = default;

    // Onboard peripheral drivers
    NXEdgeFuelGauge fuelGauge;
    NXEdgeRTC       rtc;
    NXEdgeAudio     audio;

    /**
     * @brief Initialize NX-Edge GPIOs, I2C bus, and onboard peripherals in a safe low-power state.
     *        (Amp in 0.6 uA shutdown, NeoPixel rail OFF unless requested, Ceramic antenna selected.)
     */
    bool begin(const NXEdgeInitOptions& opts = NXEdgeInitOptions());

    // --- User LED (D3, GPIO13, active HIGH) ---
    void setUserLED(bool on);
    void toggleUserLED();
    bool getUserLED() const { return _userLedState; }

    // --- Switched NeoPixel Rail (VN via GPIO12) & Onboard RGB Pixel (U8, GPIO4) ---
    /**
     * @brief Enable or cut power to the switched VN rail (onboard U8 + external J7/M.2 strips).
     *        Automatically drives GPIO4 LOW before cutting power to prevent parasitic back-feeding.
     */
    void setNeoPixelPower(bool on);
    bool isNeoPixelPowered() const { return _neoPowerState; }

    /**
     * @brief Set color of the onboard WS2812B RGB LED (U8).
     * @param r, g, b   8-bit RGB values (0-255).
     * @param autoPower If true and r/g/b > 0, automatically turns on the VN rail first.
     */
    void setPixel(uint8_t r, uint8_t g, uint8_t b, bool autoPower = true);

    /** @brief Turn off the onboard NeoPixel (optionally cutting VN rail power to 0.0V). */
    void clearPixel(bool cutPower = false);

    // --- Dual-Antenna RF Switch (U3 BGS12WN6, GPIO10) ---
    void setAntenna(NXEdgeAntenna ant);
    NXEdgeAntenna getAntenna() const { return _antenna; }

    // --- Power & Button Status ---
    /** @return true when valid 5V USB VBUS is detected by BQ25170 (~PG GPIO21 == LOW). */
    bool isUSBConnected() const;

    /** @return true when tactile BOOT button (SW2 / GPIO0) is pressed (LOW). */
    bool isBootButtonPressed() const;

    // --- Active-Low Sensor Interrupt Inputs ---
    bool isIMUInterruptActive() const;
    bool isRTCInterruptActive() const;
    bool isFuelAlertActive() const;

    // --- BNO085 9-DOF IMU Presence Probe (0x4A) ---
    /**
     * @brief Check whether the onboard BNO085 (0x4A) ACKs on I2C.
     *        For full quaternion/sensor fusion, use Adafruit_BNO08x or SparkFun_BNO08x
     *        on Wire with NX_ADDR_IMU_BNO085 (0x4A) and NX_PIN_IMU_INT (GPIO5).
     */
    bool probeIMU(TwoWire& wire = Wire);

    // --- Native 4-Bit MicroSD Slot (SD_MMC) ---
    /**
     * @brief Configure custom ESP32-S3 SDMMC pins and mount the MicroSD card.
     * @param mountPoint VFS mount path (default "/sdcard").
     * @param oneBitMode false = native 4-bit SDMMC (default), true = 1-bit fallback.
     * @param maxFreqKHz Clock speed in kHz (default SDMMC_FREQ_DEFAULT = 20 MHz, max 40 MHz).
     */
    bool beginSD(const char* mountPoint = "/sdcard",
                 bool oneBitMode = false,
                 int maxFreqKHz = SDMMC_FREQ_DEFAULT);

    /** @brief Unmount the MicroSD card. */
    void endSD();

    bool isSDMounted() const { return _sdMounted; }

    // --- Diagnostics ---
    /** @brief Scan the I2C bus, print detected addresses to `out`, and return device count. */
    uint8_t scanI2C(Stream& out, TwoWire& wire = Wire);

private:
    bool          _userLedState  = false;
    bool          _neoPowerState = false;
    bool          _sdMounted     = false;
    NXEdgeAntenna _antenna       = NXEdgeAntenna::OnboardCeramic;
};

// Ready-to-use global board instance
extern NXEdgeBoard NXEdge;
