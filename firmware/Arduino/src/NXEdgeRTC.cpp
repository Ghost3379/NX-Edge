#include "NXEdgeRTC.h"

NXEdgeRTC::NXEdgeRTC(TwoWire& wire, uint8_t address)
    : _wire(&wire), _addr(address) {}

bool NXEdgeRTC::begin() {
    if (!isConnected()) {
        return false;
    }
    // Ensure 24-hour mode (CTRL2 bit 1 = 0)
    uint8_t ctrl2 = 0;
    if (!readReg(REG_CTRL2, ctrl2)) {
        return false;
    }
    if (ctrl2 & CTRL2_12_24) {
        if (!writeReg(REG_CTRL2, ctrl2 & ~CTRL2_12_24)) {
            return false;
        }
    }
    return true;
}

bool NXEdgeRTC::isConnected() {
    _wire->beginTransmission(_addr);
    return (_wire->endTransmission() == 0);
}

uint8_t NXEdgeRTC::getHardwareID() {
    uint8_t id = 0;
    if (!readReg(REG_ID, id)) {
        return 0;
    }
    return id;
}

uint8_t NXEdgeRTC::getStatus() {
    uint8_t st = 0;
    if (!readReg(REG_STATUS, st)) {
        return 0;
    }
    return st;
}

bool NXEdgeRTC::getDateTime(NXEdgeDateTime& dt) {
    uint8_t buf[7];
    if (!readBytes(REG_SECONDS, buf, sizeof(buf))) {
        return false;
    }
    dt.second  = bcdToDec(buf[0] & 0x7F);
    dt.minute  = bcdToDec(buf[1] & 0x7F);
    dt.hour    = bcdToDec(buf[2] & 0x3F);
    dt.weekday = buf[3] & 0x07;
    dt.day     = bcdToDec(buf[4] & 0x3F);
    dt.month   = bcdToDec(buf[5] & 0x1F);
    dt.year    = 2000u + bcdToDec(buf[6]);
    return true;
}

bool NXEdgeRTC::setDateTime(const NXEdgeDateTime& dt) {
    if (dt.year < 2000 || dt.year > 2099) {
        return false;
    }
    uint8_t buf[7];
    buf[0] = decToBcd(dt.second % 60);
    buf[1] = decToBcd(dt.minute % 60);
    buf[2] = decToBcd(dt.hour % 24);
    buf[3] = dt.weekday % 7;
    buf[4] = decToBcd(dt.day);
    buf[5] = decToBcd(dt.month);
    buf[6] = decToBcd(static_cast<uint8_t>(dt.year - 2000));
    return writeBytes(REG_SECONDS, buf, sizeof(buf));
}

uint32_t NXEdgeRTC::getUnixTime() {
    uint8_t buf[4];
    if (!readBytes(REG_UNIX_0, buf, sizeof(buf))) {
        return 0;
    }
    return static_cast<uint32_t>(buf[0]) |
           (static_cast<uint32_t>(buf[1]) << 8) |
           (static_cast<uint32_t>(buf[2]) << 16) |
           (static_cast<uint32_t>(buf[3]) << 24);
}

bool NXEdgeRTC::setUnixTime(uint32_t unixSeconds) {
    uint8_t buf[4] = {
        static_cast<uint8_t>(unixSeconds & 0xFF),
        static_cast<uint8_t>((unixSeconds >> 8) & 0xFF),
        static_cast<uint8_t>((unixSeconds >> 16) & 0xFF),
        static_cast<uint8_t>((unixSeconds >> 24) & 0xFF)
    };
    return writeBytes(REG_UNIX_0, buf, sizeof(buf));
}

bool NXEdgeRTC::configureBackup(NXEdgeBackupMode mode,
                                bool enableTrickleCharger,
                                NXEdgeTrickleResistor resistor) {
    uint8_t ctrl1 = 0;
    if (!readReg(REG_CTRL1, ctrl1)) {
        return false;
    }

    // 1. Disable automatic EEPROM refresh while modifying RAM mirror
    if (!writeReg(REG_CTRL1, ctrl1 | CTRL1_EERD)) {
        return false;
    }

    bool ok = false;
    if (waitEEPROMReady()) {
        uint8_t backup = 0;
        if (readReg(REG_EE_BACKUP, backup)) {
            // Preserve reserved bits [7:6]; always set FEDE (bit 4) = 1 per datasheet
            backup = (backup & 0xC0u) | 0x10u;
            backup |= (static_cast<uint8_t>(mode) & 0x03u) << 2;
            backup |= (static_cast<uint8_t>(resistor) & 0x03u);
            if (enableTrickleCharger) {
                backup |= 0x20u;  // TCE bit 5
            }

            if (writeReg(REG_EE_BACKUP, backup)) {
                // 2. Commit RAM mirror -> EEPROM (write 0x00 then 0x11 to EECMD)
                if (writeReg(REG_EECMD, 0x00) && writeReg(REG_EECMD, 0x11)) {
                    ok = waitEEPROMReady();
                }
            }
        }
    }

    // 3. Re-enable automatic EEPROM refresh
    writeReg(REG_CTRL1, ctrl1 & ~CTRL1_EERD);
    return ok;
}

uint8_t NXEdgeRTC::getBackupConfig() {
    uint8_t val = 0;
    if (!readReg(REG_EE_BACKUP, val)) {
        return 0;
    }
    return val;
}

uint8_t NXEdgeRTC::bcdToDec(uint8_t bcd) {
    return static_cast<uint8_t>(((bcd >> 4) * 10u) + (bcd & 0x0Fu));
}

uint8_t NXEdgeRTC::decToBcd(uint8_t dec) {
    return static_cast<uint8_t>(((dec / 10u) << 4) | (dec % 10u));
}

bool NXEdgeRTC::readReg(uint8_t reg, uint8_t& value) {
    return readBytes(reg, &value, 1);
}

bool NXEdgeRTC::writeReg(uint8_t reg, uint8_t value) {
    return writeBytes(reg, &value, 1);
}

bool NXEdgeRTC::readBytes(uint8_t startReg, uint8_t* buf, size_t len) {
    _wire->beginTransmission(_addr);
    _wire->write(startReg);
    if (_wire->endTransmission(false) != 0) {
        return false;
    }
    if (_wire->requestFrom(_addr, static_cast<uint8_t>(len)) != len) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        buf[i] = _wire->read();
    }
    return true;
}

bool NXEdgeRTC::writeBytes(uint8_t startReg, const uint8_t* buf, size_t len) {
    _wire->beginTransmission(_addr);
    _wire->write(startReg);
    for (size_t i = 0; i < len; ++i) {
        _wire->write(buf[i]);
    }
    return (_wire->endTransmission() == 0);
}

bool NXEdgeRTC::waitEEPROMReady(uint32_t timeoutMs) {
    uint32_t start = millis();
    uint8_t st = 0;
    while ((millis() - start) < timeoutMs) {
        if (readReg(REG_STATUS, st) && ((st & STATUS_EEBUSY) == 0)) {
            return true;
        }
        delay(2);
    }
    return false;
}
