import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

import SolTrace

STDialog {
    id: root

    required property var tableModel
    required property string quantityName
    required property bool tableEnabled
    property color graphColor: Material.color(Material.Blue)
    property string csvError: ""

    signal tableEnabledRequested(bool enabled)

    title: qsTr("%1 by incidence angle").arg(quantityName)
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 520
    height: parent ? Math.min(580, parent.height - 20) : 580
    modal: true
    standardButtons: Dialog.Close
    onAboutToShow: csvError = ""

    Connections {
        target: root.tableModel

        function onCsv_import_failed(message) {
            root.csvError = message
        }
    }

    FileDialog {
        id: importCsvDialog
        title: qsTr("Import CSV")
        nameFilters: [qsTr("CSV files (*.csv)")]
        onAccepted: root.csvError = root.tableModel.import_csv(selectedFile)
    }

    FileDialog {
        id: exportCsvDialog
        title: qsTr("Export CSV")
        nameFilters: [qsTr("CSV files (*.csv)")]
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        onAccepted: root.csvError = root.tableModel.export_csv(selectedFile)
    }

    footer: STDialogButtonBox {
        STButton {
            text: qsTr("+ Add row")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            enabled: !!root.tableModel
            onClicked: {
                root.tableModel.append()
                tableView.positionViewAtEnd()
            }
        }

        STButton {
            text: qsTr("Import CSV")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            enabled: !!root.tableModel
            onClicked: {
                root.csvError = ""
                if (!root.tableModel.open_csv_in_browser())
                    importCsvDialog.open()
            }
        }

        STButton {
            text: qsTr("Export CSV")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            enabled: root.tableModel ? root.tableModel.count > 0 : false
            onClicked: {
                root.csvError = ""
                const filename = root.quantityName.toLowerCase() + ".csv"
                if (!root.tableModel.save_csv_in_browser(filename))
                    exportCsvDialog.open()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        STSwitch {
            text: qsTr("Use angle-dependent %1").arg(root.quantityName.toLowerCase())
            checked: root.tableEnabled
            onToggled: root.tableEnabledRequested(checked)
        }

        Label {
            Layout.fillWidth: true
            text: root.csvError || qsTr("Values are linearly interpolated between incidence angles. Angles must be in strictly increasing order.")
            textFormat: Text.PlainText
            wrapMode: Label.WrapAtWordBoundaryOrAnywhere
            color: root.csvError ? Material.color(Material.Red, Material.Shade200)
                                 : Material.foreground
            opacity: root.csvError ? 1 : 0.75
        }

        AngularOpticalGraph {
            Layout.fillWidth: true
            Layout.preferredHeight: 145
            model: root.tableModel
            quantityName: root.quantityName
            lineColor: root.graphColor
        }

        ListView {
            id: tableView

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: root.tableModel

            ScrollBar.vertical: STScrollBar { }

            header: RowLayout {
                width: tableView.width
                spacing: 6

                Item {
                    Layout.preferredWidth: 28
                }

                Label {
                    Layout.preferredWidth: 190
                    text: qsTr("Incidence angle (mrad)")
                    font.bold: true
                }

                Label {
                    Layout.fillWidth: true
                    text: root.quantityName
                    font.bold: true
                }

                Item {
                    Layout.preferredWidth: 32
                }
            }

            delegate: RowLayout {
                id: tableRow

                required property int index

                width: tableView.width
                spacing: 6

                Label {
                    Layout.preferredWidth: 28
                    text: tableRow.index + 1
                    horizontalAlignment: Text.AlignHCenter
                }

                STDoubleSpinBox {
                    Layout.preferredWidth: 190
                    from: tableRow.index > 0
                          ? root.tableModel.data(root.tableModel.index(
                                                     tableRow.index - 1, 0)) + 0.001
                          : 0
                    to: tableRow.index + 1 < root.tableModel.count
                        ? root.tableModel.data(root.tableModel.index(
                                                   tableRow.index + 1, 0)) - 0.001
                        : 3141.592
                    decimals: 3
                    stepSize: 10
                    value: root.tableModel.data(
                               root.tableModel.index(tableRow.index, 0))
                    onValueModified: root.tableModel.setData(
                                         root.tableModel.index(tableRow.index, 0),
                                         value,
                                         Qt.EditRole)
                }

                STDoubleSpinBox {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    decimals: 4
                    stepSize: 0.01
                    value: root.tableModel.data(
                               root.tableModel.index(tableRow.index, 1))
                    onValueModified: root.tableModel.setData(
                                         root.tableModel.index(tableRow.index, 1),
                                         value,
                                         Qt.EditRole)
                }

                STIconButton {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    icon: "\uf00d"
                    iconSize: 10
                    enabled: root.tableModel.count > 1
                    toolTip: qsTr("Remove row")
                    onClicked: root.tableModel.remove(tableRow.index)
                }
            }

        }
    }
}
