import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: qsTr("Layer 1 - pick your baseline")
    subtitle: qsTr("Keep your music playing. Each selection is applied instantly - choose whichever sounds best.")
    nextEnabled: matcher.selectedBaseline >= 0
    onNextClicked: {
        matcher.lockBaseline()
        wizard.next()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Repeater {
            model: matcher.baselineNames
            Card {
                required property int index
                required property string modelData
                Layout.fillWidth: true
                title: modelData
                selected: matcher.selectedBaseline === index
                onClicked: matcher.previewBaseline(index)
            }
        }

        Item { Layout.fillHeight: true }
    }
}
