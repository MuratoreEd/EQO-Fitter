import QtQuick
import QtQuick.Layouts

// Shared scaffold for every wizard screen: heading, content area, and the
// Back/Next footer. Screen children land in the content area. Content is
// capped at a comfortable reading width and centered on wide windows.
Item {
    id: root

    property string title: ""
    property string subtitle: ""
    property bool showBack: wizard.canGoBack
    property bool showNext: true
    property bool nextEnabled: true
    property string nextLabel: qsTr("Next")
    signal nextClicked()

    default property alias content: contentArea.data

    ColumnLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 44
        anchors.bottomMargin: 28
        width: Math.min(parent.width - 88, 760)
        spacing: 14

        Text {
            Layout.fillWidth: true
            text: root.title
            visible: root.title.length > 0
            color: Theme.textPrimary
            font.family: Theme.displayFont
            font.pixelSize: 30
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: root.subtitle
            visible: root.subtitle.length > 0
            color: Theme.textSecondary
            font.pixelSize: 14
            lineHeight: 1.3
            wrapMode: Text.WordWrap
        }

        Item {
            id: contentArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 6
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.strokeSoft
        }

        RowLayout {
            Layout.fillWidth: true

            PrimaryButton {
                text: qsTr("Back")
                subtle: true
                visible: root.showBack
                onClicked: wizard.back()
            }
            Item { Layout.fillWidth: true }
            PrimaryButton {
                text: root.nextLabel
                visible: root.showNext
                enabled: root.nextEnabled
                onClicked: root.nextClicked()
            }
        }
    }
}
