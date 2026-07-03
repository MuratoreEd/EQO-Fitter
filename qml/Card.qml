import QtQuick

// Clickable, selectable list card.
Rectangle {
    id: root

    property bool selected: false
    property string title: ""
    property string caption: ""
    signal clicked()

    radius: Theme.radius
    border.width: 1
    border.color: root.selected ? Theme.accent : Theme.stroke
    color: mouseArea.pressed || root.selected ? Theme.surfaceActive
         : mouseArea.containsMouse ? Theme.surfaceHover
         : Theme.surface
    implicitHeight: captionText.visible ? 64 : 52

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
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
            elide: Text.ElideRight
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
