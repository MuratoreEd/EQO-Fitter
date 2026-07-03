import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: qsTr("All set")
    subtitle: qsTr("Your profile is live system-wide.")
    showBack: false
    nextLabel: qsTr("Start over")
    onNextClicked: {
        matcher.reset()
        calibrator.reset()
        wizard.restart()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Every previous configuration was backed up to "
                       + "%LOCALAPPDATA%\\EQO-Fitter\\backups before being replaced, "
                       + "so nothing is ever lost. Run the wizard again any time.")
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}
