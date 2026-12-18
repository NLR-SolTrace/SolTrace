import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs

import SolTrace

STScrollView {
    Layout.fillHeight: true
    Layout.fillWidth: true

    id: root

    property var module: AppData.script
    property string sourceLabel: qsTr("No source")
    property bool sourceModified: false
    readonly property Item popupLayer: Overlay.overlay

    function openEditor() {
        script_editor.openEditor()
    }
    readonly property string displaySourceLabel: sourceModified
                                                 ? sourceLabel + qsTr(" · Modified")
                                                 : sourceLabel

    readonly property string starterScript:
        script_editor.starterHeader + '\n\nconsole.log("Script complete.")\n'

    contentWidth: availableWidth

    function friendlyName(path) {
        const fileName = String(path).split("/").pop().replace(/\.js$/i, "")
        return fileName.replace(/[_-]+/g, " ")
                       .replace(/\b\w/g, letter => letter.toUpperCase())
    }

    function displayPath(url) {
        const value = decodeURIComponent(String(url))
        return value.split("/").pop() || value
    }

    function load_script(url, label) {
        const requestUrl = String(url).startsWith(":/")
                         ? "qrc" + String(url)
                         : url

        const request = new XMLHttpRequest()
        request.open("GET", requestUrl)
        request.onreadystatechange = function() {
            if (request.readyState === XMLHttpRequest.DONE) {
                if (request.status === 0 || request.status === 200) {
                    root.replaceScript(request.responseText,
                                       label || root.displayPath(url), false)
                } else {
                    console.warn("Unable to load script", requestUrl, request.status)
                    root.module.notify_error(qsTr("Could not load the script."))
                }
            }
        }
        request.send()
    }

    function newScript() {
        replaceScript(starterScript, qsTr("Unsaved script"), true)
    }

    function replaceScript(code, label, edit) {
        script_editor.withDiscardConfirmation(() => {
            root.module.code = code
            root.sourceLabel = label
            root.sourceModified = false
            script_editor.resetDraft()
            if (edit) root.openEditor()
        })
    }

    function outputText() {
        const lines = []
        for (let index = 0; index < output_model.count; ++index)
            lines.push(output_model.get(index).message)
        return lines.join("\n")
    }

    function copyOutput() {
        AppData.copy_text_to_clipboard(outputText())
    }

    function pathToFileUrl(path) {
        return "file://" + path
    }

    ListModel {
        id: output_model
    }

    Connections {
        target: AppData.script

        function onRunStarted(source) {
            output_model.clear()
        }

        function onLogged(type, msg) {
            output_model.append({
                type: type,
                message: msg,
            })
        }
    }

    readonly property ScriptEditorWindow editorWindow: ScriptEditorWindow {
        id: script_editor
        transientParent: root.Window.window
        module: root.module
        sourceLabel: root.displaySourceLabel

        onChangesApplied: (savedUrl) => {
            if (savedUrl) {
                root.sourceLabel = root.displayPath(savedUrl)
                root.sourceModified = false
            } else {
                root.sourceModified = true
            }
        }
        onScriptSaved: (fileUrl, activeScript) => {
            if (!activeScript) return
            root.sourceLabel = root.displayPath(fileUrl)
            root.sourceModified = false
        }
    }

    Connections {
        target: root.Window.window

        function onClosing(event) {
            if (!script_editor.visible) return
            if (script_editor.headerEditPending) {
                event.accepted = false
                script_editor.requestActivate()
                return
            }
            if (!script_editor.dirty) {
                script_editor.close()
                return
            }
            event.accepted = false
            script_editor.withDiscardConfirmation(() => {
                script_editor.resetDraft()
                script_editor.close()
                root.Window.window.close()
            })
        }
    }

    ScriptPositionEditor {
        id: position_editor_popup
        parent: root.popupLayer
        module: root.module.position_editor
    }

    Connections {
        target: root.module.position_editor

        function onActive_changed() {
            if (root.module.position_editor.active)
                position_editor_popup.open()
            else
                position_editor_popup.close()
        }
    }

    STPopup {
        id: api_popup
        parent: root.popupLayer
        modal: true
        focus: true
        enable_shadow: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        readonly property real popupMargin: 24

        onAboutToShow: api_browser.load()

        width: Math.max(320, Math.min((parent?.width ?? 368) - popupMargin * 2, 920))
        height: Math.max(320, Math.min((parent?.height ?? 368) - popupMargin * 2, 720))
        x: Math.round(((parent?.width ?? width) - width) / 2)
        y: Math.round(((parent?.height ?? height) - height) / 2)

        contentItem: ColumnLayout {
            spacing: 8

            RowLayout {
                Layout.fillWidth: true

                Label {
                    Layout.fillWidth: true

                    text: qsTr("Script API")
                    font.bold: true
                    elide: Label.ElideRight
                }

                STIconButton {
                    icon: "\uf00d"
                    toolTip: qsTr("Close")
                    onClicked: api_popup.close()
                }
            }

            ScriptApiBrowser {
                id: api_browser
                Layout.fillWidth: true
                Layout.fillHeight: true
                module: root.module
            }
        }
    }

    STDialog {
        id: external_api
        parent: root.popupLayer
        anchors.centerIn: parent
        modal: true
        title: qsTr("External API")
        width: Math.min(480, (parent?.width ?? 512) - 32)

        ColumnLayout {
            width: external_api.availableWidth

            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Allow local clients to access the current scene, script output, and files in the script working directory.")
            }
            CheckBox {
                id: allow_edits
                text: qsTr("Allow scene changes, simulations and exports")
                enabled: !root.module.rpc_connection.length
            }
            Label {
                Layout.fillWidth: true
                text: root.module.rpc_connection.length ? qsTr("Listening for local connections") : qsTr("Disconnected")
            }
            RowLayout {
                Layout.fillWidth: true
                STButton {
                    Layout.fillWidth: true
                    text: root.module.rpc_connection.length ? qsTr("Stop") : qsTr("Start")
                    onClicked: {
                        if (root.module.rpc_connection.length) root.module.stop_rpc()
                        else if (!root.module.start_rpc(allow_edits.checked))
                            root.module.notify_error(qsTr("Could not start the local API."))
                    }
                }
                STButton {
                    Layout.fillWidth: true
                    text: qsTr("Copy Connection")
                    enabled: root.module.rpc_connection.length > 0
                    onClicked: AppData.copy_text_to_clipboard(root.module.rpc_connection)
                }
            }
            STButton {
                Layout.fillWidth: true
                text: qsTr("Copy MCP Configuration")
                enabled: root.module.rpc_connection.length > 0 && root.module.mcp_executable().length > 0
                onClicked: {
                    const connection = JSON.parse(root.module.rpc_connection)
                    const config = { mcpServers: { soltrace: {
                        command: root.module.mcp_executable(),
                        args: [connection.endpoint],
                        env: { SOLTRACE_RPC_TOKEN: connection.token }
                    }}}
                    AppData.copy_text_to_clipboard(JSON.stringify(config, null, 2))
                }
            }
        }
        standardButtons: Dialog.Close
    }

    ColumnLayout {
        width: root.availableWidth

        InlineDocumentation {
            key: "script.interface"
            Layout.fillWidth: true
        }

        STButton {
            Layout.fillWidth: true
            visible: Qt.platform.os !== "wasm"
            text: root.module.rpc_connection.length ? qsTr("External API (Connected)") : qsTr("External API")
            onClicked: external_api.open()
        }

        STPropertyPanel {
            Layout.fillWidth: true

            title: qsTr("Source")
            collapsible: true
            columns: 1

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: root.module.title.length
                          ? root.module.title : qsTr("No script loaded")
                    font.bold: true
                    elide: Label.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    text: root.displaySourceLabel
                    opacity: 0.65
                    elide: Label.ElideMiddle
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                STButton {
                    Layout.fillWidth: true

                    text: qsTr("New")
                    onClicked: root.newScript()
                }

                STButton {
                    Layout.fillWidth: true

                    text: qsTr("Load")

                    onClicked: file_menu.open()

                    STMenu {
                        id: file_menu
                        MenuItem {
                            text: qsTr("Open")
                            onClicked: openFileDialog.open()
                        }

                        STMenu {
                            id: recents_menu
                            title: qsTr("Builtins")
                            enabled: recent_instantiator.count > 0

                            Instantiator {
                                id: recent_instantiator
                                model: root.module.builtin_scripts

                                delegate: MenuItem {
                                    implicitWidth: 140
                                    text: root.friendlyName(modelData)
                                    onTriggered: root.load_script(modelData, text)
                                }
                                onObjectAdded: (index, object) => recents_menu.insertItem(index, object)
                                onObjectRemoved: (index, object) => recents_menu.removeItem(object)
                            }
                        }
                    }

                    FileDialog {
                        id: openFileDialog
                        parentWindow: root.Window.window
                        onAccepted: {
                            var str_file = String(selectedFile)

                            currentFolder = str_file.substring(0, str_file.lastIndexOf("/"))
                            root.load_script(str_file, root.displayPath(str_file))
                        }
                    }
                }

                STButton {
                    Layout.fillWidth: true

                    text: qsTr("Edit")
                    onClicked: root.openEditor()
                }

                STIconButton {
                    icon: "\uf02d"
                    toolTip: qsTr("Show Script API")
                    onClicked: api_popup.open()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: validation_content.implicitHeight + 12
                radius: 8
                color: root.module.valid
                       ? Qt.rgba(0.25, 0.75, 0.4, 0.10)
                       : Qt.rgba(0.9, 0.25, 0.25, 0.10)
                visible: root.module.code.length > 0

                RowLayout {
                    id: validation_content
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 6
                    spacing: 8

                    Label {
                        text: root.module.valid ? "\uf058" : "\uf071"
                        font.family: "Font Awesome 7 Free"
                        color: root.module.valid
                               ? Material.color(Material.Green)
                               : Material.color(Material.Red)
                    }

                    Label {
                        Layout.fillWidth: true
                        text: root.module.valid
                              ? qsTr("Ready to run")
                              : root.module.parse_errors.join("\n")
                        color: root.module.valid
                               ? Material.foreground
                               : Material.color(Material.Red)
                        wrapMode: Label.WrapAtWordBoundaryOrAnywhere
                    }

                    STIconButton {
                        visible: !root.module.valid
                        icon: "\uf304"
                        toolTip: qsTr("Edit Script")
                        onClicked: root.openEditor()
                    }
                }
            }
        }

        STPropertyPanel {
            Layout.fillWidth: true

            title: qsTr("Parameters")
            collapsible: true
            columns: 1

            Label {
                visible: root.module.description.length
                Layout.fillWidth: true

                wrapMode: Label.WrapAtWordBoundaryOrAnywhere
                text: root.module.description
            }

            Label {
                visible: parameter_list.count === 0
                Layout.fillWidth: true
                text: root.module.valid
                      ? qsTr("This script has no parameters.")
                      : qsTr("Valid script parameters will appear here.")
                opacity: 0.65
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Label.WrapAtWordBoundaryOrAnywhere
            }

            ListView {
                id: parameter_list

                visible: count > 0
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(contentHeight, 6 * 76)

                model: root.module.properties
                clip: true
                spacing: 4

                ScrollBar.vertical: STScrollBar { }

                delegate: ScriptParameterDelegate {
                    width: Math.max(0, ListView.view.width - 8)
                    scriptModule: root.module
                }
            }
        }

        STPropertyPanel {
            Layout.fillWidth: true
            title: qsTr("Execute")
            columns: 1

            STFormRow {
                Layout.fillWidth: true
                label: qsTr("Working directory")

                RowLayout {
                    Layout.fillWidth: true

                    STTextField {
                        Layout.fillWidth: true
                        text: root.module.working_directory

                        onAccepted: root.module.working_directory = text
                        onTextEdited: root.module.working_directory = text
                    }

                    STIconButton {
                        icon: "\uf07c"
                        toolTip: qsTr("Select Working Directory")
                        onClicked: workingDirectoryDialog.open()

                        FolderDialog {
                            id: workingDirectoryDialog
                            parentWindow: root.Window.window
                            currentFolder: root.pathToFileUrl(
                                               root.module.working_directory)

                            onAccepted: {
                                const value = String(selectedFolder)
                                root.module.working_directory = decodeURIComponent(
                                            value.replace(/^file:\/\//, ""))
                            }
                        }
                    }
                }
            }

            STButton {
                text: qsTr("Run Script")
                left_text_icon: "\uf04b"
                Layout.fillWidth: true

                enabled: root.module.valid

                onClicked: root.module.run()
            }

        }


        STPropertyPanel {
            Layout.fillWidth: true

            title: qsTr("Output")
            collapsible: true
            columns: 1

            RowLayout {
                Layout.fillWidth: true
                visible: output_model.count > 0

                Item { Layout.fillWidth: true }

                STIconButton {
                    icon: "\uf0c5"
                    toolTip: qsTr("Copy All Output")
                    onClicked: root.copyOutput()
                }

                STIconButton {
                    icon: "\uf2ed"
                    toolTip: qsTr("Clear Output")
                    onClicked: output_model.clear()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 160
                radius: 8
                color: Qt.rgba(0, 0, 0, 0.12)
                border.width: 1
                border.color: Material.dividerColor

                ListView {
                    id: output_list
                    anchors.fill: parent
                    anchors.margins: 8

                    model: output_model
                    clip: true
                    spacing: 4

                    ScrollBar.vertical: STScrollBar { }

                    delegate: RowLayout {
                        id: output_row

                        required property string message
                        required property int type

                        width: ListView.view.width
                        spacing: 6

                        Label {
                            Layout.alignment: Qt.AlignTop
                            text: output_row.type === 2 ? "\uf057"
                                                       : output_row.type === 1
                                                         ? "\uf071" : "\uf05a"
                            font.family: "Font Awesome 7 Free"
                            color: output_row.type === 2
                                   ? Material.color(Material.Red)
                                   : output_row.type === 1
                                     ? Material.color(Material.Yellow)
                                     : Material.foreground
                        }

                        Label {
                            Layout.fillWidth: true
                            text: output_row.message
                            wrapMode: Label.WrapAtWordBoundaryOrAnywhere

                            color: output_row.type === 2
                                   ? Material.color(Material.Red)
                                   : output_row.type === 1
                                     ? Material.color(Material.Yellow)
                                     : Material.foreground
                        }
                    }

                    onCountChanged: positionViewAtEnd()

                    Label {
                        anchors.centerIn: parent
                        width: parent.width - 24
                        visible: output_model.count === 0
                        text: qsTr("Script output will appear here.")
                        opacity: 0.55
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Label.WrapAtWordBoundaryOrAnywhere
                    }
                }
            }
        }

    }
}
