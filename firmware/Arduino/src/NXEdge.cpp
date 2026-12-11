#include "NXEdge.h"

NXEdgeBoard NXEdge;

bool NXEdgeBoard::begin(const NXEdgeInitOptions& opts) {
    // User LED (OFF by default)
    pinMode(NXEdgePins::LED_USER, OUTPUT);
    setUserLED(false);

    // Audio Amp Hardware Shutdown (LOW = 0.6 uA shutdown, boot-safe)
    pinMode(NXEdgePins::AMP_ENABLE, OUTPUT);
    digitalWrite(NXEdgePins::AMP_ENABLE, LOW);

    // NeoPixel data & switched VN rail (OFF by default to prevent idle current draw)
    pinMode(NXEdgePins::NEOPIXEL_DATA, OUTPUT);
    digitalWrite(NXEdgePins::NEOPIXEL_DATA, LOW);
    pinMode(NXEdgePins::NEOPIXEL_PWR, OUTPUT);
    setNeoPixelPower(opts.enableNeoPower);

    // RF Antenna Switch
    pinMode(NXEdgePins::RF_CTRL, OUTPUT);
    setAntenna(opts.antenna);

    // Inputs with onboard external pull-ups (4.7k on board; BOOT relies on internal pull-up)
    pinMode(NXEdgePins::BOOT_BUTTON, INPUT_PULLUP);
    pinMode(NXEdgePins::USB_DETECT,  INPUT);
    pinMode(NXEdgePins::IMU_INT,     INPUT);
    pinMode(NXEdgePins::RTC_INT,     INPUT);
    pinMode(NXEdgePins::FUEL_ALERT,  INPUT);

    // Shared Hardware I2C Bus
    if (opts.initI2C) {
        Wire.begin(NXEdgePins::I2C_SDA, NXEdgePins::I2C_SCL, opts.i2cFreqHz);
        fuelGauge.begin();
        rtc.begin();
    }

    // Optional I2S Audio Init (kept muted until enabled or playTone() is called)
    if (opts.initAudio) {
        audio.begin(opts.audioRateHz, false);
    }

    return true;
}

void NXEdgeBoard::setUserLED(bool on) {
    _userLedState = on;
    digitalWrite(NXEdgePins::LED_USER, on ? HIGH : LOW);
}

void NXEdgeBoard::toggleUserLED() {
    setUserLED(!_userLedState);
}

void NXEdgeBoard::setNeoPixelPower(bool on) {
    if (!on) {
        // Drive data line LOW before cutting VN so GPIO4 doesn't back-power U8
        pinMode(NXEdgePins::NEOPIXEL_DATA, OUTPUT);
        digitalWrite(NXEdgePins::NEOPIXEL_DATA, LOW);
        digitalWrite(NXEdgePins::NEOPIXEL_PWR, LOW);
        _neoPowerState = false;
    } else {
        digitalWrite(NXEdgePins::NEOPIXEL_PWR, HIGH);
        if (!_neoPowerState) {
            delay(2);  // Allow VN rail + U8 POR to settle
        }
        _neoPowerState = true;
    }
}

void NXEdgeBoard::setPixel(uint8_t r, uint8_t g, uint8_t b, bool autoPower) {
    if (autoPower && !_neoPowerState && (r || g || b)) {
        setNeoPixelPower(true);
    }
    if (!_neoPowerState) {
        return;
    }
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    rgbLedWrite(NXEdgePins::NEOPIXEL_DATA, r, g, b);
#else
    neopixelWrite(NXEdgePins::NEOPIXEL_DATA, r, g, b);
#endif
}

void NXEdgeBoard::clearPixel(bool cutPower) {
    if (_neoPowerState) {
        setPixel(0, 0, 0, false);
    }
    if (cutPower) {
        setNeoPixelPower(false);
    }
}

void NXEdgeBoard::setAntenna(NXEdgeAntenna ant) {
    _antenna = ant;
    digitalWrite(NXEdgePins::RF_CTRL, (ant == NXEdgeAntenna::ExternalUFL) ? HIGH : LOW);
}

bool NXEdgeBoard::isUSBConnected() const {
    return (digitalRead(NXEdgePins::USB_DETECT) == LOW);
}

bool NXEdgeBoard::isBootButtonPressed() const {
    return (digitalRead(NXEdgePins::BOOT_BUTTON) == LOW);
}

bool NXEdgeBoard::isIMUInterruptActive() const {
    return (digitalRead(NXEdgePins::IMU_INT) == LOW);
}

bool NXEdgeBoard::isRTCInterruptActive() const {
    return (digitalRead(NXEdgePins::RTC_INT) == LOW);
}

bool NXEdgeBoard::isFuelAlertActive() const {
    return (digitalRead(NXEdgePins::FUEL_ALERT) == LOW);
}

bool NXEdgeBoard::probeIMU(TwoWire& wire) {
    wire.beginTransmission(NXEdgePins::ADDR_IMU_BNO085);
    return (wire.endTransmission() == 0);
}

bool NXEdgeBoard::beginSD(const char* mountPoint, bool oneBitMode, int maxFreqKHz) {
    if (_sdMounted) {
        return true;
    }

    bool pinsOk = false;
    if (oneBitMode) {
        pinsOk = SD_MMC.setPins(NXEdgePins::SD_CLK,
                                NXEdgePins::SD_CMD,
                                NXEdgePins::SD_DAT0);
    } else {
        pinsOk = SD_MMC.setPins(NXEdgePins::SD_CLK,
                                NXEdgePins::SD_CMD,
                                NXEdgePins::SD_DAT0,
                                NXEdgePins::SD_DAT1,
                                NXEdgePins::SD_DAT2,
                                NXEdgePins::SD_DAT3);
    }
    if (!pinsOk) {
        return false;
    }

    _sdMounted = SD_MMC.begin(mountPoint, oneBitMode, false, maxFreqKHz);
    return _sdMounted;
}

void NXEdgeBoard::endSD() {
    if (_sdMounted) {
        SD_MMC.end();
        _sdMounted = false;
    }
}

uint8_t NXEdgeBoard::scanI2C(Stream& out, TwoWire& wire) {
    uint8_t found = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        wire.beginTransmission(addr);
        if (wire.endTransmission() == 0) {
            out.printf("  - 0x%02X", addr);
            if (addr == NXEdgePins::ADDR_FUEL_GAUGE) {
                out.print("  [MAX17048 Fuel Gauge]");
            } else if (addr == NXEdgePins::ADDR_IMU_BNO085) {
                out.print("  [BNO085 9-DOF IMU]");
            } else if (addr == NXEdgePins::ADDR_RTC_3028) {
                out.print("  [RV-3028-C7 RTC]");
            } else {
                out.print("  [External / Carrier Device]");
            }
            out.println();
            ++found;
        }
    }
    return found;
}
