#pragma once

#include "core/APOManager.h"
#include "core/EqCurve.h"

#include <QObject>

#include <array>

namespace eqo::wizard {

// Route 2 - "Loudness Calibration": the user lowers a sine tone at each of
// seven ISO center frequencies until it is just barely audible (absolute
// threshold of hearing). Bands where more level was needed than at the 1 kHz
// anchor are boosted by the difference (and vice versa), flattening the
// perceived response of the hardware + hearing chain.
class LoudnessCalibrator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int bandCount READ bandCount CONSTANT)
    // Slider range and the fixed reference level used by the volume-anchor
    // step, exposed so QML and C++ share one source of truth.
    Q_PROPERTY(double referenceLevelDb READ referenceLevelDb CONSTANT)
    Q_PROPERTY(double minLevelDb READ minLevelDb CONSTANT)
    Q_PROPERTY(double maxLevelDb READ maxLevelDb CONSTANT)

public:
    static constexpr int kBandCount = 7;
    static constexpr int kAnchorIndex = 3; // 1 kHz
    static constexpr std::array<double, kBandCount> kIsoBandsHz{
        125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0};
    static constexpr double kMaxAdjustDb = 12.0;

    // The anchor step plays 1 kHz at this level and asks the user to trim
    // Windows volume until it is barely audible, pinning the 1 kHz threshold
    // near here so every band's threshold lands inside [kMinLevelDb, kMaxLevelDb].
    static constexpr double kReferenceLevelDb = -60.0;
    static constexpr double kMinLevelDb = -110.0; // float32/WASAPI floor, well below DAC noise
    static constexpr double kMaxLevelDb = -20.0;

    explicit LoudnessCalibrator(core::APOManager* apo, QObject* parent = nullptr);

    int bandCount() const { return kBandCount; }
    double referenceLevelDb() const { return kReferenceLevelDb; }
    double minLevelDb() const { return kMinLevelDb; }
    double maxLevelDb() const { return kMaxLevelDb; }
    Q_INVOKABLE double bandFrequency(int index) const;
    Q_INVOKABLE QString bandLabel(int index) const; // "125 Hz", "1 kHz", ...

    // Threshold slider value in dBFS at which the tone became barely audible.
    Q_INVOKABLE void setThresholdDb(int index, double dbfs);
    Q_INVOKABLE double thresholdDb(int index) const;
    Q_INVOKABLE bool hasThreshold(int index) const;
    Q_INVOKABLE bool isComplete() const;

    // Inverse compensation curve: gain_i = clamp(threshold_i - threshold_1k).
    core::EqCurve compensationCurve(double maxAdjustDb = kMaxAdjustDb) const;
    Q_INVOKABLE QString compensationConfigText() const;
    Q_INVOKABLE bool applyCompensation();
    Q_INVOKABLE void reset();

signals:
    void thresholdsChanged();

private:
    core::APOManager* m_apo;
    std::array<double, kBandCount> m_thresholdsDb{};
    std::array<bool, kBandCount> m_measured{};
};

} // namespace eqo::wizard
