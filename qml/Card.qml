import QtQuick

// Clickable, selectable list card. Optional `icon` takes a Segoe Fluent
// Icons glyph (use a Theme.icon* constant) rendered in a tile on the left.
Rectangle {
    id: root

    property bool selected: false
    property string title: ""
    property string caption: ""
    property string icon: ""
    signal clicked()

    radius: Theme.radius
    border.width: 1
    border.color: root.selected ? Theme.accent : Theme.stroke
    color: mouseArea.pressed || root.selected ? Theme.surfaceActive
         : mouseArea.containsMouse ? Theme.surfaceHover
         : Theme.surface
    implicitHeight: captionText.visible ? 76 : 56

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    // Gentle lift on hover.
    transform: Translate {
        y: mouseArea.containsMouse && !mouseArea.pressed ? -1.5 : 0
        Behavior on y { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }

    // Top-edge highlight: reads as light falling on the card, Win11-style.
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 1
        anchors.leftMargin: root.radius
        anchors.rightMargin: root.radius
        height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "transparent" }
            GradientStop { position: 0.5; color: Theme.highlight }
            GradientStop { position: 1; color: "transparent" }
        }
    }

    Row {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: checkMark.visible ? checkMark.left : parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 14

        Rectangle {
            id: iconTile
            visible: root.icon.length > 0
            anchors.verticalCenter: parent.verticalCenter
            width: 38
            height: 38
            radius: Theme.radiusSmall
            color: root.selected ? Theme.accentSoft : Qt.rgba(1, 1, 1, 0.06)
            border.width: 1
            border.color: Theme.strokeSoft

            Text {
                anchors.centerIn: parent
                text: root.icon
                font.family: Theme.iconFont
                font.pixelSize: 17
                color: root.selected ? Theme.accent : Theme.textSecondary
            }
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - (iconTile.visible ? iconTile.width + parent.spacing : 0)
            spacing: 3

            Text {
                width: parent.width
                text: root.title
                color: Theme.textPrimary
                font.pixelSize: 15
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Text {
                id: captionText
                width: parent.width
                text: root.caption
                visible: root.caption.length > 0
                color: Theme.textSecondary
                font.pixelSize: 12
                lineHeight: 1.2
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
    }

    Text {
        id: checkMark
        visible: root.selected
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        text: Theme.iconCheck
        font.family: Theme.iconFont
        font.pixelSize: 15
        color: Theme.accent
        scale: visible ? 1 : 0.4
        Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
