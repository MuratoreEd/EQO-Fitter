import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control

    // Subtle buttons render as quiet outline buttons (used for "Back").
    property bool subtle: false

    font.pixelSize: 14
    padding: 10
    leftPadding: 22
    rightPadding: 22

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.subtle ? Theme.textSecondary
             : control.enabled ? "#ffffff" : Theme.textSecondary
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: Theme.radius
        border.width: control.subtle ? 1 : 0
        border.color: Theme.stroke
        color: control.subtle
               ? (control.hovered ? Theme.surfaceHover : "transparent")
               : !control.enabled ? Theme.surface
               : control.down ? Qt.darker(Theme.accent, 1.3)
               : control.hovered ? Qt.lighter(Theme.accent, 1.12)
               : Theme.accent
        Behavior on color { ColorAnimation { duration: 120 } }
    }
}
