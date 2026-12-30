import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import SolTrace

STScrollView {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    contentWidth: availableWidth

    ColumnLayout {
        width: root.availableWidth
        spacing: 12

        Header {
            text: qsTr("Language")
        }

        STComboBox {
            textRole: "label"
            valueRole: "value"
            currentValue: AppData.language_preference
            model: [
                { label: qsTr("System default"), value: AppData.System },
                { label: "English", value: AppData.English },
                { label: "Español", value: AppData.Spanish },
                { label: "Deutsch", value: AppData.German }
            ]
            onActivated: AppData.language_preference = currentValue
        }

        Label {
            Layout.fillWidth: true
            color: Material.secondaryTextColor
            wrapMode: Text.WordWrap
            text: qsTr("Restart SolTrace after changing the language.")
        }
    }
}
