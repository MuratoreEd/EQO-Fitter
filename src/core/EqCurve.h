#pragma once

#include <QString>
#include <QVector>

#include <optional>

namespace eqo::core {

struct Band
{
    double freqHz = 0.0;
    double gainDb = 0.0;
};

// Immutable-ish value type describing one GraphicEQ curve. Bands are kept
// sorted ascending by frequency; EqualizerAPO interpolates between points.
class EqCurve
{
public:
    EqCurve() = default;
    EqCurve(QString name, QVector<Band> bands);

    const QString& name() const { return m_name; }
    void setName(const QString& name) { m_name = name; }
    const QVector<Band>& bands() const { return m_bands; }
    bool isEmpty() const { return m_bands.isEmpty(); }

    // Sets the gain of the band at freqHz, inserting it (sorted) if absent.
    void setGain(double freqHz, double gainDb);
    // Exact band lookup; returns 0.0 for frequencies without a band.
    double gainAt(double freqHz) const;

    // Returns a copy with each offset band added onto the matching band
    // (inserting bands that do not exist yet).
    EqCurve withOffsets(const QVector<Band>& offsets, const QString& newName) const;

    double maxPositiveGainDb() const;
    // Preamp that prevents digital clipping: -(max positive gain) - headroom,
    // or 0 when the curve only cuts.
    double autoPreampDb(double headroomDb = 0.5) const;

    // Serializes to EqualizerAPO syntax:
    //   Preamp: -4.5 dB
    //   GraphicEQ: 20 0; 50 1.2; ...
    // When preampDb is not given, autoPreampDb() is used.
    QString toConfigText(std::optional<double> preampDb = std::nullopt) const;

    // "62.5" / "-4.25" / "0" - up to two decimals, trailing zeros trimmed.
    static QString formatNumber(double value);

private:
    void sortBands();

    QString m_name;
    QVector<Band> m_bands;
};

} // namespace eqo::core
