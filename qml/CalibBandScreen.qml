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

    title: qsTr("Band %1 of %2 - %3")
        .arg(band + 1).arg(calibrator.bandCount).arg(calibrator.bandLabel(band))
    subtitle: qsTr("Drag the slider down until the pulsing tone is just barely audible.")
    nextLabel: lastBand ? qsTr("Finish") : qsTr("Next band")
    onNextClicked: {
        var v = levelSlider.value
        var atFloor = v <= levelSlider.from + 0.5
        var atCeiling = v >= levelSlider.to - 0.5
        if (warning === "" && (atFloor || atCeiling)) {
            warning = atFloor
                ? qsTr("You could still hear the tone at the lowest level. Turn your Windows "
                       + "volume down a little and try again — or press Next to record it anyway.")
                : qsTr("The tone stayed inaudible even at the highest level. Turn your Windows "
                       + "volume up a little and try again — or press Next to record it anyway.")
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

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: calibrator.bandLabel(screen.band)
            color: Theme.textPrimary
            font.pixelSize: 44
            font.weight: Font.Light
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
                height: 4
                radius: 2
                color: Theme.surfaceHover
                Rectangle {
                    width: levelSlider.visualPosition * parent.width
                    height: parent.height
                    radius: 2
                    color: Theme.accent
                }
            }
            handle: Rectangle {
                x: levelSlider.leftPadding + levelSlider.visualPosition * (levelSlider.availableWidth - width)
                y: levelSlider.topPadding + levelSlider.availableHeight / 2 - height / 2
                width: 20
                height: 20
                radius: 10
                color: levelSlider.pressed ? Qt.lighter(Theme.accent, 1.2) : Theme.accent
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("%1 dBFS").arg(Math.round(levelSlider.value))
            color: Theme.textSecondary
            font.pixelSize: 13
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            text: screen.warning
            visible: screen.warning.length > 0
            color: Theme.danger
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}
