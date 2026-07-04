import QtQuick
import QtQuick.Layouts

// Volume-anchor step: plays a fixed-level 1 kHz reference tone and asks the
// user to trim Windows volume until it is just barely audible. This pins the
// 1 kHz hearing threshold near the reference level so every band's threshold
// then lands inside the slider range (and no band can blast at full volume).
WizardScreen {
    title: qsTr("Set your listening volume")
    subtitle: qsTr("This anchors the whole test to your ears and hardware.")
    nextLabel: qsTr("It's barely audible — continue")
    onNextClicked: wizard.next()

    Component.onCompleted: {
        tone.setLevelDb(calibrator.referenceLevelDb)
        tone.setPulsing(true)
        tone.start(1000)
    }
    Component.onDestruction: tone.stop()

    ColumnLayout {
        anchors.fill: parent
        spacing: 20

        Item { Layout.fillHeight: true }

        // Pulsing dot — purely visual feedback, roughly matched to the tone.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 84
            height: 84
            radius: 42
            color: Theme.accent

            SequentialAnimation on opacity {
                running: true
                loops: Animation.Infinite
                NumberAnimation { to: 1.0; duration: 300; easing.type: Easing.OutQuad }
                NumberAnimation { to: 0.15; duration: 300; easing.type: Easing.InQuad }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("1 kHz reference")
            color: Theme.textPrimary
            font.pixelSize: 20
            font.weight: Font.Light
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            text: qsTr("A soft 1 kHz tone is pulsing now. Slowly turn your Windows volume "
                       + "down until it is only just audible — the faintest sound you can "
                       + "still make out.\n\nOnce it's there, leave the volume alone for the "
                       + "rest of the test and continue.")
            color: Theme.textSecondary
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}
