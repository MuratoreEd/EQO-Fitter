import QtQuick
import QtQuick.Layouts

// Shared scaffold for every wizard screen: heading, content area, and the
// Back/Next footer. Screen children land in the content area.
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
        anchors.fill: parent
        anchors.margins: 36
        spacing: 14

        Text {
            Layout.fillWidth: true
            text: root.title
            color: Theme.textPrimary
            font.pixelSize: 26
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: root.subtitle
            visible: root.subtitle.length > 0
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        Item {
            id: contentArea
            Layout.fillWidth: true
            Layout.fillHeight: true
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
