import QtQuick
import QtQuick.Layouts

// Volume-anchor step: plays a fixed-level 1 kHz reference tone and asks the
// user to trim Windows volume until it is just barely audible. This pins the
// 1 kHz hearing threshold near the reference level so every band's threshold
// then lands inside the slider range (and no band can blast at full volume).
WizardScreen {
    title: qsTr("Set your listening volume")
    subtitle: qsTr("This anchors the whole test to your ears and hardware.")
    nextLabel: qsTr("It's barely audible - continue")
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

        // Pulsing orb with an expanding ripple ring, matched to the
        // 600 ms tone pulse cadence.
        Item {
            Layout.alignment: Qt.AlignHCenter
            width: 120
            height: 120

            Rectangle {
                id: ripple
                anchors.centerIn: parent
                width: 76
                height: 76
                radius: 38
                color: "transparent"
                border.width: 2
                border.color: Theme.accent

                ParallelAnimation {
                    running: true
                    loops: Animation.Infinite
                    NumberAnimation {
                        target: ripple; property: "scale"
                        from: 0.9; to: 1.55; duration: 1200
                        easing.type: Easing.OutCubic
                    }
                    NumberAnimation {
                        target: ripple; property: "opacity"
                        from: 0.55; to: 0; duration: 1200
                        easing.type: Easing.InQuad
                    }
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: 76
                height: 76
                radius: 38
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.accent }
                    GradientStop { position: 1; color: Theme.accentAlt }
                }

                SequentialAnimation on opacity {
                    running: true
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.0; duration: 300; easing.type: Easing.OutQuad }
                    NumberAnimation { to: 0.35; duration: 300; easing.type: Easing.InQuad }
                }

                Text {
                    anchors.centerIn: parent
                    text: Theme.iconVolume
                    font.family: Theme.iconFont
                    font.pixelSize: 26
                    color: "#ffffff"
                }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("1 kHz reference")
            color: Theme.textPrimary
            font.family: Theme.displayFont
            font.pixelSize: 20
            font.weight: Font.Light
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: 480
            text: qsTr("A soft 1 kHz tone is pulsing now. Slowly turn your Windows volume "
                       + "down until it is only just audible - the faintest sound you can "
                       + "still make out.\n\nOnce it's there, leave the volume alone for the "
                       + "rest of the test and continue.")
            color: Theme.textSecondary
            font.pixelSize: 14
            lineHeight: 1.35
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}
