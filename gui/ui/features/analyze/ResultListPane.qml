import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

ColumnLayout {
    id: root

    signal closeRequested()

    spacing: 8

    function formatRayCount(count) {
        const number = Number(count)
        const formatted = number.toLocaleString(Qt.locale(), "f", 0)
        return number === 1 ? qsTr("%1 ray").arg(formatted)
                            : qsTr("%1 rays").arg(formatted)
    }

    function formatDetail(value, suffix) {
        if (!isFinite(value)) {
            return "--"
        }

        return Number(value).toLocaleString(Qt.locale(), "G", 6)
                + (suffix.length ? " " + suffix : "")
    }

    function formatPowerPerRay() {
        const ray_area_weight = AppData.intersections.ray_area_weight
        const dni = AppData.flux.dni
        if (!isFinite(ray_area_weight) || ray_area_weight <= 0
                || !isFinite(dni) || dni < 0) {
            return "--"
        }

        return formatDetail(dni * ray_area_weight, "W")
    }

    function showResultMode() {
        App.view.simulation_content_view = true
        App.view.workflow_phase = ViewModule.Analyze
    }

    function showSceneMode() {
        App.view.simulation_content_view = false
    }

    InlineDocumentation {
        key: "analyze.results"
        Layout.fillWidth: true
    }

    Label {
        Layout.fillWidth: true
        visible: result_list.count === 0
        text: qsTr("No simulation results yet.")
        opacity: 0.7
        horizontalAlignment: Text.AlignHCenter
    }

    STFormPanel {
        Layout.fillWidth: true
        title: qsTr("Selected Result Summary")
        documentationKey: "analyze.results.summary"
        visible: AppData.intersections.has_results

        STFormRow {
            label: qsTr("Result")

            Label {
                Layout.fillWidth: true
                text: AppData.simulation.current_simulation_result_name
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignRight
            }
        }

        STFormRow {
            label: qsTr("Recorded Rays")

            Label {
                Layout.fillWidth: true
                text: root.formatRayCount(
                          AppData.intersections.ray_geometry.available_rays)
                horizontalAlignment: Text.AlignRight
            }
        }

        STFormRow {
            label: qsTr("Sun Rays Traced")

            Label {
                Layout.fillWidth: true
                text: Number(AppData.intersections.sun_ray_count)
                          .toLocaleString(Qt.locale(), "f", 0)
                horizontalAlignment: Text.AlignRight
            }
        }

        STFormRow {
            label: qsTr("Sun Plane Box")

            Label {
                Layout.fillWidth: true
                text: root.formatDetail(
                          AppData.intersections.sun_plane_width, "m")
                      + " × "
                      + root.formatDetail(
                          AppData.intersections.sun_plane_height, "m")
                horizontalAlignment: Text.AlignRight
            }
        }

        STFormRow {
            label: qsTr("Power per Ray")

            Label {
                Layout.fillWidth: true
                text: root.formatPowerPerRay()
                horizontalAlignment: Text.AlignRight
            }
        }
    }

    ListView {
        id: result_list
        property int previousCount: 0

        Layout.fillHeight: true
        Layout.fillWidth: true
        clip: true
        model: AppData.simulation.results

        ScrollBar.vertical: STScrollBar { }

        onCountChanged: {
            if (count > previousCount) {
                currentIndex = count - 1
            } else if (count === 0) {
                currentIndex = -1
            } else if (currentIndex < 0 || currentIndex >= count) {
                currentIndex = count - 1
            }
            previousCount = count
        }

        delegate: STExpandingItemDelegate {
            id: resultDelegate
            required property int index

            required property string name
            required property var when
            required property var ray_count

            text: name
            highlighted: result_list.currentIndex === index

            onDeleteRequested: AppData.simulation.delete_result(index)

            onRename: function(text) {
                AppData.simulation.rename_result(index, text)
            }

            onClicked: {
                result_list.currentIndex = index
                AppData.simulation.select_result(index)
                root.showResultMode()
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: Qt.formatDateTime(resultDelegate.when,
                                            "yyyy-MM-dd hh:mm:ss")
                    opacity: 0.7
                    elide: Text.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    text: root.formatRayCount(resultDelegate.ray_count)
                    opacity: 0.85
                    elide: Text.ElideRight
                }
            }

            STIconButton {
                icon: "\uf24d"
                label: qsTr("Create Scene")
                toolTip: qsTr("Create Scene from Result")

                onClicked: {
                    AppData.simulation.select_result(index)
                    AppData.simulation.duplicate_current_result_for_edit()
                    root.showSceneMode()
                    root.closeRequested()
                }
            }

            STIconButton {
                icon: "\uf019"
                label: qsTr("Export")
                toolTip: qsTr("Export Result")

                onClicked: {
                    AppData.simulation.select_result(index)
                    AppData.exporter.export_current()
                }
            }

            STIconButton {
                icon: "\uf2ed"
                label: qsTr("Delete")
                toolTip: qsTr("Delete Result")
                onClicked: confirmDelete.open()

                STDialog {
                    id: confirmDelete
                    title: qsTr("Confirm Deletion")

                    ColumnLayout {
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Are you sure you wish to delete the following simulation result?")
                            wrapMode: Text.Wrap
                        }

                        Label {
                            Layout.fillWidth: true
                            text: resultDelegate.name
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("This cannot be undone.")
                            opacity: 0.7
                        }
                    }

                    standardButtons: Dialog.Ok | Dialog.Cancel
                    onAccepted: resultDelegate.deleteRequested()
                }
            }
        }
    }
}
