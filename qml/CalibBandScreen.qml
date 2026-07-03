import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

WizardScreen {
    id: screen

    readonly property int band: wizard.calibBandIndex
    readonly property bool lastBand: band === calibrator.bandCount - 1

    title: qsTr("Band %1 of %2 - %3")
        .arg(band + 1).arg(calibrator.bandCount).arg(calibrator.bandLabel(band))
    subtitle: qsTr("Drag the slider down until the tone is just barely audible.")
    nextLabel: lastBand ? qsTr("Finish") : qsTr("Next band")
    onNextClicked: {
        calibrator.setThresholdDb(band, levelSlider.value)
        if (lastBand)
            tone.stop()
        wizard.next()
    }

    onBandChanged: retune()
    Component.onCompleted: retune()
    Component.onDestruction: tone.stop()

    function retune() {
        levelSlider.value = calibrator.hasThreshold(band) ? calibrator.thresholdDb(band) : -40
        tone.setLevelDb(levelSlider.value)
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
            from: -90
            to: -20
            value: -40
            onMoved: tone.setLevelDb(value)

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

        Item { Layout.fillHeight: true }
    }
}
