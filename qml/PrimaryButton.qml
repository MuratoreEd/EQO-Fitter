import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control

    // Subtle buttons render as quiet outline buttons (used for "Back").
    property bool subtle: false

    font.pixelSize: 14
    font.weight: Font.Medium
    padding: 11
    leftPadding: 24
    rightPadding: 24

    scale: control.down ? 0.985 : 1
    Behavior on scale { NumberAnimation { duration: 80 } }

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.subtle
               ? (control.hovered ? Theme.textPrimary : Theme.textSecondary)
               : control.enabled ? "#ffffff" : Theme.textTertiary
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: 120 } }
    }

    background: Rectangle {
        id: bg
        radius: Theme.radiusSmall
        border.width: control.subtle ? 1 : 0
        border.color: Theme.stroke

        // Filled buttons get a slight vertical gradient off the base color;
        // subtle buttons collapse both stops to the same flat fill.
        readonly property color base: control.subtle
            ? (control.hovered ? Theme.surfaceHover : "transparent")
            : !control.enabled ? Theme.surface
            : control.down ? Qt.darker(Theme.accent, 1.25)
            : control.hovered ? Qt.lighter(Theme.accent, 1.1)
            : Theme.accent
        property color cTop: subtleOrShade(1.07)
        property color cBottom: subtleOrShade(1 / 1.07)

        function subtleOrShade(factor) {
            return (control.subtle || !control.enabled)
                ? base : Qt.lighter(base, factor)
        }

        gradient: Gradient {
            GradientStop { position: 0; color: bg.cTop }
            GradientStop { position: 1; color: bg.cBottom }
        }
        Behavior on cTop { ColorAnimation { duration: 120 } }
        Behavior on cBottom { ColorAnimation { duration: 120 } }

        // Keyboard-focus ring.
        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: parent.radius + 3
            color: "transparent"
            border.width: 1
            border.color: Theme.accent
            opacity: control.visualFocus ? 0.6 : 0
        }
    }
}
