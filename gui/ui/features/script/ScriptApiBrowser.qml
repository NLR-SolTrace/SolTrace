import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

ColumnLayout {
    id: root

    required property var module
    property var entries: []
    property string selectedName: ""
    readonly property bool wide: width >= 640
    readonly property var categories: [qsTr("All APIs"), "db", "sim", "scenes", "flux", "refs"]
    readonly property var filteredEntries: {
        const terms = search.text.toLowerCase().trim().split(/\s+/)
        const category = root.categories[category_picker.currentIndex]
        return root.entries.filter(entry => {
            if (category_picker.currentIndex > 0 && entry.category !== category)
                return false
            const haystack = [entry.qualifiedName, entry.details, entry.returns || "",
                              ...entry.signatures].join(" ").toLowerCase()
            return terms.every(term => haystack.includes(term))
        })
    }
    readonly property var selectedMethod:
        filteredEntries.find(entry => entry.qualifiedName === selectedName) || null

    function load() {
        if (entries.length === 0) entries = module.api_reference()
    }

    RowLayout {
        Layout.fillWidth: true

        STSearchField {
            id: search
            Layout.fillWidth: true
            placeholderText: qsTr("Search functions…")
            onAccepted: {
                if (root.filteredEntries.length > 0)
                    root.selectedName = root.filteredEntries[0].qualifiedName
            }
        }

        STComboBox {
            id: category_picker
            model: root.categories
        }
    }

    SplitView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        orientation: root.wide ? Qt.Horizontal : Qt.Vertical

        handle: Item {
            implicitWidth: 9
            implicitHeight: 9

            Rectangle {
                anchors.centerIn: parent
                width: root.wide ? 2 : parent.width
                height: root.wide ? parent.height : 2
                radius: 1
                color: parent.SplitHandle.pressed || parent.SplitHandle.hovered
                    ? Material.accentColor : Material.dividerColor
            }
        }

        ColumnLayout {
            SplitView.minimumWidth: 170
            SplitView.preferredWidth: root.width * 0.42
            SplitView.minimumHeight: 80

            STItemDelegate {
                Layout.fillWidth: true
                text: qsTr("API Overview")
                highlighted: !root.selectedMethod
                onClicked: root.selectedName = ""
            }

            ListView {
                id: functions_list
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: Math.min(count * 48, 145)
                clip: true
                model: root.filteredEntries
                ScrollBar.vertical: STScrollBar { }

                delegate: STItemDelegate {
                    id: function_row
                    required property var modelData
                    text: modelData.qualifiedName
                    highlighted: root.selectedName === modelData.qualifiedName
                    onClicked: root.selectedName = modelData.qualifiedName

                    contentItem: ColumnLayout {
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: function_row.text
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: function_row.modelData.summary
                            textFormat: Text.PlainText
                            opacity: 0.7
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                visible: functions_list.count === 0
                text: qsTr("No matching functions.")
            }
        }

        STScrollView {
            id: details_scroll
            SplitView.fillWidth: root.wide
            SplitView.fillHeight: !root.wide
            SplitView.minimumWidth: 220
            SplitView.minimumHeight: 100
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: details_scroll.availableWidth

                Label {
                    Layout.fillWidth: true
                    text: root.selectedMethod ? root.selectedMethod.qualifiedName : qsTr("SolTrace Script API")
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                    font.bold: true
                }

                Repeater {
                    model: root.selectedMethod ? root.selectedMethod.signatures : []
                    delegate: Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: modelData
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        font.family: "monospace"
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: !!(root.selectedMethod && root.selectedMethod.returns)
                    text: visible ? qsTr("Returns %1").arg(root.selectedMethod.returns) : ""
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                }

                TextArea {
                    Layout.fillWidth: true
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.MarkdownText
                    background: Item { }
                    text: root.selectedMethod ? root.selectedMethod.details : qsTr("Scripts run as JavaScript and use these objects.\n\n- **`db`** edits the current scene's elements, geometry, and materials.\n- **`sim`** starts a ray trace with optional run settings.\n- **`scenes`** opens, switches, and exports scenes.\n- **`flux`** generates and inspects flux maps.\n- **`refs`** stores named references to elements in the current scene.\n\nSearch by function name, parameter, or what you want to do. Select a function for its signature and usage.")
                }
            }
        }
    }
}
