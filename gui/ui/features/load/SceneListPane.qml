import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

ColumnLayout {
    id: root

    property var current_db: AppData.file_source.current_database
    property bool showFooter: true

    spacing: 8

    FileController {
        id: file_controller
    }

    Rectangle {
        color: Material.dividerColor
        Layout.preferredHeight: 1
        Layout.fillWidth: true
        Layout.leftMargin: 3
        Layout.rightMargin: 3
    }

    Label {
        Layout.fillWidth: true
        text: qsTr("Available Scenes")
        font.bold: true
    }

    Label {
        Layout.fillWidth: true
        visible: scene_list.count === 0
        text: qsTr("No scenes loaded.")
        opacity: 0.7
        horizontalAlignment: Text.AlignHCenter
    }

    ListView {
        id: scene_list

        Layout.fillHeight: true
        Layout.fillWidth: true
        model: AppData.file_source
        clip: true

        ScrollBar.vertical: STScrollBar { }

        delegate: STExpandingItemDelegate {
            id: db_delegate

            required property int index
            required property var database

            text: database.name

            highlighted: root.current_db === database

            onClicked: {
                AppData.file_source.set_current(index)
                App.view.simulation_content_view = false
            }

            onDeleteRequested: AppData.file_source.delete_db_at_index(index)

            onRename: function(text) {
                if (root.current_db) {
                    root.current_db.name = text
                }
            }

            Item {
                Layout.fillWidth: true
            }

            STIconButton {
                enabled: !!root.current_db && !AppData.file_source.is_loading
                icon: "\uf0c7"
                label: qsTr("Save")
                toolTip: qsTr("Save scene to file")

                onClicked: file_controller.save_current()
            }

            STIconButton {
                enabled: !!root.current_db && !AppData.file_source.is_loading
                icon: "\uf2ed"
                label: qsTr("Delete")
                toolTip: qsTr("Discard a scene")

                onClicked: confirm_pop.open()

                STDialog {
                    id: confirm_pop
                    title: qsTr("Confirm Deletion")

                    ColumnLayout {
                        Label {
                            text: qsTr("Are you sure you wish to delete the following scene?")
                        }

                        Label {
                            text: db_delegate.text
                        }
                    }

                    standardButtons: Dialog.Ok | Dialog.Cancel

                    onAccepted: db_delegate.deleteRequested()

                }
            }
        }
    }

    Rectangle {
        color: Material.dividerColor
        Layout.preferredHeight: 1
        Layout.fillWidth: true
        Layout.leftMargin: 3
        Layout.rightMargin: 3
    }

    SceneListFooter {
        Layout.fillWidth: true
        visible: root.showFooter
    }
}
