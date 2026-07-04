#include "audio/ToneGenerator.h"

#include "audio/MiniaudioConfig.h"

#include <atomic>
#include <cmath>

namespace eqo::audio {

namespace {
constexpr double kTau = 6.28318530717958647692;
constexpr double kPulseOnSec = 0.30;    // tone-on portion of each pulse
constexpr double kPulsePeriodSec = 0.60; // on + off

float dbToAmplitude(double db)
{
    return static_cast<float>(std::pow(10.0, db / 20.0));
}
} // namespace

struct ToneGenerator::Impl
{
    ma_device device{};
    bool deviceReady = false;

    // UI thread -> audio thread.
    std::atomic<float> targetAmplitude{0.0f};
    std::atomic<float> frequencyHz{1000.0f};
    std::atomic<bool> pulsing{false};

    // Audio thread only.
    float currentAmplitude = 0.0f;
    double phase = 0.0;
    double pulsePhase = 0.0; // samples into the current on/off cycle

    static void dataCallback(ma_device* device, void* output, const void*, ma_uint32 frameCount)
    {
        auto* impl = static_cast<Impl*>(device->pUserData);
        auto* samples = static_cast<float*>(output);
        const double sampleRate = device->sampleRate;
        const float target = impl->targetAmplitude.load(std::memory_order_relaxed);
        const float freq = impl->frequencyHz.load(std::memory_order_relaxed);
        const bool pulsing = impl->pulsing.load(std::memory_order_relaxed);
        // ~5 ms exponential amplitude ramp keeps start/stop/level/gate changes click-free.
        const float alpha = 1.0f - std::exp(-1.0f / (0.005f * static_cast<float>(sampleRate)));
        const double phaseStep = kTau * freq / sampleRate;
        const double onSamples = kPulseOnSec * sampleRate;
        const double periodSamples = kPulsePeriodSec * sampleRate;

        if (!pulsing)
            impl->pulsePhase = 0.0; // resume steady, and start the next pulse tone-on

        for (ma_uint32 i = 0; i < frameCount; ++i) {
            float gate = 1.0f;
            if (pulsing) {
                gate = (impl->pulsePhase < onSamples) ? 1.0f : 0.0f;
                impl->pulsePhase += 1.0;
                if (impl->pulsePhase >= periodSamples)
                    impl->pulsePhase -= periodSamples;
            }
            impl->currentAmplitude += (target * gate - impl->currentAmplitude) * alpha;
            const float sample = impl->currentAmplitude * static_cast<float>(std::sin(impl->phase));
            impl->phase += phaseStep;
            if (impl->phase >= kTau)
                impl->phase -= kTau;
            samples[2 * i] = sample;
            samples[2 * i + 1] = sample;
        }
    }
};

ToneGenerator::ToneGenerator(QObject* parent)
    : QObject(parent)
    , d(std::make_unique<Impl>())
{
    m_stopTimer.setSingleShot(true);
    m_stopTimer.setInterval(120); // let the ramp reach silence first
    connect(&m_stopTimer, &QTimer::timeout, this, &ToneGenerator::releaseDevice);
}

ToneGenerator::~ToneGenerator()
{
    releaseDevice();
}

bool ToneGenerator::ensureDevice()
{
    if (d->deviceReady)
        return true;

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = 0; // native device rate
    config.dataCallback = &Impl::dataCallback;
    config.pUserData = d.get();

    if (ma_device_init(nullptr, &config, &d->device) != MA_SUCCESS) {
        emit errorOccurred(QStringLiteral("Could not open the default audio output device"));
        return false;
    }
    if (ma_device_start(&d->device) != MA_SUCCESS) {
        ma_device_uninit(&d->device);
        emit errorOccurred(QStringLiteral("Could not start audio playback"));
        return false;
    }
    d->deviceReady = true;
    return true;
}

void ToneGenerator::releaseDevice()
{
    if (!d->deviceReady)
        return;
    ma_device_uninit(&d->device);
    d->deviceReady = false;
    d->currentAmplitude = 0.0f;
    d->phase = 0.0;
}

bool ToneGenerator::start(double freqHz)
{
    m_stopTimer.stop();
    if (!ensureDevice())
        return false;

    setFrequency(freqHz);
    d->targetAmplitude.store(dbToAmplitude(m_levelDb), std::memory_order_relaxed);
    if (!m_playing) {
        m_playing = true;
        emit playingChanged();
    }
    return true;
}

void ToneGenerator::setFrequency(double freqHz)
{
    if (freqHz <= 0.0)
        return;
    if (m_freqHz != freqHz) {
        m_freqHz = freqHz;
        d->frequencyHz.store(static_cast<float>(freqHz), std::memory_order_relaxed);
        emit frequencyChanged();
    }
}

void ToneGenerator::setPulsing(bool on)
{
    if (m_pulsing == on)
        return;
    m_pulsing = on;
    d->pulsing.store(on, std::memory_order_relaxed);
    emit pulsingChanged();
}

void ToneGenerator::setLevelDb(double db)
{
    if (m_levelDb != db) {
        m_levelDb = db;
        emit levelDbChanged();
    }
    if (m_playing)
        d->targetAmplitude.store(dbToAmplitude(db), std::memory_order_relaxed);
}

void ToneGenerator::stop()
{
    d->targetAmplitude.store(0.0f, std::memory_order_relaxed);
    if (m_playing) {
        m_playing = false;
        emit playingChanged();
    }
    if (d->deviceReady)
        m_stopTimer.start();
}

} // namespace eqo::audio
