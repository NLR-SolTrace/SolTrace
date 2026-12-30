import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs

import SolTrace

ApplicationWindow {
    id: main_window

    title: "SolTrace - " + AppData.current_version_info

    width: 1280
    height: 720
    visible: true

    minimumWidth: 700
    minimumHeight: 600

    Material.theme: Material.Dark
    Material.accent: Material.Blue
    Material.foreground: App.theme.fontColor

    font.pointSize: App.theme.labelSize
    font.family: "Roboto"
    font.features: {"liga" : 0, "clig" : 0}

    FileController {
        id: file_controller
    }

    Shortcut {
        sequences: [StandardKey.Save]
        enabled: !!AppData.file_source.current_database
                 && !AppData.file_source.is_loading
        onActivated: file_controller.save_current()
    }

    Shortcut {
        sequences: [StandardKey.Open]
        enabled: !AppData.file_source.is_loading
        onActivated: file_controller.open_file()
    }

    Shortcut {
        sequences: ["Ctrl+1"]
        context: Qt.ApplicationShortcut
        onActivated: App.view.workflow_phase = ViewModule.Load
    }

    Shortcut {
        sequences: ["Ctrl+2"]
        context: Qt.ApplicationShortcut
        onActivated: App.view.workflow_phase = ViewModule.Configure
    }

    Shortcut {
        sequences: ["Ctrl+3"]
        context: Qt.ApplicationShortcut
        onActivated: App.view.workflow_phase = ViewModule.Simulate
    }

    Shortcut {
        sequences: ["Ctrl+4"]
        context: Qt.ApplicationShortcut
        onActivated: App.view.workflow_phase = ViewModule.Analyze
    }

    SimulationScene {
        id: simulation_scene

        anchors.fill: parent
    }

    CorePanel {
        blur_source: simulation_scene
        projectedAxes: simulation_scene.projectedAxes
        anchors.fill: parent
    }

    GetStartedDialog {
        id: get_started_dialog
    }

    DragAndDrop {

    }

    Component.onCompleted: {
        if (AppData.show_get_started_on_start) {
            Qt.callLater(get_started_dialog.open)
        }
    }
}
