#pragma once

#include <Arduino.h>
#include "NXEdgePins.h"

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #include <ESP_I2S.h>
  #define NX_USE_ESP_I2S_V3 1
#else
  #include <driver/i2s.h>
  #define NX_USE_ESP_I2S_V3 0
#endif

/**
 * @file NXEdgeAudio.h
 * @brief I2S Class-D mono amplifier driver for the onboard MAX98357A.
 *
 * Hardware notes:
 * - BCLK  = GPIO33, DIN = GPIO34, LRCLK = GPIO35
 * - SD_MODE driven by GPIO45 via 680k resistor:
 *     HIGH -> ~0.42V on SD_MODE -> Active Mono Mix ((L + R) / 2)
 *     LOW  -> 0V on SD_MODE     -> 0.6 uA Hardware Shutdown
 * - BTL speaker output ONLY (4-8 Ohm speaker). NEVER connect to grounded Aux/headphones!
 */
class NXEdgeAudio {
public:
    NXEdgeAudio() = default;

    /**
     * @brief Initialize the I2S peripheral for the MAX98357A (16-bit stereo PCM, mixed to mono in hardware).
     * @param sampleRate Audio sample rate in Hz (default 22050 Hz).
     * @param enableAmp  If true, immediately unmute GPIO45; if false, keep amp in 0.6 uA shutdown.
     */
    bool begin(uint32_t sampleRate = 22050, bool enableAmp = false);

    /** @brief Shut down the amplifier and release the I2S peripheral. */
    void end();

    /** @brief Hardware enable/mute via GPIO45 (false = 0.6 uA shutdown, true = mono mix active). */
    void setEnabled(bool enabled);

    /** @return true if the amplifier hardware enable pin (GPIO45) is currently HIGH. */
    bool isEnabled() const { return _ampEnabled; }

    /** @return true if I2S has been initialized. */
    bool isInitialized() const { return _initialized; }

    /** @return Current configured sample rate in Hz. */
    uint32_t getSampleRate() const { return _sampleRate; }

    /**
     * @brief Write interleaved 16-bit stereo PCM samples (or raw bytes) to the MAX98357A.
     * @return Number of bytes written.
     */
    size_t writePCM(const int16_t* samples, size_t sampleCount);

    /**
     * @brief Play a clean sine-wave test tone (blocking). Automatically unmutes before
     *        playing and restores the previous mute state afterward.
     * @param freqHz     Tone frequency in Hz (e.g. 440.0f or 880.0f).
     * @param durationMs Duration in milliseconds.
     * @param volume     Normalized amplitude 0.0f - 1.0f (keep <= 0.35f for comfortable bench volume).
     */
    void playTone(float freqHz, uint32_t durationMs, float volume = 0.25f);

    /** @brief Play a short two-note bring-up chime. */
    void playChime(float volume = 0.20f);

private:
    bool     _initialized = false;
    bool     _ampEnabled  = false;
    uint32_t _sampleRate  = 22050;

#if NX_USE_ESP_I2S_V3
    I2SClass _i2s;
#else
    static constexpr i2s_port_t I2S_PORT = I2S_NUM_0;
#endif
};
