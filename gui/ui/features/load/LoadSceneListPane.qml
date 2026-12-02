import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import SolTrace

ColumnLayout {
    id: root

    spacing: 8

    readonly property bool loadingScene: AppData.file_source.is_loading
    property bool showLoadStatus: loadingScene

    onLoadingSceneChanged: {
        if (loadingScene) {
            hideLoadStatus.stop()
            showLoadStatus = true
        } else if (showLoadStatus) {
            hideLoadStatus.restart()
        }
    }

    Timer {
        id: hideLoadStatus
        interval: 3000
        onTriggered: root.showLoadStatus = false
    }

    FileController {
        id: file_controller
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        STButton {
            Layout.fillWidth: true
            enabled: !AppData.file_source.is_loading
            text: qsTr("Import")
            left_text_icon: "\uf56f"
            onClicked: file_menu.open()

            WorkflowFileMenu {
                id: file_menu
                showNewScene: false
            }
        }

        STButton {
            Layout.fillWidth: true
            text: qsTr("Examples")
            left_text_icon: "\ue52f"
            onClicked: file_controller.open_example()
        }

        STButton {
            Layout.fillWidth: true
            text: qsTr("Blank")
            left_text_icon: "\uf055"
            onClicked: new_name_pop.open()

            STDialog {
                id: new_name_pop

                modal: false

                STTextField {
                    id: text_input
                    placeholderText: qsTr("New scene name...")

                    onAccepted: new_name_pop.accept()
                }

                standardButtons: Dialog.Ok | Dialog.Cancel

                onAccepted: AppData.file_source.append_new(text_input.text)
            }
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: root.showLoadStatus
        spacing: 4

        Label {
            Layout.fillWidth: true
            text: AppData.file_source.load_status
            elide: Text.ElideRight
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: root.loadingScene || AppData.file_source.load_progress === 100
            indeterminate: root.loadingScene && AppData.file_source.load_progress === 0
            from: 0
            to: 100
            value: AppData.file_source.load_progress
            Accessible.name: AppData.file_source.load_status
        }
    }

    SceneListPane {
        Layout.fillWidth: true
        Layout.fillHeight: true
        showFooter: false
    }
}
