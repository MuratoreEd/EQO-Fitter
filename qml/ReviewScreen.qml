import QtQuick
import QtQuick.Layouts
import EqoFitter.Wizard

WizardScreen {
    readonly property bool preferenceRoute: wizard.route === WizardController.Preference

    title: qsTr("Review & apply")
    subtitle: qsTr("This will be written to EqualizerAPO's config.txt. The current config is backed up automatically first.")
    nextLabel: qsTr("Apply profile")
    onNextClicked: {
        const ok = preferenceRoute ? matcher.applyFinal() : calibrator.applyCompensation()
        if (ok)
            wizard.next()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.surface
            border.width: 1
            border.color: Theme.stroke

            Text {
                anchors.fill: parent
                anchors.margins: 16
                text: preferenceRoute ? matcher.finalConfigText() : calibrator.compensationConfigText()
                color: Theme.textPrimary
                font.family: "Consolas"
                font.pixelSize: 14
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
