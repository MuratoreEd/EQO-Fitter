#include "wizard/PreferenceMatcher.h"

namespace eqo::wizard {

using core::Band;
using core::EqCurve;

QVector<EqCurve> PreferenceMatcher::baselinePresets()
{
    return {
        EqCurve(QStringLiteral("Flat Studio"),
                {{20, 0}, {16000, 0}}),
        EqCurve(QStringLiteral("Harman Warmth"),
                {{20, 5}, {32, 5}, {64, 4}, {125, 2.5}, {250, 1}, {500, 0}, {1000, 0},
                 {2000, 1}, {3000, 2}, {4000, 1.5}, {6000, 0}, {8000, -0.5}, {10000, -1},
                 {12000, -1.5}, {16000, -2.5}}),
        EqCurve(QStringLiteral("Warm & Smooth"),
                {{20, 4}, {32, 4}, {64, 3.5}, {125, 2.5}, {250, 1.5}, {500, 0.5}, {1000, 0},
                 {2000, -0.5}, {3000, -1}, {4000, -1.5}, {6000, -2}, {8000, -2.5}, {10000, -3},
                 {12000, -3}, {16000, -3.5}}),
        EqCurve(QStringLiteral("V-Shaped Energy"),
                {{20, 6}, {32, 5.5}, {64, 4.5}, {125, 2.5}, {250, 0}, {500, -1.5}, {1000, -2},
                 {2000, -1}, {3000, 1}, {4000, 2.5}, {6000, 3}, {8000, 3.5}, {10000, 3.5},
                 {12000, 3}, {16000, 2.5}}),
        EqCurve(QStringLiteral("Vocal Presence"),
                {{20, -1}, {32, -1}, {64, -0.5}, {125, 0}, {250, 0.5}, {500, 1.5}, {1000, 2.5},
                 {2000, 3}, {3000, 3}, {4000, 2}, {6000, 1}, {8000, 0.5}, {10000, 0},
                 {12000, 0}, {16000, -0.5}}),
    };
}

namespace {

// Layer 2 variants derived from the locked Layer 1 winner.
QVector<EqCurve> buildRefinements(const EqCurve& winner)
{
    const QString base = winner.name();
    return {
        winner.withOffsets({}, base + QStringLiteral(" (as chosen)")),
        winner.withOffsets({{20, 2}, {32, 1.5}, {64, 1}},
                           base + QStringLiteral(" + deeper sub-bass")),
        winner.withOffsets({{20, -1.5}, {32, -1.5}, {64, -1}, {125, -1}},
                           base + QStringLiteral(" + tighter low end")),
        winner.withOffsets({{2000, 1}, {3000, 1.5}, {4000, 1}},
                           base + QStringLiteral(" + more presence")),
        winner.withOffsets({{10000, 1}, {12000, 1.5}, {16000, 2}},
                           base + QStringLiteral(" + more air")),
    };
}

} // namespace

PreferenceMatcher::PreferenceMatcher(core::APOManager* apo, QObject* parent)
    : QObject(parent)
    , m_apo(apo)
    , m_baselines(baselinePresets())
{
}

QStringList PreferenceMatcher::baselineNames() const
{
    QStringList names;
    for (const EqCurve& curve : m_baselines)
        names << curve.name();
    return names;
}

QStringList PreferenceMatcher::refinementNames() const
{
    QStringList names;
    for (const EqCurve& curve : m_refinements)
        names << curve.name();
    return names;
}

bool PreferenceMatcher::previewBaseline(int index)
{
    if (index < 0 || index >= m_baselines.size())
        return false;
    m_baselineIndex = index;
    emit selectionChanged();
    return m_apo->applyCurve(m_baselines[index],
                             QStringLiteral("Preview: %1").arg(m_baselines[index].name()));
}

void PreferenceMatcher::lockBaseline()
{
    if (m_baselineIndex < 0)
        return;
    m_refinements = buildRefinements(m_baselines[m_baselineIndex]);
    m_refinementIndex = 0; // "as chosen" is already what the user hears
    emit refinementsChanged();
    emit selectionChanged();
}

bool PreferenceMatcher::previewRefinement(int index)
{
    if (index < 0 || index >= m_refinements.size())
        return false;
    m_refinementIndex = index;
    emit selectionChanged();
    return m_apo->applyCurve(m_refinements[index],
                             QStringLiteral("Preview: %1").arg(m_refinements[index].name()));
}

core::EqCurve PreferenceMatcher::finalCurve() const
{
    if (m_refinementIndex >= 0 && m_refinementIndex < m_refinements.size())
        return m_refinements[m_refinementIndex];
    if (m_baselineIndex >= 0 && m_baselineIndex < m_baselines.size())
        return m_baselines[m_baselineIndex];
    return {};
}

QString PreferenceMatcher::finalConfigText() const
{
    return finalCurve().toConfigText();
}

bool PreferenceMatcher::applyFinal()
{
    const EqCurve curve = finalCurve();
    if (curve.isEmpty() && curve.name().isEmpty())
        return false;
    return m_apo->applyCurve(curve, curve.name());
}

void PreferenceMatcher::reset()
{
    m_baselineIndex = -1;
    m_refinementIndex = -1;
    m_refinements.clear();
    emit refinementsChanged();
    emit selectionChanged();
}

} // namespace eqo::wizard
