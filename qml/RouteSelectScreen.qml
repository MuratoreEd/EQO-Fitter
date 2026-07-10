import QtQuick
import QtQuick.Layouts

WizardScreen {
    title: qsTr("How do you want to tune?")
    subtitle: qsTr("Both paths write to EqualizerAPO instantly - your current config is always backed up first.")
    showNext: false

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Card {
            Layout.fillWidth: true
            implicitHeight: 92
            icon: Theme.iconEqualizer
            title: qsTr("Preference Matcher")
            caption: qsTr("Compare tuning profiles by ear while your music plays, then refine the winner. Subjective and fast.")
            onClicked: wizard.choosePreferenceRoute()
        }
        Card {
            Layout.fillWidth: true
            implicitHeight: 92
            icon: Theme.iconHeadphone
            title: qsTr("Loudness Calibration")
            caption: qsTr("Measure your hearing threshold with test tones at 7 frequencies and flatten the perceived response. Analytical.")
            onClicked: wizard.chooseLoudnessRoute()
        }

        Item { Layout.fillHeight: true }
    }
}
