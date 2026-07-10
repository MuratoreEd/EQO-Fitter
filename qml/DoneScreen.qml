import QtQuick
import QtQuick.Layouts

WizardScreen {
    showBack: false
    nextLabel: qsTr("Start over")
    onNextClicked: {
        matcher.reset()
        calibrator.reset()
        wizard.restart()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Item { Layout.fillHeight: true }

        // Success check, scaling in with a small overshoot.
        Rectangle {
            id: badge
            Layout.alignment: Qt.AlignHCenter
            width: 84
            height: 84
            radius: 42
            color: Theme.successSoft
            border.width: 1
            border.color: Qt.rgba(0.33, 0.82, 0.55, 0.4)
            scale: 0.5

            Component.onCompleted: badgeIn.start()
            NumberAnimation {
                id: badgeIn
                target: badge
                property: "scale"
                to: 1
                duration: 420
                easing.type: Easing.OutBack
            }

            Text {
                anchors.centerIn: parent
                text: Theme.iconCheck
                font.family: Theme.iconFont
                font.pixelSize: 34
                color: Theme.success
            }
        }

        Item { height: 24 }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("All set")
            color: Theme.textPrimary
            font.family: Theme.displayFont
            font.pixelSize: 34
            font.weight: Font.Light
        }

        Item { height: 10 }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Your profile is live system-wide.")
            color: Theme.textSecondary
            font.pixelSize: 14
        }

        Item { height: 26 }

        // Backup reassurance in a quiet mono pill.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: backupText.width + 36
            implicitHeight: 34
            radius: 17
            color: Theme.surface
            border.width: 1
            border.color: Theme.strokeSoft

            Text {
                id: backupText
                anchors.centerIn: parent
                text: qsTr("Backups: %LOCALAPPDATA%\\EQO-Fitter\\backups")
                color: Theme.textTertiary
                font.family: Theme.monoFont
                font.pixelSize: 12
            }
        }

        Item { Layout.fillHeight: true }
    }
}
