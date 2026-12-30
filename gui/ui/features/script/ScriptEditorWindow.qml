import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs

import SolTrace

ApplicationWindow {
    id: root

    required property var module
    property string sourceLabel: qsTr("Unsaved script")
    property string workingCode: ""
    property bool outputVisible: false
    property string runSource: ""
    property int errorLine: -1
    readonly property bool dirty: workingCode !== module.code
    readonly property bool headerEditPending: header_editor.pending
    readonly property string starterHeader: `/*{
  "schema_version": 1,
  "title": "New Script",
  "description": "Describe what this script creates or changes.",
  "parameters": []
}*/`
    property url lastSavedUrl: ""
    property string lastSavedCode: ""
    readonly property string displayedSourceLabel: String(lastSavedUrl).length > 0
        ? fileName(lastSavedUrl) + (workingCode !== lastSavedCode ? qsTr(" · Modified") : "")
        : sourceLabel

    signal changesApplied(var savedUrl)
    signal scriptSaved(var fileUrl, bool activeScript)

    title: qsTr("SolTrace Script Editor")
    width: 1120
    height: 760
    minimumWidth: 740
    minimumHeight: 480
    modality: Qt.NonModal

    Material.theme: Material.Dark
    Material.accent: Material.Blue
    Material.foreground: App.theme.fontColor
    font.pointSize: App.theme.labelSize
    font.family: "Roboto"

    function openEditor() {
        if (!visible) resetDraft()
        api_browser.load()
        if (visibility === Window.Minimized) showNormal()
        else show()
        raise()
        requestActivate()
        code_editor.forceActiveFocus()
    }

    function resetDraft() {
        workingCode = module.code
        lastSavedUrl = ""
        lastSavedCode = ""
    }

    function withDiscardConfirmation(action) {
        if (headerEditPending) {
            requestActivate()
            return
        }
        if (visible && dirty) {
            if (discard_dialog.action) return
            discard_dialog.action = action
            discard_dialog.open()
        } else {
            action()
        }
    }

    function applyChanges() {
        const savedUrl = workingCode === lastSavedCode && String(lastSavedUrl).length > 0
                       ? lastSavedUrl : null
        module.code = workingCode
        changesApplied(savedUrl)
    }

    function fileName(url) {
        const value = decodeURIComponent(String(url))
        return value.split("/").pop() || value
    }

    function selectErrorLine() {
        if (errorLine < 1 || workingCode !== runSource) return
        const text = code_editor.text
        let start = 0
        for (let line = 1; line < errorLine; ++line) {
            const newline = text.indexOf("\n", start)
            if (newline < 0) return
            start = newline + 1
        }
        const newline = text.indexOf("\n", start)
        const end = newline < 0 ? text.length : newline
        code_editor.forceActiveFocus()
        code_editor.select(end, start)

        const flickable = editor_scroll.contentItem
        const target = code_editor.positionToRectangle(start)
        flickable.contentX = flickable.originX
        flickable.contentY = Math.max(flickable.originY,
            Math.min(target.y - flickable.height / 2,
                     flickable.originY + flickable.contentHeight - flickable.height))
    }

    ListModel { id: run_output }

    Connections {
        target: root.module

        function onRunStarted(source) {
            root.runSource = source
            root.errorLine = -1
            run_output.clear()
            root.outputVisible = true
        }

        function onLogged(type, message) {
            run_output.append({ severity: type, message: message })
        }

        function onRunDiagnostic(line, stack) {
            root.errorLine = line
            if (stack.length) run_output.append({ severity: 0, message: stack })
        }
    }

    onClosing: (event) => {
        if (headerEditPending) {
            event.accepted = false
            return
        }
        if (!dirty) return
        event.accepted = false
        withDiscardConfirmation(() => {
            resetDraft()
            close()
        })
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                text: root.displayedSourceLabel
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
            }

            STIconButton {
                icon: "\uf120"
                label: root.outputVisible ? qsTr("Hide Output") : qsTr("Show Output")
                onClicked: root.outputVisible = !root.outputVisible
            }

            STIconButton {
                icon: "\uf1dc"
                label: qsTr("Script Header")
                toolTip: qsTr("Edit the script title, description, and parameters")
                onClicked: header_editor.open()
            }
        }

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Rectangle {
                SplitView.fillWidth: true
                SplitView.minimumWidth: 320
                radius: 8
                color: "#1e2026"
                border.width: 1
                border.color: code_editor.activeFocus
                              ? Material.accentColor : Material.dividerColor

                Rectangle {
                    id: line_gutter

                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.margins: 1
                    width: number_metrics.advanceWidth + 16
                    color: "#252830"
                    clip: true

                    // The editor does not wrap. Keep one text offset per
                    // logical line, including empty and trailing lines.
                    readonly property var lineStarts: {
                        const starts = [0]
                        const text = code_editor.text
                        let newline = text.indexOf("\n")
                        while (newline !== -1) {
                            starts.push(newline + 1)
                            newline = text.indexOf("\n", newline + 1)
                        }
                        return starts
                    }
                    readonly property real scrollOffset:
                        editor_scroll.contentItem.contentY - editor_scroll.contentItem.originY
                    property int firstVisibleLine: 0
                    property int lastVisibleLine: 0
                    property var visibleRects: []

                    onLineStartsChanged: Qt.callLater(updateVisibleLines)
                    onScrollOffsetChanged: Qt.callLater(updateVisibleLines)
                    onHeightChanged: Qt.callLater(updateVisibleLines)
                    Component.onCompleted: Qt.callLater(updateVisibleLines)

                    Connections {
                        target: code_editor
                        function onContentHeightChanged() {
                            Qt.callLater(line_gutter.updateVisibleLines)
                        }
                        function onFontChanged() {
                            Qt.callLater(line_gutter.updateVisibleLines)
                        }
                    }

                    // Search the actual text layout so the gutter also
                    // follows lines with different font metrics.
                    function lineAt(y) {
                        if (code_editor.contentHeight <= 0) return 0
                        let low = 0
                        let high = lineStarts.length - 1
                        while (low < high) {
                            const middle = Math.floor((low + high) / 2)
                            const rect = code_editor.positionToRectangle(lineStarts[middle])
                            if (rect.y + rect.height <= y)
                                low = middle + 1
                            else
                                high = middle
                        }
                        return low
                    }

                    function updateVisibleLines() {
                        // Defer layout queries until text replacement and
                        // scrolling have finished updating the document.
                        const first = lineAt(scrollOffset)
                        const last = lineAt(scrollOffset + height)
                        const rects = []
                        for (let i = first; i <= last; ++i)
                            rects.push(code_editor.positionToRectangle(lineStarts[i]))
                        firstVisibleLine = first
                        lastVisibleLine = last
                        visibleRects = rects
                    }

                    TextMetrics {
                        id: number_metrics
                        font: code_editor.font
                        text: "9".repeat(Math.max(2, String(line_gutter.lineStarts.length).length))
                    }

                    // Only create the line numbers currently in view.
                    Repeater {
                        model: line_gutter.visibleRects.length

                        Text {
                            required property int index
                            readonly property int lineIndex: line_gutter.firstVisibleLine + index
                            readonly property rect lineRect:
                                line_gutter.visibleRects[index] ?? Qt.rect(0, 0, 0, 0)
                            x: 4
                            y: lineRect.y - line_gutter.scrollOffset
                            width: line_gutter.width - 12
                            height: lineRect.height
                            text: lineIndex + 1
                            font: code_editor.font
                            color: "#9ba4b4"
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Rectangle {
                        anchors.right: parent.right
                        width: 1
                        height: parent.height
                        color: "#3a3d46"
                    }
                }

                STScrollView {
                    id: editor_scroll
                    anchors.left: line_gutter.right
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 1
                    anchors.topMargin: 1
                    anchors.bottomMargin: 1
                    clip: true
                    contentWidth: Math.max(availableWidth, code_editor.contentWidth)

                    TextArea {
                        id: code_editor

                        width: Math.max(editor_scroll.availableWidth, contentWidth)
                        text: root.workingCode
                        textFormat: TextEdit.PlainText
                        color: "#e5e7ed"
                        selectByMouse: true
                        wrapMode: TextEdit.NoWrap
                        font.family: Qt.platform.os === "osx" ? "Menlo"
                                                             : Qt.platform.os === "windows"
                                                               ? "Consolas"
                                                               : "DejaVu Sans Mono"
                        tabStopDistance: tab_metrics.advanceWidth
                        background: Item { }
                        onTextEdited: root.workingCode = text

                        TextMetrics {
                            id: tab_metrics
                            font: code_editor.font
                            text: " ".repeat(indentation.tabWidth)
                        }

                        ScriptIndentation {
                            id: indentation
                        }

                        Keys.onPressed: event => {
                            if (event.key !== Qt.Key_Tab && event.key !== Qt.Key_Backtab)
                                return
                            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
                                return
                            event.accepted = true
                            const anchor = cursorPosition === selectionStart
                                ? selectionEnd : selectionStart
                            const unindent = event.key === Qt.Key_Backtab ||
                                (event.modifiers & Qt.ShiftModifier) !== 0
                            const selection = indentation.change(textDocument, anchor,
                                                               cursorPosition, unindent)
                            root.workingCode = text
                            select(selection.x, selection.y)
                        }

                        ScriptSyntaxHighlighter {
                            textDocument: code_editor.textDocument
                        }
                    }
                }
            }

            Pane {
                SplitView.minimumWidth: 275
                SplitView.preferredWidth: 370
                padding: 8

                contentItem: ScriptApiBrowser {
                    id: api_browser
                    module: root.module
                }
            }
        }

        Pane {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(165, root.height * 0.3)
            visible: root.outputVisible
            padding: 6

            contentItem: ColumnLayout {
                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        Layout.fillWidth: true
                        text: root.errorLine > 0 && root.workingCode !== root.runSource
                            ? qsTr("Output from an earlier revision")
                            : qsTr("Script Output")
                    }

                    STButton {
                        visible: root.errorLine > 0 && root.workingCode === root.runSource
                        Layout.preferredWidth: 140
                        text: qsTr("Go to Line %1").arg(root.errorLine)
                        onClicked: root.selectErrorLine()
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 4
                    model: run_output
                    ScrollBar.vertical: STScrollBar { }

                    delegate: Label {
                        required property int severity
                        required property string message
                        width: ListView.view.width
                        text: message
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        color: severity === 2 ? Material.color(Material.Red)
                             : severity === 1 ? Material.color(Material.Yellow)
                             : Material.foreground
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: run_output.count === 0
                        text: qsTr("No output.")
                        opacity: 0.55
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: !root.dirty && root.module.parse_errors.length > 0
            text: root.module.parse_errors.join("\n")
            textFormat: Text.PlainText
            color: Material.color(Material.Red)
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                visible: root.dirty
                text: qsTr("Apply changes to use this draft in the Scripting panel.")
                wrapMode: Text.Wrap
                opacity: 0.7
            }

            Item { Layout.fillWidth: true; visible: !root.dirty }

            STButton {
                text: qsTr("Run Script")
                enabled: !root.dirty && root.module.valid
                onClicked: root.module.run()
            }

            STButton {
                text: qsTr("Save As…")
                onClicked: save_dialog.open()
            }

            STButton {
                text: qsTr("Close")
                onClicked: root.close()
            }

            STButton {
                text: qsTr("Apply")
                enabled: root.dirty
                onClicked: root.applyChanges()
            }
        }
    }

    ScriptHeaderEditor {
        id: header_editor
        parent: Overlay.overlay
        module: root.module
        source: root.workingCode
        starterHeader: root.starterHeader
        onUpdated: draft => root.workingCode = draft
    }

    FileDialog {
        id: save_dialog
        parentWindow: root
        fileMode: FileDialog.SaveFile
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        nameFilters: [qsTr("JavaScript files (*.js)")]
        defaultSuffix: "js"

        onAccepted: {
            if (!root.module.save_to(selectedFile, root.workingCode)) {
                save_failed_dialog.open()
                return
            }
            root.lastSavedUrl = selectedFile
            root.lastSavedCode = root.workingCode
            root.scriptSaved(selectedFile, !root.dirty)
        }
    }

    STDialog {
        id: save_failed_dialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Script save failed")
        standardButtons: Dialog.Ok

        Label { text: qsTr("Save failed. Check the file permissions and try again.") }
    }

    STDialog {
        id: discard_dialog
        property var action: null

        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        closePolicy: Popup.CloseOnEscape
        title: qsTr("Discard Script Changes")

        Label { text: qsTr("Discard the changes in this editor?") }

        footer: STDialogButtonBox {
            STButton {
                text: qsTr("Cancel")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            STDangerousButton {
                text: qsTr("Discard")
                onClicked: discard_dialog.accept()
            }
        }

        onAccepted: {
            const proceed = action
            action = null
            if (proceed) proceed()
        }
        onRejected: action = null
    }
}
