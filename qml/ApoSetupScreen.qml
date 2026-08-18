import QtQuick
import QtQuick.Layouts

WizardScreen {
    id: screen

    property string installMessage: ""
    property string locateMessage: ""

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
            icon: Theme.iconFolder
            title: qsTr("Locate an existing install")
            caption: screen.locateMessage.length > 0
                     ? screen.locateMessage
                     : (apo.hasCustomInstallDir
                        ? qsTr("Custom location active - click to change it")
                        : qsTr("Already installed somewhere else? Point EQO-Fitter at the folder"))
            onClicked: {
                const dir = apo.pickInstallFolder()
                if (dir.length === 0)
                    return
                screen.locateMessage = apo.setCustomInstallDir(dir)
                    ? qsTr("Using EqualizerAPO at %1").arg(dir)
                    : qsTr("That folder doesn't look like an EqualizerAPO install - "
                           + "no DeviceSelector.exe or Configurator.exe found")
            }
        }
        RowLayout {
            visible: apo.hasCustomInstallDir
            Layout.fillWidth: true
            Layout.leftMargin: 4

            Text {
                Layout.fillWidth: true
                text: qsTr("Using a custom install location.")
                color: Theme.textTertiary
                font.pixelSize: 12
            }
            PrimaryButton {
                subtle: true
                text: qsTr("Use auto-detection instead")
                onClicked: {
                    apo.clearCustomInstallDir()
                    screen.locateMessage = ""
                }
            }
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
