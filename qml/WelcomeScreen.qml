import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: "EQO-Fitter"
    subtitle: "Find your optimal EqualizerAPO settings by ear."
    showBack: false
    nextLabel: qsTr("Get started")
    onNextClicked: wizard.next()

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: "Play your usual music in the background - Spotify, YouTube, anything. "
                  + "EQO-Fitter changes the system-wide equalizer in real time while you "
                  + "compare profiles or calibrate tone by tone."
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }

        Text {
            Layout.fillWidth: true
            text: apo.statusText
            color: apo.installed ? Theme.textSecondary : Theme.danger
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }
}
