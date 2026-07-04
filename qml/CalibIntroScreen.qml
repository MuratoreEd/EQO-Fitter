import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: qsTr("Loudness calibration")
    subtitle: qsTr("A quick volume check, then seven short listening tests.")
    nextLabel: qsTr("Begin calibration")
    onNextClicked: wizard.next()

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Find a quiet spot. First you'll set your Windows volume against a "
                       + "reference tone; after that, don't touch it during the test.\n\n"
                       + "For each band a pulsing tone will play. Drag the slider down until "
                       + "the tone is just barely audible, then continue. From those "
                       + "thresholds EQO-Fitter computes an inverse curve that flattens "
                       + "the perceived response of your ears and hardware.")
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}
