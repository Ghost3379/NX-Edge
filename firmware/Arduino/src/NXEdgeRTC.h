#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "NXEdgePins.h"

/**
 * @file NXEdgeRTC.h
 * @brief Zero-dependency I2C driver for the onboard Micro Crystal RV-3028-C7 RTC (0x52).
 */

struct NXEdgeDateTime {
    uint16_t year;    // 2000 - 2099
    uint8_t  month;   // 1 - 12
    uint8_t  day;     // 1 - 31
    uint8_t  weekday; // 0 - 6
    uint8_t  hour;    // 0 - 23 (24-hour format)
    uint8_t  minute;  // 0 - 59
    uint8_t  second;  // 0 - 59
};

enum class NXEdgeBackupMode : uint8_t {
    Disabled       = 0x00,  // BSM = 00 (no switchover)
    DirectSwitch   = 0x01,  // BSM = 01 (DSM: switch when VDD < VBACKUP)
    LevelSwitch    = 0x03   // BSM = 11 (LSM: switch when VDD < 2.0V and VBACKUP > 2.0V)
};

enum class NXEdgeTrickleResistor : uint8_t {
    R_3k  = 0x00,  // 3 kOhm
    R_5k  = 0x01,  // 5 kOhm
    R_9k  = 0x02,  // 9 kOhm
    R_15k = 0x03   // 15 kOhm (default)
};

class NXEdgeRTC {
public:
    explicit NXEdgeRTC(TwoWire& wire = Wire, uint8_t address = NXEdgePins::ADDR_RTC_3028);

    /** @brief Probe the RV-3028-C7 on I2C and ensure 24-hour mode is active. */
    bool begin();

    /** @return true if the RV-3028-C7 ACKs on the I2C bus. */
    bool isConnected();

    /** @return Hardware ID register (0x28), or 0 on error. */
    uint8_t getHardwareID();

    /** @return Status register (0x0E). */
    uint8_t getStatus();

    /** @brief Read current calendar date & time (24-hour format). */
    bool getDateTime(NXEdgeDateTime& dt);

    /** @brief Set calendar date & time (24-hour format). */
    bool setDateTime(const NXEdgeDateTime& dt);

    /** @brief Read the 32-bit hardware UNIX timestamp counter (registers 0x1B..0x1E). */
    uint32_t getUnixTime();

    /** @brief Write the 32-bit hardware UNIX timestamp counter (registers 0x1B..0x1E). */
    bool setUnixTime(uint32_t unixSeconds);

    /**
     * @brief Configure backup switchover and trickle charger in EEPROM Backup register (0x37)
     *        and commit to non-volatile EEPROM.
     *
     * SAFETY WARNING: Only set enableTrickleCharger = true when using a rechargeable
     * supercapacitor (e.g. CPH3225A on C34). NEVER enable trickle charging with a
     * primary non-rechargeable lithium coin cell (CR1220 / CR2032)!
     */
    bool configureBackup(NXEdgeBackupMode mode,
                         bool enableTrickleCharger = false,
                         NXEdgeTrickleResistor resistor = NXEdgeTrickleResistor::R_3k);

    /** @return Current raw value of the EEPROM Backup register (0x37). */
    uint8_t getBackupConfig();

private:
    static constexpr uint8_t REG_SECONDS   = 0x00;
    static constexpr uint8_t REG_STATUS    = 0x0E;
    static constexpr uint8_t REG_CTRL1     = 0x0F;
    static constexpr uint8_t REG_CTRL2     = 0x10;
    static constexpr uint8_t REG_UNIX_0    = 0x1B;
    static constexpr uint8_t REG_EECMD     = 0x27;
    static constexpr uint8_t REG_ID        = 0x28;
    static constexpr uint8_t REG_EE_BACKUP = 0x37;

    static constexpr uint8_t STATUS_EEBUSY = 0x80;
    static constexpr uint8_t CTRL1_EERD    = 0x08;
    static constexpr uint8_t CTRL2_12_24   = 0x02;

    TwoWire* _wire;
    uint8_t  _addr;

    static uint8_t bcdToDec(uint8_t bcd);
    static uint8_t decToBcd(uint8_t dec);

    bool readReg(uint8_t reg, uint8_t& value);
    bool writeReg(uint8_t reg, uint8_t value);
    bool readBytes(uint8_t startReg, uint8_t* buf, size_t len);
    bool writeBytes(uint8_t startReg, const uint8_t* buf, size_t len);
    bool waitEEPROMReady(uint32_t timeoutMs = 100);
};
