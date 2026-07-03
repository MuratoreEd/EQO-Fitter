pragma Singleton
import QtQuick

// Central dark-mode palette. Surfaces are translucent so the DWM Mica
// backdrop applied in C++ (WindowEffects) shows through.
QtObject {
    readonly property color windowTint: Qt.rgba(0.06, 0.06, 0.08, 0.62)
    readonly property color surface: Qt.rgba(1, 1, 1, 0.045)
    readonly property color surfaceHover: Qt.rgba(1, 1, 1, 0.085)
    readonly property color surfaceActive: Qt.rgba(0.42, 0.55, 1.0, 0.16)
    readonly property color stroke: Qt.rgba(1, 1, 1, 0.08)
    readonly property color textPrimary: "#e9e9ee"
    readonly property color textSecondary: "#9a9aa5"
    readonly property color accent: "#6c8cff"
    readonly property color danger: "#ff6b6b"
    readonly property int radius: 10
}
