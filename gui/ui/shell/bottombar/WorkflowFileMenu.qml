import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

import SolTrace

STMenu {
    id: root

    property bool showNewScene: true

    FileController {
        id: file_controller
    }

    MenuItem {
        visible: root.showNewScene
        height: visible ? implicitHeight : 0
        text: qsTr("New Scene")
        onTriggered: file_controller.load_new()
    }

    MenuItem {
        text: qsTr("Open File...")
        enabled: !AppData.file_source.is_loading
        onTriggered: file_controller.open_file()
    }

    STMenu {
        id: recents_menu

        title: qsTr("Recent Files")
        enabled: recent_instantiator.count > 0

        Instantiator {
            id: recent_instantiator
            model: file_controller.recent_files

            delegate: MenuItem {
                required property string url

                implicitWidth: 220
                text: file_controller.file_name(url)
                onTriggered: file_controller.load_recent(url)
            }

            onObjectAdded: (index, object) => recents_menu.insertItem(index, object)
            onObjectRemoved: (index, object) => recents_menu.removeItem(object)
        }
    }
}
