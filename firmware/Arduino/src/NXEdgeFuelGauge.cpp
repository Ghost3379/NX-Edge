#include "NXEdgeFuelGauge.h"
#include <math.h>

NXEdgeFuelGauge::NXEdgeFuelGauge(TwoWire& wire, uint8_t address)
    : _wire(&wire), _addr(address) {}

bool NXEdgeFuelGauge::begin() {
    if (!isConnected()) {
        return false;
    }
    uint16_t ver = 0;
    return readReg16(REG_VERSION, ver);
}

bool NXEdgeFuelGauge::isConnected() {
    _wire->beginTransmission(_addr);
    return (_wire->endTransmission() == 0);
}

uint16_t NXEdgeFuelGauge::getVersion() {
    uint16_t ver = 0;
    if (!readReg16(REG_VERSION, ver)) {
        return 0;
    }
    return ver;
}

float NXEdgeFuelGauge::getVoltage() {
    uint16_t raw = 0;
    if (!readReg16(REG_VCELL, raw)) {
        return NAN;
    }
    // 78.125 uV per LSB
    return static_cast<float>(raw) * 78.125e-6f;
}

float NXEdgeFuelGauge::getPercent() {
    uint16_t raw = 0;
    if (!readReg16(REG_SOC, raw)) {
        return NAN;
    }
    // Upper byte = 1%, lower byte = 1/256%
    return static_cast<float>(raw) / 256.0f;
}

float NXEdgeFuelGauge::getChargeRate() {
    uint16_t raw = 0;
    if (!readReg16(REG_CRATE, raw)) {
        return NAN;
    }
    int16_t signedRate = static_cast<int16_t>(raw);
    return static_cast<float>(signedRate) * 0.208f;
}

bool NXEdgeFuelGauge::setAlertThreshold(uint8_t percent) {
    if (percent < 1)  percent = 1;
    if (percent > 32) percent = 32;

    uint16_t cfg = 0;
    if (!readReg16(REG_CONFIG, cfg)) {
        return false;
    }
    // ATHD occupies bits [4:0] of CONFIG (0x0C/0x0D): threshold = 32 - ATHD
    uint8_t athd = static_cast<uint8_t>(32 - percent) & 0x1F;
    cfg = (cfg & 0xFFE0u) | athd;
    return writeReg16(REG_CONFIG, cfg);
}

uint8_t NXEdgeFuelGauge::getAlertThreshold() {
    uint16_t cfg = 0;
    if (!readReg16(REG_CONFIG, cfg)) {
        return 0;
    }
    return static_cast<uint8_t>(32 - (cfg & 0x1F));
}

bool NXEdgeFuelGauge::isAlerting() {
    uint16_t cfg = 0;
    if (!readReg16(REG_CONFIG, cfg)) {
        return false;
    }
    // CONFIG bit 5 (ALRT) in 16-bit word (bit 5 of lower byte 0x0D)
    return (cfg & 0x0020u) != 0;
}

bool NXEdgeFuelGauge::clearAlert() {
    uint16_t status = 0;
    if (readReg16(REG_STATUS, status)) {
        // Clear alert flag bits [13:8] in upper byte (0x1A)
        writeReg16(REG_STATUS, status & 0xC0FFu);
    }
    uint16_t cfg = 0;
    if (!readReg16(REG_CONFIG, cfg)) {
        return false;
    }
    return writeReg16(REG_CONFIG, cfg & ~0x0020u);
}

bool NXEdgeFuelGauge::quickStart() {
    // MODE bit 14 (0x4000) triggers Quick-Start
    return writeReg16(REG_MODE, 0x4000u);
}

bool NXEdgeFuelGauge::setSleep(bool enable) {
    uint16_t mode = 0;
    if (!readReg16(REG_MODE, mode)) {
        return false;
    }
    mode &= ~0x4000u;     // Never trigger Quick-Start unintentionally
    if (enable) {
        mode |= 0x2000u;  // EnSleep bit
    } else {
        mode &= ~0x2000u;
    }
    if (!writeReg16(REG_MODE, mode)) {
        return false;
    }

    uint16_t cfg = 0;
    if (!readReg16(REG_CONFIG, cfg)) {
        return false;
    }
    if (enable) {
        cfg |= 0x0080u;   // SLEEP bit (bit 7 of 0x0D)
    } else {
        cfg &= ~0x0080u;
    }
    return writeReg16(REG_CONFIG, cfg);
}

bool NXEdgeFuelGauge::readReg16(uint8_t reg, uint16_t& value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) {
        return false;
    }
    if (_wire->requestFrom(_addr, static_cast<uint8_t>(2)) != 2) {
        return false;
    }
    uint8_t msb = _wire->read();
    uint8_t lsb = _wire->read();
    value = (static_cast<uint16_t>(msb) << 8) | lsb;
    return true;
}

bool NXEdgeFuelGauge::writeReg16(uint8_t reg, uint16_t value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(static_cast<uint8_t>(value >> 8));
    _wire->write(static_cast<uint8_t>(value & 0xFF));
    return (_wire->endTransmission() == 0);
}
