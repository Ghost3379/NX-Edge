"""
nx_edge.py — Zero-dependency CircuitPython hardware helper for NX-Edge MK1.

Works both with the custom `nx_edge` CircuitPython board build AND with any
generic ESP32-S3 (8 MB Flash + QSPI PSRAM) CircuitPython image via automatic
fallback to `microcontroller.pin.GPIO*`.
"""

import array
import math
import struct
import time

import board
import busio
import digitalio
import microcontroller

try:
    import neopixel_write
except ImportError:
    neopixel_write = None

try:
    import audiobusio
    import audiocore
except ImportError:
    audiobusio = None
    audiocore = None

try:
    import sdioio
    import storage
except ImportError:
    sdioio = None
    storage = None


# Onboard 7-bit I2C addresses
ADDR_FUEL_GAUGE = 0x36  # MAX17048
ADDR_IMU_BNO085 = 0x4A  # BNO085 (SA0 = GND)
ADDR_RTC_3028   = 0x52  # RV-3028-C7


def _pin(board_attr, gpio_num):
    """Resolve a pin from `board.<attr>` with fallback to `microcontroller.pin.GPIO<n>`."""
    if hasattr(board, board_attr):
        return getattr(board, board_attr)
    return getattr(microcontroller.pin, f"GPIO{gpio_num}")


class MAX17048:
    """Minimal I2C driver for the onboard MAX17048 1S LiPo fuel gauge (0x36)."""

    REG_VCELL   = 0x02
    REG_SOC     = 0x04
    REG_MODE    = 0x06
    REG_VERSION = 0x08
    REG_CONFIG  = 0x0C
    REG_CRATE   = 0x16

    def __init__(self, i2c, address=ADDR_FUEL_GAUGE):
        self._i2c = i2c
        self._addr = address
        self._buf = bytearray(2)

    def _read16(self, reg):
        while not self._i2c.try_lock():
            pass
        try:
            self._i2c.writeto_then_readfrom(self._addr, bytes([reg]), self._buf)
        finally:
            self._i2c.unlock()
        return (self._buf[0] << 8) | self._buf[1]

    def _write16(self, reg, val):
        while not self._i2c.try_lock():
            pass
        try:
            self._i2c.writeto(self._addr, bytes([reg, (val >> 8) & 0xFF, val & 0xFF]))
        finally:
            self._i2c.unlock()

    @property
    def version(self):
        return self._read16(self.REG_VERSION)

    @property
    def voltage(self):
        return self._read16(self.REG_VCELL) * 78.125e-6

    @property
    def percent(self):
        return self._read16(self.REG_SOC) / 256.0

    @property
    def charge_rate(self):
        raw = self._read16(self.REG_CRATE)
        if raw >= 0x8000:
            raw -= 0x10000
        return raw * 0.208

    def quick_start(self):
        self._write16(self.REG_MODE, 0x4000)


