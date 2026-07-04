#pragma once

#include <QObject>
#include <QTimer>

#include <memory>

namespace eqo::audio {

// Continuous pure sine wave generator for threshold calibration, rendered
// through WASAPI (via miniaudio) on the default output device. Level and
// frequency changes are click-free: the audio callback ramps amplitude with
// a ~5 ms exponential smoother and keeps the oscillator phase continuous.
// Optional pulsing (on/off gating) makes the just-audible point far easier
// to judge than a steady tone; the gate rides the same ramp so it never clicks.
class ToneGenerator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(double levelDb READ levelDb WRITE setLevelDb NOTIFY levelDbChanged)
    Q_PROPERTY(double frequencyHz READ frequencyHz NOTIFY frequencyChanged)
    Q_PROPERTY(bool pulsing READ isPulsing WRITE setPulsing NOTIFY pulsingChanged)

public:
    explicit ToneGenerator(QObject* parent = nullptr);
    ~ToneGenerator() override;

    bool isPlaying() const { return m_playing; }
    double levelDb() const { return m_levelDb; }
    double frequencyHz() const { return m_freqHz; }
    bool isPulsing() const { return m_pulsing; }

    // Starts (or retunes) the tone at freqHz using the current level.
    Q_INVOKABLE bool start(double freqHz);
    Q_INVOKABLE void setFrequency(double freqHz);
    // Gates the tone on/off (~300 ms each) so threshold is easier to find.
    Q_INVOKABLE void setPulsing(bool on);
    // Ramps to silence; the device is released shortly after the ramp ends.
    Q_INVOKABLE void stop();

public slots:
    // Full scale is 0 dBFS; calibration sliders typically span -110..-20.
    void setLevelDb(double db);

signals:
    void playingChanged();
    void levelDbChanged();
    void frequencyChanged();
    void pulsingChanged();
    void errorOccurred(const QString& message);

private:
    bool ensureDevice();
    void releaseDevice();

    struct Impl; // hides miniaudio from the header
    std::unique_ptr<Impl> d;
    QTimer m_stopTimer;
    bool m_playing = false;
    bool m_pulsing = false;
    double m_levelDb = -40.0;
    double m_freqHz = 1000.0;
};

} // namespace eqo::audio
