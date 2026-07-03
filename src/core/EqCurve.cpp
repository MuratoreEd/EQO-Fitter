#include "core/EqCurve.h"

#include <QStringList>

#include <algorithm>
#include <cmath>

namespace eqo::core {

namespace {
constexpr double kFreqEpsilon = 0.01;
}

EqCurve::EqCurve(QString name, QVector<Band> bands)
    : m_name(std::move(name))
    , m_bands(std::move(bands))
{
    sortBands();
}

void EqCurve::sortBands()
{
    std::sort(m_bands.begin(), m_bands.end(),
              [](const Band& a, const Band& b) { return a.freqHz < b.freqHz; });
}

void EqCurve::setGain(double freqHz, double gainDb)
{
    for (Band& band : m_bands) {
        if (std::abs(band.freqHz - freqHz) < kFreqEpsilon) {
            band.gainDb = gainDb;
            return;
        }
    }
    m_bands.append({freqHz, gainDb});
    sortBands();
}

double EqCurve::gainAt(double freqHz) const
{
    for (const Band& band : m_bands) {
        if (std::abs(band.freqHz - freqHz) < kFreqEpsilon)
            return band.gainDb;
    }
    return 0.0;
}

EqCurve EqCurve::withOffsets(const QVector<Band>& offsets, const QString& newName) const
{
    EqCurve result(*this);
    result.m_name = newName;
    for (const Band& offset : offsets)
        result.setGain(offset.freqHz, result.gainAt(offset.freqHz) + offset.gainDb);
    return result;
}

double EqCurve::maxPositiveGainDb() const
{
    double maxGain = 0.0;
    for (const Band& band : m_bands)
        maxGain = std::max(maxGain, band.gainDb);
    return maxGain;
}

double EqCurve::autoPreampDb(double headroomDb) const
{
    const double maxGain = maxPositiveGainDb();
    return maxGain > 0.0 ? -(maxGain + headroomDb) : 0.0;
}

QString EqCurve::toConfigText(std::optional<double> preampDb) const
{
    const double preamp = preampDb.value_or(autoPreampDb());
    QString text = QStringLiteral("Preamp: %1 dB\n").arg(formatNumber(preamp));
    if (!m_bands.isEmpty()) {
        QStringList parts;
        parts.reserve(m_bands.size());
        for (const Band& band : m_bands)
            parts << formatNumber(band.freqHz) + QLatin1Char(' ') + formatNumber(band.gainDb);
        text += QStringLiteral("GraphicEQ: ") + parts.join(QStringLiteral("; ")) + QLatin1Char('\n');
    }
    return text;
}

QString EqCurve::formatNumber(double value)
{
    QString s = QString::number(value, 'f', 2);
    while (s.endsWith(QLatin1Char('0')))
        s.chop(1);
    if (s.endsWith(QLatin1Char('.')))
        s.chop(1);
    if (s == QLatin1String("-0"))
        s = QStringLiteral("0");
    return s;
}

} // namespace eqo::core