class RV3028:
    """Minimal I2C driver for the onboard Micro Crystal RV-3028-C7 RTC (0x52)."""

    REG_SECONDS   = 0x00
    REG_STATUS    = 0x0E
    REG_CTRL1     = 0x0F
    REG_CTRL2     = 0x10
    REG_UNIX_0    = 0x1B
    REG_EECMD     = 0x27
    REG_ID        = 0x28
    REG_EE_BACKUP = 0x37

    def __init__(self, i2c, address=ADDR_RTC_3028):
        self._i2c = i2c
        self._addr = address

    def _read(self, reg, length):
        buf = bytearray(length)
        while not self._i2c.try_lock():
            pass
        try:
            self._i2c.writeto_then_readfrom(self._addr, bytes([reg]), buf)
        finally:
            self._i2c.unlock()
        return buf

    def _write(self, reg, data):
        while not self._i2c.try_lock():
            pass
        try:
            self._i2c.writeto(self._addr, bytes([reg]) + bytes(data))
        finally:
            self._i2c.unlock()

    @staticmethod
    def _bcd2dec(v):
        return ((v >> 4) * 10) + (v & 0x0F)

    @staticmethod
    def _dec2bcd(v):
        return ((v // 10) << 4) | (v % 10)

    @property
    def hardware_id(self):
        return self._read(self.REG_ID, 1)[0]

    @property
    def status(self):
        return self._read(self.REG_STATUS, 1)[0]

    @property
    def backup_config(self):
        return self._read(self.REG_EE_BACKUP, 1)[0]

    @property
    def unix_time(self):
        return struct.unpack("<I", self._read(self.REG_UNIX_0, 4))[0]

    @unix_time.setter
    def unix_time(self, value):
        self._write(self.REG_UNIX_0, struct.pack("<I", int(value)))

    @property
    def datetime_tuple(self):
        b = self._read(self.REG_SECONDS, 7)
        return (
            2000 + self._bcd2dec(b[6]),
            self._bcd2dec(b[5] & 0x1F),
            self._bcd2dec(b[4] & 0x3F),
            self._bcd2dec(b[2] & 0x3F),
            self._bcd2dec(b[1] & 0x7F),
            self._bcd2dec(b[0] & 0x7F),
            b[3] & 0x07,
        )

    def configure_backup(self, mode=0x03, trickle_enable=False, resistor_code=0x00):
        """
        Update EEPROM Backup register (0x37) and commit to EEPROM.
          mode: 0=Disabled, 1=DirectSwitch (DSM), 3=LevelSwitch (LSM)
          resistor_code: 0=3k, 1=5k, 2=9k, 3=15k
        WARNING: Only set trickle_enable=True with a rechargeable supercapacitor (CPH3225A).
                 NEVER enable trickle charging with a primary lithium coin cell!
        """
        ctrl1 = self._read(self.REG_CTRL1, 1)[0]
        self._write(self.REG_CTRL1, [ctrl1 | 0x08])  # EERD = 1
        try:
            self._wait_ee_ready()
            cur = self._read(self.REG_EE_BACKUP, 1)[0]
            val = (cur & 0xC0) | 0x10 | ((mode & 0x03) << 2) | (resistor_code & 0x03)
            if trickle_enable:
                val |= 0x20
            self._write(self.REG_EE_BACKUP, [val])
            self._write(self.REG_EECMD, [0x00])
            self._write(self.REG_EECMD, [0x11])
            self._wait_ee_ready()
        finally:
            self._write(self.REG_CTRL1, [ctrl1 & ~0x08])  # EERD = 0

    def _wait_ee_ready(self, timeout_s=0.1):
        t0 = time.monotonic()
        while (time.monotonic() - t0) < timeout_s:
            if (self.status & 0x80) == 0:
                return True
            time.sleep(0.002)
        return False


class NXEdge:
    """High-level board controller for NX-Edge MK1 in CircuitPython."""

    def __init__(self, init_i2c=True, i2c_freq=400000):
        # User LED (D3, GPIO13)
        self._led = digitalio.DigitalInOut(_pin("LED", 13))
        self._led.direction = digitalio.Direction.OUTPUT
        self._led.value = False

        # Audio Amp Shutdown (MAX98357A SD_MODE via 680k on GPIO45, LOW = 0.6 uA shutdown)
        self._amp_en = digitalio.DigitalInOut(_pin("AMP_ENABLE", 45))
        self._amp_en.direction = digitalio.Direction.OUTPUT
        self._amp_en.value = False

        # Dual-Antenna RF Switch (BGS12WN6 on GPIO10: False = Ceramic, True = U.FL)
        self._rf_ctrl = digitalio.DigitalInOut(_pin("RF_CTRL", 10))
        self._rf_ctrl.direction = digitalio.Direction.OUTPUT
        self._rf_ctrl.value = False

        # Switched NeoPixel VN Rail (GPIO12) & Data (GPIO4)
        self._neo_pwr = digitalio.DigitalInOut(_pin("NEOPIXEL_POWER", 12))
        self._neo_pwr.direction = digitalio.Direction.OUTPUT
        self._neo_pwr.value = False

        self._neo_data = digitalio.DigitalInOut(_pin("NEOPIXEL", 4))
        self._neo_data.direction = digitalio.Direction.OUTPUT
        self._neo_data.value = False

        # BQ25170 ~PG USB VBUS detect (GPIO21, active LOW, 4.7k pull-up on board)
        self._usb_det = digitalio.DigitalInOut(_pin("USB_DETECT", 21))
        self._usb_det.direction = digitalio.Direction.INPUT

        # Hardware BOOT button (GPIO0, active LOW)
        self._boot_btn = digitalio.DigitalInOut(_pin("BOOT", 0))
        self._boot_btn.direction = digitalio.Direction.INPUT
        self._boot_btn.pull = digitalio.Pull.UP

        # Sensor interrupts (active LOW, 4.7k pull-ups on board)
        self._imu_int = digitalio.DigitalInOut(_pin("IMU_INT", 5))
        self._imu_int.direction = digitalio.Direction.INPUT
        self._rtc_int = digitalio.DigitalInOut(_pin("RTC_INT", 6))
        self._rtc_int.direction = digitalio.Direction.INPUT
        self._fg_alert = digitalio.DigitalInOut(_pin("FUEL_ALERT", 7))
        self._fg_alert.direction = digitalio.Direction.INPUT

        # Shared I2C bus
        self.i2c = None
        self.fuel_gauge = None
        self.rtc = None
        if init_i2c:
            self.i2c = busio.I2C(_pin("SCL", 9), _pin("SDA", 8), frequency=i2c_freq)
            self.fuel_gauge = MAX17048(self.i2c)
            self.rtc = RV3028(self.i2c)

        self._sd = None
        self._vfs = None

    @property
    def led(self):
        return self._led.value

    @led.setter
    def led(self, val):
        self._led.value = bool(val)

    @property
    def amp_enabled(self):
        return self._amp_en.value

    @amp_enabled.setter
    def amp_enabled(self, val):
        self._amp_en.value = bool(val)

    @property
    def external_antenna(self):
        """False = Onboard Ignion NN02-201 ceramic antenna, True = External U.FL."""
        return self._rf_ctrl.value

    @external_antenna.setter
    def external_antenna(self, use_ufl):
        self._rf_ctrl.value = bool(use_ufl)

    @property
    def neopixel_power(self):
        return self._neo_pwr.value

    @neopixel_power.setter
    def neopixel_power(self, on):
        if not on:
            # Drive DIN low before cutting VN rail to prevent parasitic back-feeding
            self._neo_data.value = False
            self._neo_pwr.value = False
        else:
            was_on = self._neo_pwr.value
            self._neo_pwr.value = True
            if not was_on:
                time.sleep(0.002)

    def set_pixel(self, r, g, b, auto_power=True):
        """Set onboard WS2812B RGB LED (U8) color (GRB byte order)."""
        if auto_power and not self._neo_pwr.value and (r or g or b):
            self.neopixel_power = True
        if not self._neo_pwr.value or neopixel_write is None:
            return
        neopixel_write.neopixel_write(self._neo_data, bytearray((g & 0xFF, r & 0xFF, b & 0xFF)))

    def clear_pixel(self, cut_power=True):
        if self._neo_pwr.value:
            self.set_pixel(0, 0, 0, auto_power=False)
        if cut_power:
            self.neopixel_power = False

    @property
    def usb_connected(self):
        return not self._usb_det.value

    @property
    def boot_pressed(self):
        return not self._boot_btn.value

    def scan_i2c(self):
        if self.i2c is None:
            return []
        while not self.i2c.try_lock():
            pass
        try:
            return list(self.i2c.scan())
        finally:
            self.i2c.unlock()

    def mount_sd(self, mount_point="/sd", frequency=20_000_000):
        """Mount MicroSD card in native 4-bit hardware SDMMC mode."""
        if sdioio is None or storage is None:
            raise RuntimeError("sdioio not enabled in this CircuitPython build")
        self._sd = sdioio.SDCard(
            clock=_pin("SDIO_CLOCK", 39),
            command=_pin("SDIO_COMMAND", 38),
            data=(
                _pin("SDIO_DATA0", 40),
                _pin("SDIO_DATA1", 41),
                _pin("SDIO_DATA2", 42),
                _pin("SDIO_DATA3", 2),
            ),
            frequency=frequency,
        )
        self._vfs = storage.VfsFat(self._sd)
        storage.mount(self._vfs, mount_point)
        return mount_point

    def play_tone(self, freq_hz=440, duration_s=0.15, volume=0.2, sample_rate=22050):
        """Play a sine tone on the MAX98357A speaker amp, then restore mute state."""
        if audiobusio is None or audiocore is None:
            raise RuntimeError("audiobusio not enabled in this CircuitPython build")

        length = max(16, int(sample_rate // freq_hz))
        buf = array.array("h", [0] * length)
        peak = int(32000 * max(0.0, min(1.0, volume)))
        for i in range(length):
            buf[i] = int(math.sin(2.0 * math.pi * i / length) * peak)

        was_enabled = self.amp_enabled
        with audiobusio.I2SOut(
            _pin("I2S_BIT_CLOCK", 33),
            _pin("I2S_WORD_SELECT", 35),
            _pin("I2S_DATA", 34),
        ) as audio:
            wave = audiocore.RawSample(buf, sample_rate=sample_rate)
            if not was_enabled:
                self.amp_enabled = True
                time.sleep(0.01)
            audio.play(wave, loop=True)
            time.sleep(duration_s)
            audio.stop()
            if not was_enabled:
                self.amp_enabled = False
