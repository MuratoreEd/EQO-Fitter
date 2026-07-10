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
            color: Qt.rgba(0, 0, 0, 0.25)
            border.width: 1
            border.color: Theme.stroke

            // Accent stripe down the left edge of the code block.
            Rectangle {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.margins: 10
                width: 2
                radius: 1
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.accent }
                    GradientStop { position: 1; color: Theme.accentAlt }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                anchors.leftMargin: 26
                spacing: 10

                Text {
                    text: qsTr("CONFIG.TXT PREVIEW")
                    color: Theme.textTertiary
                    font.pixelSize: 11
                    font.letterSpacing: 1.2
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: preferenceRoute ? matcher.finalConfigText() : calibrator.compensationConfigText()
                    color: Theme.textPrimary
                    font.family: Theme.monoFont
                    font.pixelSize: 14
                    lineHeight: 1.45
                    wrapMode: Text.WrapAnywhere
                }
            }
        }
    }
}
