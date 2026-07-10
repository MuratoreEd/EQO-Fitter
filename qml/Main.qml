import QtQuick
import QtQuick.Controls.Basic
import EqoFitter.Wizard

ApplicationWindow {
    id: root

    visible: true
    width: 860
    height: 620
    minimumWidth: 700
    minimumHeight: 520
    title: "EQO-Fitter"
    // Transparent so the DWM Mica backdrop (applied in main.cpp) shows
    // through; the tint keeps content readable on bright desktops.
    color: "transparent"
    background: Rectangle { color: Theme.windowTint }
    font.family: Theme.textFont

    // Overall wizard progress for the top rail. Values are hand-tuned per
    // screen; the calibration bands sweep the middle of the loudness route.
    readonly property real flowProgress: {
        switch (wizard.currentScreen) {
        case WizardController.Welcome: return 0
        case WizardController.ApoSetup: return 0.07
        case WizardController.RouteSelect: return 0.15
        case WizardController.Baseline: return 0.45
        case WizardController.Refinement: return 0.7
        case WizardController.CalibIntro: return 0.22
        case WizardController.CalibAnchor: return 0.3
        case WizardController.CalibBand:
            return 0.36 + 0.5 * (wizard.calibBandIndex / 6)
        case WizardController.Review: return 0.9
        case WizardController.Done: return 1
        }
        return 0
    }

    // Soft ambient glows behind everything: accent top-left, violet
    // bottom-right. Painted once per resize; gives the flat tint some depth.
    Canvas {
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            let g = ctx.createRadialGradient(
                width * 0.28, -height * 0.2, 0,
                width * 0.28, -height * 0.2, height * 1.0)
            g.addColorStop(0, Qt.rgba(0.48, 0.59, 1.0, 0.10))
            g.addColorStop(1, Qt.rgba(0.48, 0.59, 1.0, 0))
            ctx.fillStyle = g
            ctx.fillRect(0, 0, width, height)
            g = ctx.createRadialGradient(
                width * 0.9, height * 1.15, 0,
                width * 0.9, height * 1.15, height * 0.9)
            g.addColorStop(0, Qt.rgba(0.65, 0.55, 0.98, 0.08))
            g.addColorStop(1, Qt.rgba(0.65, 0.55, 0.98, 0))
            ctx.fillStyle = g
            ctx.fillRect(0, 0, width, height)
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
    }

    Loader {
        id: screenLoader
        anchors.fill: parent
        sourceComponent: root.screenFor(wizard.currentScreen)
        onSourceComponentChanged: enterAnim.restart()
        transform: Translate { id: slide }

        ParallelAnimation {
            id: enterAnim
            NumberAnimation {
                target: screenLoader
                property: "opacity"
                from: 0; to: 1
                duration: 260
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: slide
                property: "y"
                from: 14; to: 0
                duration: 320
                easing.type: Easing.OutCubic
            }
        }
    }

    // Progress rail pinned to the top edge; fills with the accent gradient
    // and turns green when the wizard completes.
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 3
        color: Qt.rgba(1, 1, 1, 0.05)
        opacity: root.flowProgress > 0 ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 300 } }

        Rectangle {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width * root.flowProgress
            radius: 1.5
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Theme.accent }
                GradientStop {
                    position: 1
                    color: root.flowProgress >= 1 ? Theme.success : Theme.accentAlt
                }
            }
            Behavior on width {
                NumberAnimation { duration: 350; easing.type: Easing.OutCubic }
            }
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

    // Dev-mode preview: EQO_START_SCREEN=<Screen name> (e.g. CalibBand) pins
    // the loader to one screen for styling work; empty in normal runs.
    Component.onCompleted: {
        if (devStartScreen.length > 0)
            screenLoader.sourceComponent =
                root.screenFor(WizardController[devStartScreen])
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
