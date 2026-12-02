import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Effects
import QtQuick.Layouts

import SolTrace

STScrollView {
    id: root

    Layout.fillHeight: true
    Layout.fillWidth: true

    contentWidth: availableWidth

    property bool showProgressStatus: false
    property bool simulationRunning: AppData.simulation.is_running
    property bool customRayCountSelected: false
    property bool customMaxRayCountSelected: false

    readonly property int autoRayCountValue: 0
    readonly property int customRayCountValue: -1
    readonly property var rayCountPresets: [
        { text: qsTr("10k"), value: 10000 },
        { text: qsTr("100k"), value: 100000 },
        { text: qsTr("500k"), value: 500000 },
        { text: qsTr("1M"), value: 1000000 },
        { text: qsTr("100M"), value: 100000000 },
        { text: qsTr("500M"), value: 500000000 }
    ]
    readonly property var customRayCountOption: {
        return { text: qsTr("Custom"), value: root.customRayCountValue }
    }
    readonly property var maxRayCountPresets: root.rayCountPresets.concat([
        { text: qsTr("2B"), value: AppData.simulation.ray_count_limit }
    ])

    function rayCountSelection(presets, count, customSelected) {
        if (customSelected || !presets.some(preset => preset.value === count))
            return customRayCountValue
        return count
    }

    onSimulationRunningChanged: {
        if (simulationRunning) {
            hideIdleStatusTimer.stop()
            showProgressStatus = true
        } else if (showProgressStatus) {
            hideIdleStatusTimer.restart()
        }
    }

    Timer {
        id: hideIdleStatusTimer
        interval: 3000
        repeat: false
        onTriggered: root.showProgressStatus = AppData.simulation.is_running
    }

    Component.onCompleted: showProgressStatus = simulationRunning

    ColumnLayout {
        width: root.availableWidth

        STFormPanel {
            title: qsTr("Trace Configuration")

            STDocumentationSection {
                key: "simulate.trace"
            }

            STComboBox {
                Layout.fillWidth: true
                model: AppData.simulation.runners
                textRole: "name"
                valueRole: "runner"
                currentIndex: AppData.simulation.runners.index_of(
                                  AppData.simulation.runner)
                onActivated: (index) => {
                    AppData.simulation.runner =
                            AppData.simulation.runners.runner_at(index)
                }
            }

            STDocumentationSection {
                key: "simulate.trace.rays"
            }

            STFormRow {
                label: qsTr("# Rays to Collect")

                ColumnLayout {
                    Layout.fillWidth: true

                    STComboBox {
                        id: rayCountPicker
                        Layout.fillWidth: true
                        model: root.rayCountPresets.concat([root.customRayCountOption])
                        textRole: "text"
                        valueRole: "value"
                        currentValue: root.rayCountSelection(
                                          root.rayCountPresets, AppData.simulation.ray_count,
                                          root.customRayCountSelected)
                        Accessible.name: qsTr("Rays to Collect")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Only rays that hit a scene element count toward this target.")

                        onActivated: index => {
                            const selected = valueAt(index)
                            root.customRayCountSelected = selected === root.customRayCountValue
                            if (!root.customRayCountSelected)
                                AppData.simulation.update_ray_count(selected)
                        }
                    }

                    STSpinBox {
                        Layout.fillWidth: true
                        visible: rayCountPicker.currentValue === root.customRayCountValue
                        from: 1
                        to: AppData.simulation.ray_count_limit
                        value: AppData.simulation.ray_count
                        Accessible.name: qsTr("Custom rays to collect")
                        onValueModified: AppData.simulation.update_ray_count(value)
                    }
                }
            }

            STFormRow {
                label: qsTr("Maximum Ray Launch Limit")

                ColumnLayout {
                    Layout.fillWidth: true

                    STComboBox {
                        id: maxRayCountPicker
                        Layout.fillWidth: true
                        model: [{ text: qsTr("Auto"), value: root.autoRayCountValue }]
                            .concat(root.maxRayCountPresets, [root.customRayCountOption])
                        textRole: "text"
                        valueRole: "value"
                        currentValue: AppData.simulation.max_ray_count_auto
                                      ? root.autoRayCountValue
                                      : root.rayCountSelection(
                                            root.maxRayCountPresets,
                                            AppData.simulation.max_ray_count,
                                            root.customMaxRayCountSelected)
                        Accessible.name: qsTr("Ray Launch Limit")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("The trace stops at this limit even if it has collected fewer rays than requested.")

                        onActivated: index => {
                            const selected = valueAt(index)
                            root.customMaxRayCountSelected = selected === root.customRayCountValue
                            if (selected === root.autoRayCountValue)
                                AppData.simulation.use_automatic_max_ray_count()
                            else
                                AppData.simulation.update_max_ray_count(
                                    root.customMaxRayCountSelected
                                    ? AppData.simulation.max_ray_count : selected)
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        opacity: 0.65
                        wrapMode: Text.Wrap
                        Layout.alignment: Qt.AlignRight
                        text: qsTr("Maximum %1 launches").arg(
                                  Number(AppData.simulation.max_ray_count)
                                      .toLocaleString(Qt.locale(), "f", 0))
                    }

                    STSpinBox {
                        Layout.fillWidth: true
                        visible: maxRayCountPicker.currentValue === root.customRayCountValue
                        from: 1
                        to: AppData.simulation.ray_count_limit
                        value: AppData.simulation.max_ray_count
                        Accessible.name: qsTr("Custom ray launch limit")
                        onValueModified: AppData.simulation.update_max_ray_count(value)
                    }
                }
            }

            STFormRow {
                label: qsTr("CPU Cores")
                visible: AppData.simulation.runner < 2

                STSpinBox {
                    Layout.fillWidth: true
                    from: 1
                    value: AppData.simulation.max_threads
                    to: 64
                    onValueModified: AppData.simulation.max_threads = value
                }
            }

            STFormRow {
                label: qsTr("Seed Value")

                STSpinBox {
                    Layout.fillWidth: true
                    from: 1
                    value: AppData.simulation.seed_value
                    to: 10000000
                    onValueModified: AppData.simulation.seed_value = value
                }
            }

            STDocumentationSection {
                key: "simulate.trace.options"
            }

            STFormRow {
                label: qsTr("Options")

                ColumnLayout {
                    Layout.fillWidth: true

                    STSwitch {
                        text: qsTr("Sun Shape")
                        checked: AppData.simulation.sun_shape
                        onToggled: AppData.simulation.sun_shape = checked
                    }

                    STSwitch {
                        text: qsTr("Optical Errors")
                        checked: AppData.simulation.optical_errors
                        onToggled: AppData.simulation.optical_errors = checked
                    }

                    STSwitch {
                        text: qsTr("Tracer Debug (if applicable)")
                        //checked: AppData.simulation.optical_errors
                        //onToggled: AppData.simulation.optical_errors = checked
                    }
                }
            }
        }

        STFormPanel {
            collapsible: true
            title: qsTr("Execution")
            documentationKey: "simulate.trace.results"

            STFormRow {
                label: qsTr("Progress")
                visible: root.showProgressStatus

                ProgressBar {
                    Layout.fillWidth: true
                    from: 0
                    to: 100
                    value: AppData.simulation.progress

                    enabled: AppData.simulation.is_running
                }
            }

            STFormRow {
                label: qsTr("Stage")
                visible: root.showProgressStatus

                Label {
                    Layout.fillWidth: true
                    text: AppData.simulation.is_running ?
                              AppData.simulation.current_stage : qsTr("Idle")
                }
            }

            STButton {
                Layout.fillWidth: true
                text: qsTr("Start Trace")
                left_text_icon: "\uf0da"
                visible: !AppData.simulation.is_running
                onClicked: {
                    AppData.simulation.run()
                }
            }

            STDangerousButton {
                Layout.fillWidth: true
                text: qsTr("Cancel Trace")
                left_text_icon: "\uf04d"
                visible: AppData.simulation.is_running
                onClicked: {
                    AppData.simulation.cancel()
                }
            }

        }
    }
}
