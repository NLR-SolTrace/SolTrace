import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STPopup {
    id: root

    signal modified(list<string> filter)

    property bool updating: false

    margins: 1
    padding: 8

    function open_with(initial_filter) {
        const filter = initial_filter || []
        updating = true

        for (let i = 0; i < ray_type_repeater.count; ++i) {
            const item = ray_type_repeater.itemAt(i)
            if (item) {
                item.checked = filter.indexOf(item.ray_type) !== -1
            }
        }

        updating = false

        open()
    }

    function current_filter() {
        let filter = []

        for (let i = 0; i < ray_type_repeater.count; ++i) {
            const item = ray_type_repeater.itemAt(i)
            if (item && item.checked) {
                filter.push(item.ray_type)
            }
        }

        return filter
    }

    function set_all(checked) {
        updating = true
        for (let i = 0; i < ray_type_repeater.count; ++i) {
            const item = ray_type_repeater.itemAt(i)
            if (item) {
                item.checked = checked
            }
        }
        updating = false
        modified(current_filter())
    }

    property var ray_type_model: [
        { label: qsTr("Create"), ray_type: "create" },
        { label: qsTr("Absorb"), ray_type: "absorb" },
        { label: qsTr("Reflect"), ray_type: "reflect" },
        { label: qsTr("Transmit"), ray_type: "transmit" },
        { label: qsTr("Virtual"), ray_type: "virtual" },
        { label: qsTr("Exit"), ray_type: "exit" },
    ]

    ColumnLayout {
        spacing: 6

        Label {
            Layout.fillWidth: true
            text: qsTr("Interaction Types")
            font.bold: true
        }

        ColumnLayout {
            Repeater {
                id: ray_type_repeater
                model: ray_type_model
                delegate: STSwitch {
                    Layout.fillWidth: true
                    property string ray_type: modelData.ray_type
                    text: modelData.label
                    onToggled: {
                        if (!root.updating) {
                            root.modified(root.current_filter())
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Material.dividerColor
        }

        RowLayout {
            Layout.fillWidth: true

            Item { Layout.fillWidth: true }

            STIconButton {
                label: qsTr("None")
                toolTip: qsTr("Hide all interaction types")
                onClicked: root.set_all(false)
            }

            STIconButton {
                label: qsTr("All")
                toolTip: qsTr("Show all interaction types")
                onClicked: root.set_all(true)
            }
        }
    }
}
