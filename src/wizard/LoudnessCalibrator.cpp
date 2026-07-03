#include "wizard/LoudnessCalibrator.h"

#include <algorithm>

namespace eqo::wizard {

LoudnessCalibrator::LoudnessCalibrator(core::APOManager* apo, QObject* parent)
    : QObject(parent)
    , m_apo(apo)
{
}

double LoudnessCalibrator::bandFrequency(int index) const
{
    if (index < 0 || index >= kBandCount)
        return 0.0;
    return kIsoBandsHz[static_cast<size_t>(index)];
}

QString LoudnessCalibrator::bandLabel(int index) const
{
    const double freq = bandFrequency(index);
    if (freq <= 0.0)
        return {};
    if (freq >= 1000.0)
        return QStringLiteral("%1 kHz").arg(core::EqCurve::formatNumber(freq / 1000.0));
    return QStringLiteral("%1 Hz").arg(core::EqCurve::formatNumber(freq));
}

void LoudnessCalibrator::setThresholdDb(int index, double dbfs)
{
    if (index < 0 || index >= kBandCount)
        return;
    m_thresholdsDb[static_cast<size_t>(index)] = dbfs;
    m_measured[static_cast<size_t>(index)] = true;
    emit thresholdsChanged();
}

double LoudnessCalibrator::thresholdDb(int index) const
{
    if (!hasThreshold(index))
        return 0.0;
    return m_thresholdsDb[static_cast<size_t>(index)];
}

bool LoudnessCalibrator::hasThreshold(int index) const
{
    return index >= 0 && index < kBandCount && m_measured[static_cast<size_t>(index)];
}

bool LoudnessCalibrator::isComplete() const
{
    return std::all_of(m_measured.begin(), m_measured.end(), [](bool b) { return b; });
}

core::EqCurve LoudnessCalibrator::compensationCurve(double maxAdjustDb) const
{
    if (!isComplete())
        return {};

    const double anchor = m_thresholdsDb[kAnchorIndex];
    QVector<core::Band> bands;
    bands.reserve(kBandCount);
    for (int i = 0; i < kBandCount; ++i) {
        // A band that needed MORE level to become audible is less sensitive
        // on this hardware/hearing chain, so it gets boosted by the gap.
        const double gain = std::clamp(m_thresholdsDb[static_cast<size_t>(i)] - anchor,
                                       -maxAdjustDb, maxAdjustDb);
        bands.append({kIsoBandsHz[static_cast<size_t>(i)], gain});
    }
    return core::EqCurve(QStringLiteral("Loudness Compensation"), bands);
}

QString LoudnessCalibrator::compensationConfigText() const
{
    return compensationCurve().toConfigText();
}

bool LoudnessCalibrator::applyCompensation()
{
    const core::EqCurve curve = compensationCurve();
    if (curve.isEmpty())
        return false;
    return m_apo->applyCurve(curve, curve.name());
}

void LoudnessCalibrator::reset()
{
    m_thresholdsDb.fill(0.0);
    m_measured.fill(false);
    emit thresholdsChanged();
}

} // namespace eqo::wizard
