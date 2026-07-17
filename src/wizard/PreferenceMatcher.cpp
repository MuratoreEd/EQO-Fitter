#include "wizard/PreferenceMatcher.h"

namespace eqo::wizard {

using core::Band;
using core::EqCurve;

// Deliberately extreme, clearly distinct shapes (a la Sony Headphones
// Connect's presets) rather than close variations on one curve: the point of
// Layer 1 is to sort listeners into a rough camp by ear, fast. Layer 2 then
// refines within that camp with much smaller offsets (see buildRefinements).
QVector<EqCurve> PreferenceMatcher::baselinePresets()
{
    return {
        EqCurve(QStringLiteral("Flat Studio"),
                {{20, 0}, {16000, 0}}),
        EqCurve(QStringLiteral("Harman Warmth"),
                {{20, 7}, {32, 7}, {64, 6}, {125, 3.5}, {250, 1}, {500, 0}, {1000, 0},
                 {2000, 0.5}, {3000, 1}, {4000, 0.5}, {6000, -0.5}, {8000, -1.5}, {10000, -2},
                 {12000, -2.5}, {16000, -3}}),
        EqCurve(QStringLiteral("Warm & Smooth"),
                {{20, 8}, {32, 8}, {64, 7}, {125, 4}, {250, 1.5}, {500, 0}, {1000, -0.5},
                 {2000, -2}, {3000, -3.5}, {4000, -5}, {6000, -6}, {8000, -7}, {10000, -7.5},
                 {12000, -8}, {16000, -8}}),
        EqCurve(QStringLiteral("V-Shaped Energy"),
                {{20, 9}, {32, 8.5}, {64, 6.5}, {125, 3}, {250, -1}, {500, -3}, {1000, -3.5},
                 {2000, -2}, {3000, 0.5}, {4000, 3}, {6000, 4.5}, {8000, 5.5}, {10000, 5.5},
                 {12000, 5}, {16000, 4}}),
        EqCurve(QStringLiteral("Vocal Presence"),
                {{20, -3}, {32, -3}, {64, -2}, {125, -1}, {250, 0.5}, {500, 2.5}, {1000, 4.5},
                 {2000, 5.5}, {3000, 5}, {4000, 3}, {6000, 1}, {8000, -0.5}, {10000, -1.5},
                 {12000, -2}, {16000, -2.5}}),
    };
}

namespace {

// Layer 2 variants derived from the locked Layer 1 winner. Offsets stay
// noticeably smaller than the gaps between Layer 1 baselines above - this is
// a nudge within the chosen camp, not a jump to a different one.
QVector<EqCurve> buildRefinements(const EqCurve& winner)
{
    const QString base = winner.name();
    return {
        winner.withOffsets({}, base + QStringLiteral(" (as chosen)")),
        winner.withOffsets({{20, 2.5}, {32, 2}, {64, 1.5}},
                           base + QStringLiteral(" + deeper sub-bass")),
        winner.withOffsets({{20, -2}, {32, -2}, {64, -1.5}, {125, -1}},
                           base + QStringLiteral(" + tighter low end")),
        winner.withOffsets({{2000, 1.5}, {3000, 2}, {4000, 1.5}},
                           base + QStringLiteral(" + more presence")),
        winner.withOffsets({{10000, 1.5}, {12000, 2}, {16000, 2.5}},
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
