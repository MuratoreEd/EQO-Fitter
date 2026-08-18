pragma Singleton
import QtQuick

// Central design tokens. Surfaces stay translucent so the DWM Mica backdrop
// applied in C++ (WindowEffects) shows through every layer.
QtObject {
    // Backdrop and layered surfaces
    readonly property color windowTint: Qt.rgba(0.0902, 0.0902, 0.0902, 0.995) // #171717
    readonly property color surface: Qt.rgba(1, 1, 1, 0.055)
    readonly property color surfaceHover: Qt.rgba(1, 1, 1, 0.095)
    readonly property color surfaceActive: Qt.rgba(0.48, 0.59, 1.0, 0.17)
    readonly property color stroke: Qt.rgba(1, 1, 1, 0.09)
    readonly property color strokeSoft: Qt.rgba(1, 1, 1, 0.055)
    readonly property color highlight: Qt.rgba(1, 1, 1, 0.13) // top-edge light

    // Text hierarchy
    readonly property color textPrimary: "#f0f2f8"
    readonly property color textSecondary: "#a6abbd"
    readonly property color textTertiary: "#7a8095"

    // Brand + semantic colors
    readonly property color accent: "#7b96ff"
    readonly property color accentAlt: "#a78bfa"
    readonly property color accentSoft: Qt.rgba(0.48, 0.59, 1.0, 0.14)
    readonly property color success: "#53d28c"
    readonly property color successSoft: Qt.rgba(0.33, 0.82, 0.55, 0.12)
    readonly property color danger: "#ff7a7a"
    readonly property color dangerSoft: Qt.rgba(1.0, 0.48, 0.48, 0.10)

    // Shape + type
    readonly property int radius: 12
    readonly property int radiusSmall: 8
    readonly property string displayFont: "Segoe UI Variable Display"
    readonly property string textFont: "Segoe UI Variable Text"
    readonly property string monoFont: "Consolas"
    readonly property string iconFont: "Segoe Fluent Icons"

    // Segoe Fluent Icons glyphs, built from codepoints so the source stays
    // plain ASCII (the raw PUA characters are invisible in most editors).
    readonly property string iconCheck: String.fromCharCode(0xE73E)
    readonly property string iconEqualizer: String.fromCharCode(0xE9E9)
    readonly property string iconHeadphone: String.fromCharCode(0xE7F6)
    readonly property string iconVolume: String.fromCharCode(0xE767)
    readonly property string iconDownload: String.fromCharCode(0xE896)
    readonly property string iconGlobe: String.fromCharCode(0xE774)
    readonly property string iconRefresh: String.fromCharCode(0xE72C)
    readonly property string iconWarning: String.fromCharCode(0xE7BA)
    readonly property string iconAudio: String.fromCharCode(0xE8D6)
    readonly property string iconFolder: String.fromCharCode(0xE8B7)
    readonly property string iconHistory: String.fromCharCode(0xE81C)
}
