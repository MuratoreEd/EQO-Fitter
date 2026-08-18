#include "wizard/WizardController.h"

namespace eqo::wizard {

using Screen = WizardController::Screen;
using Event = WizardController::Event;

bool WizardController::apoReady(const WizardController& w)
{
    return w.m_apo && w.m_apo->isInstalled();
}

bool WizardController::hasMoreBands(const WizardController& w)
{
    return w.m_calibBand + 1 < kCalibBandCount;
}

void WizardController::setPreferenceRoute(WizardController& w)
{
    if (w.m_route != Route::Preference) {
        w.m_route = Route::Preference;
        emit w.routeChanged();
    }
}

void WizardController::setLoudnessRoute(WizardController& w)
{
    if (w.m_route != Route::Loudness) {
        w.m_route = Route::Loudness;
        emit w.routeChanged();
    }
}

void WizardController::resetCalibBand(WizardController& w)
{
    w.setCalibBand(0);
}

void WizardController::advanceCalibBand(WizardController& w)
{
    w.setCalibBand(w.m_calibBand + 1);
}

// Guarded rows must precede their unguarded fallback: first match wins.
const std::array<WizardController::Transition, 13> WizardController::kTransitions{{
    {Screen::Welcome,     Event::Next,             Screen::RouteSelect, &apoReady,     nullptr},
    {Screen::Welcome,     Event::Next,             Screen::ApoSetup,    nullptr,       nullptr},
    {Screen::ApoSetup,    Event::Next,             Screen::RouteSelect, &apoReady,     nullptr},
    {Screen::RouteSelect, Event::ChoosePreference, Screen::Baseline,    nullptr,       &setPreferenceRoute},
    {Screen::RouteSelect, Event::ChooseLoudness,   Screen::CalibIntro,  nullptr,       &setLoudnessRoute},
    {Screen::Baseline,    Event::Next,             Screen::Refinement,  nullptr,       nullptr},
    {Screen::Refinement,  Event::Next,             Screen::Review,      nullptr,       nullptr},
    {Screen::CalibIntro,  Event::Next,             Screen::CalibAnchor, nullptr,       nullptr},
    {Screen::CalibIntro,  Event::ReuseProfile,     Screen::Review,      nullptr,       nullptr},
    {Screen::CalibAnchor, Event::Next,             Screen::CalibBand,   nullptr,       &resetCalibBand},
    {Screen::CalibBand,   Event::Next,             Screen::CalibBand,   &hasMoreBands, &advanceCalibBand},
    {Screen::CalibBand,   Event::Next,             Screen::Review,      nullptr,       nullptr},
    {Screen::Review,      Event::Next,             Screen::Done,        nullptr,       nullptr},
}};

WizardController::WizardController(core::APOManager* apo, QObject* parent)
    : QObject(parent)
    , m_apo(apo)
{
}

bool WizardController::canGoBack() const
{
    if (m_screen == Screen::CalibBand && m_calibBand > 0)
        return true;
    return !m_backStack.empty();
}

bool WizardController::next()
{
    return dispatch(Event::Next);
}

bool WizardController::choosePreferenceRoute()
{
    return dispatch(Event::ChoosePreference);
}

bool WizardController::chooseLoudnessRoute()
{
    return dispatch(Event::ChooseLoudness);
}

bool WizardController::reuseCalibration()
{
    return dispatch(Event::ReuseProfile);
}

bool WizardController::dispatch(Event event)
{
    for (const Transition& t : kTransitions) {
        if (t.from != m_screen || t.event != event)
            continue;
        if (t.guard && !t.guard(*this))
            continue;

        const Screen from = m_screen;
        if (t.action)
            t.action(*this);
        if (t.to != from) {
            m_backStack.push_back(from);
            m_screen = t.to;
            emit currentScreenChanged();
        }
        return true;
    }
    return false;
}

bool WizardController::back()
{
    // Within the calibration sequence, Back revisits the previous band first.
    if (m_screen == Screen::CalibBand && m_calibBand > 0) {
        setCalibBand(m_calibBand - 1);
        return true;
    }
    if (m_backStack.empty())
        return false;

    m_screen = m_backStack.back();
    m_backStack.pop_back();
    emit currentScreenChanged();
    return true;
}

void WizardController::restart()
{
    m_backStack.clear();
    m_screen = Screen::Welcome;
    setCalibBand(0);
    if (m_route != Route::None) {
        m_route = Route::None;
        emit routeChanged();
    }
    emit currentScreenChanged();
}

void WizardController::setCalibBand(int index)
{
    if (m_calibBand != index) {
        m_calibBand = index;
        emit calibBandIndexChanged();
    }
}

} // namespace eqo::wizard
