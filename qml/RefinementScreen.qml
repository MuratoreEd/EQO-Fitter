import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: qsTr("Layer 2 - refine it")
    subtitle: qsTr("Subtle variations of your baseline. Again: click, listen, keep what wins.")
    nextEnabled: matcher.selectedRefinement >= 0
    onNextClicked: wizard.next()

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Repeater {
            model: matcher.refinementNames
            Card {
                required property int index
                required property string modelData
                Layout.fillWidth: true
                title: modelData
                selected: matcher.selectedRefinement === index
                onClicked: matcher.previewRefinement(index)
            }
        }

        Item { Layout.fillHeight: true }
    }
}
