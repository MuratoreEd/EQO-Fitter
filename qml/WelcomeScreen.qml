import QtQuick
import QtQuick.Layouts

WizardScreen {
    showBack: false
    nextLabel: qsTr("Get started")
    onNextClicked: wizard.next()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Item { Layout.fillHeight: true }

        // Animated EQ-bar mark: five bars gently breathing at offset phases.
        Row {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredHeight: 58
            spacing: 7

            Repeater {
                model: 5
                Rectangle {
                    required property int index
                    readonly property real baseHeight: [26, 44, 58, 38, 30][index]
                    anchors.verticalCenter: parent.verticalCenter
                    width: 9
                    radius: 4.5
                    color: Qt.rgba(
                        0.48 + 0.17 * index / 4,
                        0.59 - 0.04 * index / 4,
                        1.0 - 0.02 * index / 4, 1)
                    height: baseHeight

                    SequentialAnimation on height {
                        running: true
                        loops: Animation.Infinite
                        PauseAnimation { duration: index * 180 }
                        NumberAnimation {
                            to: baseHeight * 0.55
                            duration: 700 + index * 60
                            easing.type: Easing.InOutSine
                        }
                        NumberAnimation {
                            to: baseHeight
                            duration: 700 + index * 60
                            easing.type: Easing.InOutSine
                        }
                    }
                }
            }
        }

        Item { height: 26 }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "EQO-Fitter"
            color: Theme.textPrimary
            font.family: Theme.displayFont
            font.pixelSize: 42
            font.weight: Font.Light
            font.letterSpacing: 0.5
        }

        Item { height: 10 }

        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: 520
            text: qsTr("Find your optimal EqualizerAPO settings by ear. Play your usual "
                       + "music - Spotify, YouTube, anything - and EQO-Fitter tunes the "
                       + "system-wide equalizer in real time while you listen.")
            color: Theme.textSecondary
            font.pixelSize: 14
            lineHeight: 1.35
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item { height: 26 }

        // Status pill: green when EqualizerAPO is ready, red otherwise.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: statusRow.width + 32
            implicitHeight: 32
            radius: 16
            color: apo.installed ? Theme.successSoft : Theme.dangerSoft
            border.width: 1
            border.color: apo.installed
                ? Qt.rgba(0.33, 0.82, 0.55, 0.35)
                : Qt.rgba(1.0, 0.48, 0.48, 0.35)

            Row {
                id: statusRow
                anchors.centerIn: parent
                spacing: 8

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 7
                    height: 7
                    radius: 3.5
                    color: apo.installed ? Theme.success : Theme.danger
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: apo.statusText
                    color: apo.installed ? Theme.success : Theme.danger
                    font.pixelSize: 12
                    font.weight: Font.Medium
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
