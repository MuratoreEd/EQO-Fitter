#include "wizard/LoudnessCalibrator.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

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
    if (!m_apo->applyCurve(curve, curve.name()))
        return false;
    saveProfile(); // remember the measurement so it can be re-used later
    return true;
}

void LoudnessCalibrator::reset()
{
    // Clears the in-memory measurement only; the saved profile on disk
    // survives so a later session can still re-use it.
    m_thresholdsDb.fill(0.0);
    m_measured.fill(false);
    emit thresholdsChanged();
}

// --- Saved profile ----------------------------------------------------------

QString LoudnessCalibrator::savedProfilePath() const
{
    return m_apo->appDataDir() + QStringLiteral("/loudness_profile.json");
}

bool LoudnessCalibrator::saveProfile()
{
    if (!isComplete())
        return false;

    QJsonArray thresholds;
    for (double t : m_thresholdsDb)
        thresholds.append(t);
    const QJsonObject root{
        {QStringLiteral("version"), 1},
        {QStringLiteral("savedAt"), QDateTime::currentDateTime().toString(Qt::ISODate)},
        {QStringLiteral("thresholdsDb"), thresholds},
    };

    if (!QDir().mkpath(m_apo->appDataDir()))
        return false;
    QSaveFile file(savedProfilePath());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit())
        return false;

    emit savedProfileChanged();
    return true;
}

bool LoudnessCalibrator::readSavedProfile(std::array<double, kBandCount>* thresholds,
                                          QString* savedAt) const
{
    QFile file(savedProfilePath());
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonArray arr = root.value(QStringLiteral("thresholdsDb")).toArray();
    if (arr.size() != kBandCount)
        return false;
    for (int i = 0; i < kBandCount; ++i) {
        const QJsonValue value = arr.at(i);
        if (!value.isDouble())
            return false;
        (*thresholds)[static_cast<size_t>(i)] = value.toDouble();
    }
    if (savedAt)
        *savedAt = root.value(QStringLiteral("savedAt")).toString();
    return true;
}

bool LoudnessCalibrator::hasSavedProfile() const
{
    std::array<double, kBandCount> thresholds{};
    return readSavedProfile(&thresholds, nullptr);
}

QString LoudnessCalibrator::savedProfileDate() const
{
    std::array<double, kBandCount> thresholds{};
    QString savedAt;
    if (!readSavedProfile(&thresholds, &savedAt))
        return {};
    const QDateTime when = QDateTime::fromString(savedAt, Qt::ISODate);
    return when.isValid() ? when.toString(QStringLiteral("MMM d, yyyy")) : QString();
}

bool LoudnessCalibrator::loadSavedProfile()
{
    std::array<double, kBandCount> thresholds{};
    if (!readSavedProfile(&thresholds, nullptr))
        return false;
    m_thresholdsDb = thresholds;
    m_measured.fill(true);
    emit thresholdsChanged();
    return true;
}

} // namespace eqo::wizard
