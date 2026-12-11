#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "NXEdgePins.h"

/**
 * @file NXEdgeFuelGauge.h
 * @brief Zero-dependency I2C driver for the onboard MAX17048 1S LiPo Fuel Gauge (0x36).
 */
class NXEdgeFuelGauge {
public:
    explicit NXEdgeFuelGauge(TwoWire& wire = Wire, uint8_t address = NXEdgePins::ADDR_FUEL_GAUGE);

    /**
     * @brief Probe the MAX17048 on the I2C bus.
     * @return true if device ACKs and responds with a valid register read.
     */
    bool begin();

    /** @return true if the MAX17048 ACKs on the I2C bus. */
    bool isConnected();

    /** @return IC production version register (0x08). */
    uint16_t getVersion();

    /** @return Battery cell voltage in volts (78.125 uV / LSB). Returns NAN on I2C error. */
    float getVoltage();

    /** @return Battery State of Charge in percent (0.0 - 100.0+, 1/256 % / LSB). Returns NAN on error. */
    float getPercent();

    /** @return Approximate charge/discharge rate in %/hour (0.208 %/hr / LSB). Returns NAN on error. */
    float getChargeRate();

    /**
     * @brief Set the low-SOC alert threshold (1% to 32%).
     *        Drives ~ALERT (GPIO7) LOW when SOC drops below threshold.
     */
    bool setAlertThreshold(uint8_t percent);

    /** @return Current low-SOC alert threshold in percent (1 - 32). */
    uint8_t getAlertThreshold();

    /** @return true if the global alert bit (CONFIG.ALRT) is asserted. */
    bool isAlerting();

    /** @brief Clear pending alert flags in both STATUS (0x1A) and CONFIG (0x0C). */
    bool clearAlert();

    /** @brief Trigger a ModelGauge Quick-Start to re-estimate OCV/SOC. */
    bool quickStart();

    /** @brief Put the MAX17048 into or out of ultra-low-power sleep mode. */
    bool setSleep(bool enable);

private:
    static constexpr uint8_t REG_VCELL   = 0x02;
    static constexpr uint8_t REG_SOC     = 0x04;
    static constexpr uint8_t REG_MODE    = 0x06;
    static constexpr uint8_t REG_VERSION = 0x08;
    static constexpr uint8_t REG_CONFIG  = 0x0C;
    static constexpr uint8_t REG_VALRT   = 0x14;
    static constexpr uint8_t REG_CRATE   = 0x16;
    static constexpr uint8_t REG_STATUS  = 0x1A;

    TwoWire* _wire;
    uint8_t  _addr;

    bool readReg16(uint8_t reg, uint16_t& value);
    bool writeReg16(uint8_t reg, uint16_t value);
};
