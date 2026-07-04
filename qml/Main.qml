import QtQuick
import QtQuick.Controls.Basic
import EqoFitter.Wizard

ApplicationWindow {
    id: root

    visible: true
    width: 780
    height: 560
    minimumWidth: 640
    minimumHeight: 480
    title: "EQO-Fitter"
    // Transparent so the DWM Mica backdrop (applied in main.cpp) shows
    // through; the tint keeps content readable on bright desktops.
    color: "transparent"
    background: Rectangle { color: Theme.windowTint }
    font.family: "Segoe UI"

    Loader {
        id: screenLoader
        anchors.fill: parent
        sourceComponent: root.screenFor(wizard.currentScreen)
        onSourceComponentChanged: fadeIn.restart()

        NumberAnimation {
            id: fadeIn
            target: screenLoader
            property: "opacity"
            from: 0
            to: 1
            duration: 200
            easing.type: Easing.OutCubic
        }
    }

    function screenFor(screen) {
        switch (screen) {
        case WizardController.Welcome: return welcomeScreen
        case WizardController.ApoSetup: return apoSetupScreen
        case WizardController.RouteSelect: return routeSelectScreen
        case WizardController.Baseline: return baselineScreen
        case WizardController.Refinement: return refinementScreen
        case WizardController.CalibIntro: return calibIntroScreen
        case WizardController.CalibAnchor: return calibAnchorScreen
        case WizardController.CalibBand: return calibBandScreen
        case WizardController.Review: return reviewScreen
        case WizardController.Done: return doneScreen
        }
        return welcomeScreen
    }

    Component { id: welcomeScreen; WelcomeScreen {} }
    Component { id: apoSetupScreen; ApoSetupScreen {} }
    Component { id: routeSelectScreen; RouteSelectScreen {} }
    Component { id: baselineScreen; BaselineScreen {} }
    Component { id: refinementScreen; RefinementScreen {} }
    Component { id: calibIntroScreen; CalibIntroScreen {} }
    Component { id: calibAnchorScreen; CalibAnchorScreen {} }
    Component { id: calibBandScreen; CalibBandScreen {} }
    Component { id: reviewScreen; ReviewScreen {} }
    Component { id: doneScreen; DoneScreen {} }
}
