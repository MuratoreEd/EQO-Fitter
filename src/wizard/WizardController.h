#pragma once

#include "core/APOManager.h"

#include <QObject>

#include <array>
#include <vector>

namespace eqo::wizard {

// Screen flow state machine driving the wizard UI. Transitions live in a
// static table of {from, event, to, guard, action}; the first entry whose
// guard passes wins, so guarded rows must precede their unguarded fallback.
//
//   Welcome ── Next ──► RouteSelect (APO installed) / ApoSetup (otherwise)
//   ApoSetup ── Next ──► RouteSelect (once APO is installed)
//   RouteSelect ─ ChoosePreference ─► Baseline ─ Next ─► Refinement ─ Next ─► Review
//   RouteSelect ─ ChooseLoudness ──► CalibIntro ─ Next ─► CalibAnchor ─ Next ─► CalibBand (x7 bands) ─► Review
//   Review ── Next ──► Done
//
// Back navigation pops an explicit back stack; inside CalibBand it first
// steps through completed bands.
class WizardController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Screen currentScreen READ currentScreen NOTIFY currentScreenChanged)
    Q_PROPERTY(Route route READ route NOTIFY routeChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY currentScreenChanged)
    Q_PROPERTY(int calibBandIndex READ calibBandIndex NOTIFY calibBandIndexChanged)

public:
    enum class Screen {
        Welcome,
        ApoSetup,
        RouteSelect,
        Baseline,
        Refinement,
        CalibIntro,
        CalibAnchor,
        CalibBand,
        Review,
        Done,
    };
    Q_ENUM(Screen)

    enum class Route { None, Preference, Loudness };
    Q_ENUM(Route)

    enum class Event { Next, ChoosePreference, ChooseLoudness, ReuseProfile };
    Q_ENUM(Event)

    static constexpr int kCalibBandCount = 7;

    explicit WizardController(core::APOManager* apo, QObject* parent = nullptr);

    Screen currentScreen() const { return m_screen; }
    Route route() const { return m_route; }
    bool canGoBack() const;
    int calibBandIndex() const { return m_calibBand; }
    const core::APOManager* apo() const { return m_apo; }

    // Returns false when no transition is legal from the current state
    // (e.g. Next on ApoSetup while APO is still missing).
    Q_INVOKABLE bool next();
    Q_INVOKABLE bool back();
    Q_INVOKABLE bool choosePreferenceRoute();
    Q_INVOKABLE bool chooseLoudnessRoute();
    // Skips the tone test: jumps CalibIntro -> Review to confirm a saved
    // loudness profile the caller has already loaded into the calibrator.
    // Navigation only; the UI gates this to when a saved profile exists.
    Q_INVOKABLE bool reuseCalibration();
    Q_INVOKABLE void restart();

signals:
    void currentScreenChanged();
    void routeChanged();
    void calibBandIndexChanged();

private:
    struct Transition
    {
        Screen from;
        Event event;
        Screen to;
        bool (*guard)(const WizardController&);   // nullptr = always allowed
        void (*action)(WizardController&);        // runs on a taken transition
    };

    static const std::array<Transition, 13> kTransitions;

    static bool apoReady(const WizardController& w);
    static bool hasMoreBands(const WizardController& w);
    static void setPreferenceRoute(WizardController& w);
    static void setLoudnessRoute(WizardController& w);
    static void resetCalibBand(WizardController& w);
    static void advanceCalibBand(WizardController& w);

    bool dispatch(Event event);
    void setCalibBand(int index);

    core::APOManager* m_apo;
    Screen m_screen = Screen::Welcome;
    Route m_route = Route::None;
    std::vector<Screen> m_backStack;
    int m_calibBand = 0;
};

} // namespace eqo::wizard
