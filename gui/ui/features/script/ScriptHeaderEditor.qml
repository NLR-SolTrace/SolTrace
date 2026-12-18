pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import SolTrace

STDialog {
    id: root

    required property var module
    required property string source
    required property string starterHeader
    property string originalSource: ""
    property var manifest: null
    property var parameters: []
    property int selectedParameter: -1
    property string validationMessage: ""
    readonly property int headerLength: module.header_length(originalSource)
    readonly property string originalHeader: originalSource.slice(0, Math.max(0, headerLength))
    readonly property bool structured: manifest !== null
    readonly property string replacement: structured ? manifestComment() : editableHeader(header_text.text)
    readonly property bool changed: structured
        ? headerLength === 0 || JSON.stringify(editedManifest()) !== JSON.stringify(manifest)
        : replacement !== editableHeader(originalHeader)
    readonly property bool pending: visible && (changed || parameter_editor.visible)
    readonly property bool validReplacement:
        replacement.length > 0 && module.header_length(replacement) === replacement.length

    signal updated(string draft)

    modal: true
    closePolicy: Popup.CloseOnEscape
    anchors.centerIn: parent
    width: Math.min((parent?.width ?? 732) - 32, 700)
    height: structured ? Math.min((parent?.height ?? 592) - 32, 560) : implicitHeight
    title: qsTr("Script Header")

    function editableHeader(text) {
        return text.replace(/\r\n/g, "\n").replace(/\s+$/, "")
    }

    function descriptionText(value) {
        const text = Array.isArray(value) ? value.join("\n") : String(value ?? "")
        return text.replace(/\r\n?/g, "\n")
    }

    function editedManifest() {
        const edited = Object.assign({}, manifest)
        if (title_field.text !== (manifest.title ?? "")) edited.title = title_field.text
        if (description_field.text !== descriptionText(manifest.description)) {
            edited.description = description_field.text
        }
        if (manifest.parameters !== undefined || parameters.length) edited.parameters = parameters
        return edited
    }

    function manifestComment() {
        // Escape the closing delimiter inside JSON string values.
        const json = JSON.stringify(editedManifest(), null, 2).replace(/\*\//g, "*\\u002f")
        return "/*\n" + json + "\n*/"
    }

    onAboutToShow: {
        originalSource = source
        const initialHeader = headerLength === 0 ? starterHeader : originalHeader
        const json = module.header_json(initialHeader)
        const candidate = json.length ? JSON.parse(json) : null
        const definitions = candidate?.parameters
        const canEditDefinitions = definitions === undefined ||
            (Array.isArray(definitions) && definitions.every(value =>
                value !== null && typeof value === "object" && !Array.isArray(value)))

        parameters = canEditDefinitions ? definitions ?? [] : []
        selectedParameter = -1
        validationMessage = ""
        title_field.text = typeof candidate?.title === "string" ? candidate.title : ""
        description_field.text = descriptionText(candidate?.description)
        header_text.text = editableHeader(initialHeader)
        const version = candidate?.schema_version
        manifest = canEditDefinitions && (version === undefined || version === 1) ? candidate : null
    }
    onOpened: {
        if (structured) title_field.forceActiveFocus()
        else if (header_text.visible) header_text.forceActiveFocus()
    }

    function editParameter(index) {
        parameter_editor.show(index, index >= 0 ? parameters[index] : null)
    }

    function storeParameter(index, definition) {
        const edited = parameters.slice()
        selectedParameter = index < 0 ? edited.length : index
        edited[selectedParameter] = definition
        parameters = edited
        validationMessage = ""
    }

    function moveParameter(offset) {
        const edited = parameters.slice()
        const destination = selectedParameter + offset
        const definition = edited.splice(selectedParameter, 1)[0]
        edited.splice(destination, 0, definition)
        parameters = edited
        selectedParameter = destination
        validationMessage = ""
    }

    function removeParameter() {
        const edited = parameters.slice()
        edited.splice(selectedParameter, 1)
        parameters = edited
        selectedParameter = Math.min(selectedParameter, edited.length - 1)
        validationMessage = ""
    }

    function updateDraft() {
        if (headerLength < 0 || source !== originalSource || !validReplacement) return
        if (structured) {
            const errors = module.header_errors(replacement)
            validationMessage = errors.length ? errors[0] : ""
            if (errors.length) return
        }

        const body = originalSource.slice(headerLength)
        let separator = ""
        if (headerLength === 0) {
            separator = body.length ? "\n\n" : ""
        } else if (originalHeader.startsWith("//") && originalHeader.endsWith("\n")) {
            separator = originalHeader.endsWith("\r\n") ? "\r\n" : "\n"
        } else if (replacement.startsWith("//") && body.length && !/^\r?\n/.test(body)) {
            separator = "\n"
        }
        updated(replacement + separator + body)
        accept()
    }

    contentItem: ColumnLayout {
        spacing: 8

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            wrapMode: Text.Wrap
            text: root.headerLength < 0
                  ? qsTr("Close the opening comment in the code editor before editing the header here.")
                  : root.source !== root.originalSource
                    ? qsTr("The script draft changed. Reopen Script Header to edit the new draft.")
                    : root.structured
                      ? root.validationMessage
                      : qsTr("Edit the opening comment. Use /* … */ or consecutive // lines.")
        }

        ColumnLayout {
            visible: root.structured
            Layout.fillWidth: true
            Layout.fillHeight: true

            STFormRow {
                label: qsTr("Title")

                STTextField {
                    id: title_field
                    Layout.fillWidth: true
                    Accessible.name: qsTr("Title")
                    onTextEdited: root.validationMessage = ""
                }
            }

            STFormRow {
                label: qsTr("Description")

                STScrollView {
                    id: description_scroll
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72
                    clip: true
                    contentWidth: availableWidth

                    TextArea {
                        id: description_field
                        width: description_scroll.availableWidth
                        Accessible.name: qsTr("Description")
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        selectByMouse: true
                        onTextChanged: root.validationMessage = ""
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true

                STPropertyLabel {
                    Layout.fillWidth: true
                    text: qsTr("Parameters")
                }

                STButton {
                    Layout.preferredWidth: 140
                    text: qsTr("Add Parameter")
                    onClicked: root.editParameter(-1)
                }
            }

            ListView {
                id: parameter_list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.parameters
                currentIndex: root.selectedParameter
                ScrollBar.vertical: STScrollBar {}

                delegate: STItemDelegate {
                    required property int index
                    required property var modelData
                    width: parameter_list.width
                    highlighted: root.selectedParameter === index
                    text: modelData.name && modelData.name !== modelData.id
                        ? qsTr("%1 (%2) · %3").arg(modelData.name).arg(modelData.id ?? "").arg(modelData.type ?? "")
                        : qsTr("%1 · %2").arg(modelData.id || qsTr("Unnamed parameter")).arg(modelData.type ?? "")
                    onClicked: root.selectedParameter = index
                    onDoubleClicked: root.editParameter(index)
                }

                Label {
                    anchors.centerIn: parent
                    visible: parameter_list.count === 0
                    text: qsTr("No parameters")
                }
            }

            RowLayout {
                STButton {
                    text: qsTr("Edit")
                    enabled: root.selectedParameter >= 0
                    onClicked: root.editParameter(root.selectedParameter)
                }

                STButton {
                    text: qsTr("Move Up")
                    enabled: root.selectedParameter > 0
                    onClicked: root.moveParameter(-1)
                }

                STButton {
                    text: qsTr("Move Down")
                    enabled: root.selectedParameter >= 0 && root.selectedParameter + 1 < root.parameters.length
                    onClicked: root.moveParameter(1)
                }

                STButton {
                    text: qsTr("Delete")
                    enabled: root.selectedParameter >= 0
                    onClicked: root.removeParameter()
                }
            }
        }

        STScrollView {
            id: header_scroll
            Layout.fillWidth: true
            Layout.preferredHeight: 190
            visible: !root.structured && root.headerLength >= 0
            clip: true
            contentWidth: availableWidth

            TextArea {
                id: header_text
                width: header_scroll.availableWidth
                Accessible.name: qsTr("Opening comment")
                textFormat: TextEdit.PlainText
                font.family: Qt.platform.os === "osx" ? "Menlo"
                                                     : Qt.platform.os === "windows"
                                                       ? "Consolas" : "DejaVu Sans Mono"
                wrapMode: TextEdit.Wrap
                selectByMouse: true
            }
        }
    }

    footer: STDialogButtonBox {
        STButton {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        STButton {
            text: qsTr("Update Draft")
            enabled: root.headerLength >= 0 && root.changed &&
                     root.validReplacement && root.source === root.originalSource
            onClicked: root.updateDraft()
        }
    }

    ScriptParameterDefinitionEditor {
        id: parameter_editor
        parent: Overlay.overlay
        module: root.module
        parameters: root.parameters
        onUpdated: (index, definition) => root.storeParameter(index, definition)
    }
}
