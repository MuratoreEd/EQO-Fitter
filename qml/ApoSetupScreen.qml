import QtQuick
import QtQuick.Layouts

WizardScreen {
    id: screen

    property string installMessage: ""

    title: qsTr("Set up EqualizerAPO")
    subtitle: apo.statusText
    nextEnabled: apo.installed
    nextLabel: qsTr("Continue")
    onNextClicked: wizard.next()

    Connections {
        target: apo
        function onInstallProgress(received, total) {
            screen.installMessage = total > 0
                ? qsTr("Downloading installer... %1%").arg(Math.round(100 * received / total))
                : qsTr("Downloading installer...")
        }
        function onInstallFinished(ok, message) {
            screen.installMessage = message
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Card {
            Layout.fillWidth: true
            icon: Theme.iconDownload
            title: qsTr("Install automatically")
            caption: screen.installMessage.length > 0
                     ? screen.installMessage
                     : qsTr("Download and run the installer silently (one admin prompt)")
            onClicked: {
                screen.installMessage = qsTr("Starting download...")
                apo.installSilently()
            }
        }
        Card {
            Layout.fillWidth: true
            icon: Theme.iconGlobe
            title: qsTr("Open download page")
            caption: qsTr("Get the official installer from SourceForge yourself")
            onClicked: apo.openDownloadPage()
        }
        Card {
            Layout.fillWidth: true
            icon: Theme.iconVolume
            title: qsTr("Select audio devices")
            caption: qsTr("Launch EqualizerAPO's device selector to activate your output device")
            onClicked: apo.launchDeviceSelector()
        }
        Card {
            Layout.fillWidth: true
            icon: Theme.iconRefresh
            title: qsTr("Re-check installation")
            caption: qsTr("Run detection again after installing (a reboot may be required)")
            onClicked: apo.refresh()
        }

        Item { Layout.fillHeight: true }
    }
}
