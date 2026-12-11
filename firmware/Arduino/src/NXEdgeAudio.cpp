#include "NXEdgeAudio.h"
#include <math.h>

bool NXEdgeAudio::begin(uint32_t sampleRate, bool enableAmp) {
    pinMode(NXEdgePins::AMP_ENABLE, OUTPUT);
    setEnabled(false);

    if (_initialized) {
        end();
    }

    _sampleRate = sampleRate;

#if NX_USE_ESP_I2S_V3
    _i2s.setPins(NXEdgePins::I2S_BCLK,
                 NXEdgePins::I2S_LRCLK,
                 NXEdgePins::I2S_DIN,
                 -1,
                 -1);
    if (!_i2s.begin(I2S_MODE_STD,
                    _sampleRate,
                    I2S_DATA_BIT_WIDTH_16BIT,
                    I2S_SLOT_MODE_STEREO)) {
        return false;
    }
#else
    i2s_config_t cfg = {};
    cfg.mode                 = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate          = _sampleRate;
    cfg.bits_per_sample      = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format       = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1;
    cfg.dma_buf_count        = 6;
    cfg.dma_buf_len          = 256;
    cfg.use_apll             = false;
    cfg.tx_desc_auto_clear   = true;

    if (i2s_driver_install(I2S_PORT, &cfg, 0, nullptr) != ESP_OK) {
        return false;
    }

    i2s_pin_config_t pins = {};
    pins.bck_io_num   = NXEdgePins::I2S_BCLK;
    pins.ws_io_num    = NXEdgePins::I2S_LRCLK;
    pins.data_out_num = NXEdgePins::I2S_DIN;
    pins.data_in_num  = I2S_PIN_NO_CHANGE;

    if (i2s_set_pin(I2S_PORT, &pins) != ESP_OK) {
        i2s_driver_uninstall(I2S_PORT);
        return false;
    }
#endif

    _initialized = true;
    setEnabled(enableAmp);
    return true;
}

void NXEdgeAudio::end() {
    setEnabled(false);
    if (!_initialized) {
        return;
    }
#if NX_USE_ESP_I2S_V3
    _i2s.end();
#else
    i2s_driver_uninstall(I2S_PORT);
#endif
    _initialized = false;
}

void NXEdgeAudio::setEnabled(bool enabled) {
    _ampEnabled = enabled;
    digitalWrite(NXEdgePins::AMP_ENABLE, enabled ? HIGH : LOW);
}

size_t NXEdgeAudio::writePCM(const int16_t* samples, size_t sampleCount) {
    if (!_initialized || samples == nullptr || sampleCount == 0) {
        return 0;
    }
    const size_t byteCount = sampleCount * sizeof(int16_t);
#if NX_USE_ESP_I2S_V3
    return _i2s.write(reinterpret_cast<const uint8_t*>(samples), byteCount);
#else
    size_t written = 0;
    i2s_write(I2S_PORT, samples, byteCount, &written, portMAX_DELAY);
    return written;
#endif
}

void NXEdgeAudio::playTone(float freqHz, uint32_t durationMs, float volume) {
    if (!_initialized) {
        if (!begin(_sampleRate, false)) {
            return;
        }
    }

    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;

    const bool wasEnabled = _ampEnabled;
    if (!wasEnabled) {
        setEnabled(true);
        delay(10);  // Allow MAX98357A turn-on soft-start (~10 ms)
    }

    constexpr size_t FRAMES_PER_CHUNK = 128;
    int16_t stereoBuf[FRAMES_PER_CHUNK * 2];

    constexpr float TWO_PI_F = 6.28318530718f;
    const uint32_t totalFrames = (_sampleRate * durationMs) / 1000u;
    const float phaseInc = (TWO_PI_F * freqHz) / static_cast<float>(_sampleRate);
    const float peak = volume * 32000.0f;
    float phase = 0.0f;

    // 5 ms fade-in / fade-out envelope to avoid speaker click/pop
    const uint32_t rampFrames = (_sampleRate * 5u) / 1000u;

    uint32_t frameIdx = 0;
    while (frameIdx < totalFrames) {
        size_t chunk = totalFrames - frameIdx;
        if (chunk > FRAMES_PER_CHUNK) {
            chunk = FRAMES_PER_CHUNK;
        }

        for (size_t i = 0; i < chunk; ++i) {
            float env = 1.0f;
            if (rampFrames > 0) {
                if (frameIdx < rampFrames) {
                    env = static_cast<float>(frameIdx) / static_cast<float>(rampFrames);
                } else if (frameIdx > (totalFrames - rampFrames)) {
                    env = static_cast<float>(totalFrames - frameIdx) / static_cast<float>(rampFrames);
                }
            }
            int16_t s = static_cast<int16_t>(sinf(phase) * peak * env);
            stereoBuf[i * 2]     = s;
            stereoBuf[i * 2 + 1] = s;

            phase += phaseInc;
            if (phase >= TWO_PI_F) {
                phase -= TWO_PI_F;
            }
            ++frameIdx;
        }
        writePCM(stereoBuf, chunk * 2);
    }

    // Flush brief silence before muting to prevent turn-off pop
    memset(stereoBuf, 0, sizeof(stereoBuf));
    writePCM(stereoBuf, FRAMES_PER_CHUNK * 2);

    if (!wasEnabled) {
        setEnabled(false);
    }
}

void NXEdgeAudio::playChime(float volume) {
    const bool wasEnabled = _ampEnabled;
    if (!wasEnabled) {
        setEnabled(true);
        delay(10);
    }
    playTone(587.33f, 90, volume);   // D5
    playTone(880.00f, 140, volume);  // A5
    if (!wasEnabled) {
        setEnabled(false);
    }
}
