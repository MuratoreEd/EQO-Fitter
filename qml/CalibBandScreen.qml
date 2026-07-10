import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

WizardScreen {
    id: screen

    readonly property int band: wizard.calibBandIndex
    readonly property bool lastBand: band === calibrator.bandCount - 1
    // Set when the recorded level sits at the very edge of the slider: a hint
    // that the tone was still audible at the floor (turn Windows volume down)
    // or inaudible at the ceiling (turn it up). A second Next records anyway.
    property string warning: ""

    title: qsTr("Band %1 of %2").arg(band + 1).arg(calibrator.bandCount)
    subtitle: qsTr("Drag the slider down until the pulsing tone is just barely audible.")
    nextLabel: lastBand ? qsTr("Finish") : qsTr("Next band")
    onNextClicked: {
        var v = levelSlider.value
        var atFloor = v <= levelSlider.from + 0.5
        var atCeiling = v >= levelSlider.to - 0.5
        if (warning === "" && (atFloor || atCeiling)) {
            warning = atFloor
                ? qsTr("You could still hear the tone at the lowest level. Turn your Windows "
                       + "volume down a little and try again - or press Next to record it anyway.")
                : qsTr("The tone stayed inaudible even at the highest level. Turn your Windows "
                       + "volume up a little and try again - or press Next to record it anyway.")
            return
        }
        calibrator.setThresholdDb(band, v)
        if (lastBand)
            tone.stop()
        wizard.next()
    }

    onBandChanged: retune()
    Component.onCompleted: retune()
    Component.onDestruction: tone.stop()

    function retune() {
        warning = ""
        levelSlider.value = calibrator.hasThreshold(band)
            ? calibrator.thresholdDb(band)
            : calibrator.referenceLevelDb
        tone.setLevelDb(levelSlider.value)
        tone.setPulsing(true)
        tone.start(calibrator.bandFrequency(band))
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 18

        Item { Layout.fillHeight: true }

        // Band frequency with a small pulse indicator dot.
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 14

            Rectangle {
                width: 9
                height: 9
                radius: 4.5
                color: Theme.accent

                SequentialAnimation on opacity {
                    running: true
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.0; duration: 300; easing.type: Easing.OutQuad }
                    NumberAnimation { to: 0.2; duration: 300; easing.type: Easing.InQuad }
                }
            }
            Text {
                text: calibrator.bandLabel(screen.band)
                color: Theme.textPrimary
                font.family: Theme.displayFont
                font.pixelSize: 48
                font.weight: Font.Light
            }
        }

        Slider {
            id: levelSlider
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            from: calibrator.minLevelDb
            to: calibrator.maxLevelDb
            value: calibrator.referenceLevelDb
            onMoved: {
                tone.setLevelDb(value)
                screen.warning = ""
            }

            background: Rectangle {
                x: levelSlider.leftPadding
                y: levelSlider.topPadding + levelSlider.availableHeight / 2 - height / 2
                width: levelSlider.availableWidth
                height: 6
                radius: 3
                color: Theme.surfaceHover

                Rectangle {
                    width: levelSlider.visualPosition * parent.width
                    height: parent.height
                    radius: 3
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: Theme.accent }
                        GradientStop { position: 1; color: Theme.accentAlt }
                    }
                }
            }
            handle: Rectangle {
                x: levelSlider.leftPadding + levelSlider.visualPosition * (levelSlider.availableWidth - width)
                y: levelSlider.topPadding + levelSlider.availableHeight / 2 - height / 2
                width: 22
                height: 22
                radius: 11
                color: "#ffffff"
                border.width: levelSlider.pressed ? 7 : levelSlider.hovered ? 5 : 6
                border.color: levelSlider.pressed ? Qt.darker(Theme.accent, 1.15) : Theme.accent

                Behavior on border.width { NumberAnimation { duration: 80 } }
            }
        }

        // Mono readout pill so the number doesn't jump around as it changes.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: readout.width + 28
            implicitHeight: 28
            radius: 14
            color: Theme.surface
            border.width: 1
            border.color: Theme.strokeSoft

            Text {
                id: readout
                anchors.centerIn: parent
                text: qsTr("%1 dBFS").arg(Math.round(levelSlider.value))
                color: Theme.textSecondary
                font.family: Theme.monoFont
                font.pixelSize: 12
            }
        }

        // Edge-of-range warning pill.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            Layout.maximumWidth: 560
            visible: screen.warning.length > 0
            implicitHeight: warningText.implicitHeight + 24
            radius: Theme.radiusSmall
            color: Theme.dangerSoft
            border.width: 1
            border.color: Qt.rgba(1.0, 0.48, 0.48, 0.35)

            RowLayout {
                id: warningRow
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10

                Text {
                    text: Theme.iconWarning
                    font.family: Theme.iconFont
                    font.pixelSize: 15
                    color: Theme.danger
                }
                Text {
                    id: warningText
                    Layout.fillWidth: true
                    text: screen.warning
                    color: Theme.danger
                    font.pixelSize: 13
                    lineHeight: 1.25
                    wrapMode: Text.WordWrap
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
