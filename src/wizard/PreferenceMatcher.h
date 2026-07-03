#pragma once

#include "core/APOManager.h"
#include "core/EqCurve.h"

#include <QObject>
#include <QStringList>

namespace eqo::wizard {

// Route 1 - "Preference Matcher": subjective tuning in two layers.
// Layer 1 offers distinct baseline target curves; every preview is written
// to config.txt immediately so the change is audible in whatever the user is
// playing. Locking the baseline builds Layer 2: subtle offset variants of
// the winner isolating specific regions (sub-bass, bass slope, presence, air).
class PreferenceMatcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList baselineNames READ baselineNames CONSTANT)
    Q_PROPERTY(int selectedBaseline READ selectedBaseline NOTIFY selectionChanged)
    Q_PROPERTY(QStringList refinementNames READ refinementNames NOTIFY refinementsChanged)
    Q_PROPERTY(int selectedRefinement READ selectedRefinement NOTIFY selectionChanged)

public:
    explicit PreferenceMatcher(core::APOManager* apo, QObject* parent = nullptr);

    QStringList baselineNames() const;
    int selectedBaseline() const { return m_baselineIndex; }
    QStringList refinementNames() const;
    int selectedRefinement() const { return m_refinementIndex; }

    // Layer 1: select + hear a baseline instantly.
    Q_INVOKABLE bool previewBaseline(int index);
    // Locks the current baseline selection and derives the refinement set.
    Q_INVOKABLE void lockBaseline();
    // Layer 2: select + hear a refinement variant instantly.
    Q_INVOKABLE bool previewRefinement(int index);

    Q_INVOKABLE QString finalConfigText() const;
    Q_INVOKABLE bool applyFinal();
    Q_INVOKABLE void reset();

    core::EqCurve finalCurve() const;

    static QVector<core::EqCurve> baselinePresets();

signals:
    void selectionChanged();
    void refinementsChanged();

private:
    core::APOManager* m_apo;
    QVector<core::EqCurve> m_baselines;
    QVector<core::EqCurve> m_refinements;
    int m_baselineIndex = -1;
    int m_refinementIndex = -1;
};

} // namespace eqo::wizard
