import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STScrollView {
    id: root

    readonly property var volume: AppData.ray_volume
    readonly property bool picking: App.view.mouse_mode === ViewModule.SelectRayVolumeUpstreamElement
    readonly property bool canPick: visible && volume.has_results && !volume.busy &&
        volume.contribution_mode !== FluxContribution.All &&
        App.view.workflow_phase === ViewModule.Analyze
    readonly property bool filterReady: volume.contribution_mode === FluxContribution.All ||
                                        volume.upstream_elements.length > 0

    onCanPickChanged: if (!canPick && picking) App.view.mouse_mode = ViewModule.Camera

    Shortcut {
        sequence: "Escape"
        enabled: root.picking
        onActivated: App.view.mouse_mode = ViewModule.Camera
    }

    clip: true
    contentWidth: availableWidth
    contentHeight: body.implicitHeight
    ScrollBar.vertical.policy: ScrollBar.AsNeeded
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    readonly property bool canEditLevels:
        !volume.canceling && (!volume.busy || volume.remeshing)

    function memoryText(bytes) {
        if (bytes < 1024 * 1024)
            return qsTr("%1 KiB").arg((bytes / 1024).toFixed(1))
        return qsTr("%1 MiB").arg((bytes / (1024 * 1024)).toFixed(1))
    }

    component VectorFields: RowLayout {
        id: fields
        required property vector3d vector
        property real minimum: -1000000000
        signal edited(vector3d value)

        Repeater {
            model: ["X", "Y", "Z"]

            ColumnLayout {
                required property int index
                required property string modelData
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Label { text: modelData }
                STDoubleSpinBox {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredWidth: 70
                    from: fields.minimum
                    to: 1000000000
                    decimals: 3
                    value: index === 0 ? fields.vector.x :
                           index === 1 ? fields.vector.y : fields.vector.z
                    onValueModified: {
                        const p = fields.vector
                        fields.edited(Qt.vector3d(index === 0 ? value : p.x,
                                                 index === 1 ? value : p.y,
                                                 index === 2 ? value : p.z))
                    }
                }
            }
        }
    }

    ColumnLayout {
        id: body
        width: root.availableWidth

        Label {
            Layout.fillWidth: true
            Layout.margins: 10
            visible: !root.volume.has_results
            text: qsTr("Run a simulation to create a ray volume.")
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: root.volume.has_results
            enabled: root.volume.has_results

            InlineDocumentation {
                key: "analyze.flux.volume"
                Layout.fillWidth: true
            }

            STFormPanel {
                title: qsTr("Generate")
                collapsible: true

                STFormRow {
                    label: qsTr("Grid Resolution (Longest Axis)")
                    STSpinBox {
                        Layout.fillWidth: true
                        from: 8
                        to: 256
                        stepSize: 16
                        enabled: !root.volume.busy
                        value: root.volume.resolution
                        onValueModified: root.volume.resolution = value
                    }
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    opacity: 0.8
                    text: qsTr("Grid estimate %1 · up to %2")
                        .arg(root.memoryText(root.volume.grid_estimate.bytes ?? 0))
                        .arg(root.memoryText(root.volume.grid_estimate.max_bytes ?? 0))
                    ToolTip.visible: estimate_hover.hovered
                    ToolTip.text: qsTr("Estimated for the clipping region. The raster fits the retained rays, so actual dimensions may vary. Isosurface meshes use additional memory.")
                    HoverHandler { id: estimate_hover }
                }

                STFormRow {
                    label: qsTr("Isovalues (0–1)")

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        enabled: root.canEditLevels

                        Repeater {
                            model: root.volume.isovalues

                            RowLayout {
                                id: row
                                required property int index
                                required property real modelData
                                Layout.fillWidth: true

                                Rectangle {
                                    Layout.preferredWidth: 20
                                    Layout.preferredHeight: 20
                                    radius: 3
                                    color: AppData.color_maps.color_for(root.volume.color_map_id, row.modelData)
                                    opacity: {
                                        const last = root.volume.isovalues.length - 1
                                        if (row.index === last || root.volume.surface_mode === 0)
                                            return 1
                                        const outer = root.volume.outer_opacity
                                        if (root.volume.surface_mode === 2)
                                            return outer + (1 - outer) * row.index / last
                                        return outer
                                    }
                                }

                                STDoubleSpinBox {
                                    id: level_spin
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    from: 0.001
                                    to: 0.999
                                    decimals: 3
                                    stepSize: 0.01
                                    value: row.modelData
                                    Accessible.name: qsTr("Isovalue %1").arg(row.index + 1)
                                    onValueModified: {
                                        if (!root.volume.edit_isovalue(row.index, value))
                                            value = Qt.binding(() => row.modelData)
                                    }
                                }

                                STIconButton {
                                    icon: "\uf00d"
                                    toolTip: qsTr("Remove Isovalue")
                                    enabled: root.volume.isovalues.length > 1
                                    opacity: enabled ? 1 : 0.4
                                    onClicked: root.volume.remove_isovalue(row.index)
                                }
                            }
                        }

                        STButton {
                            Layout.fillWidth: true
                            text: qsTr("Add Isovalue")
                            enabled: root.volume.isovalues.length < 12
                            onClicked: root.volume.add_isovalue()
                        }
                    }
                }
                STButton {
                    Layout.fillWidth: true
                    text: qsTr("Generate Ray Volume")
                    enabled: !root.volume.busy && root.filterReady
                    onClicked: {
                        if (root.picking) App.view.mouse_mode = ViewModule.Camera
                        root.volume.generate()
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    visible: root.volume.busy
                    from: 0
                    to: 100
                    value: root.volume.progress
                }
                Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    wrapMode: Text.Wrap
                    text: root.volume.status
                }
                STButton {
                    Layout.fillWidth: true
                    visible: root.volume.busy
                    text: qsTr("Cancel")
                    onClicked: root.volume.cancel()
                }
            }

            STFormPanel {
                title: qsTr("Clipping Region")
                collapsible: true
                collapsed: true
                enabled: !root.volume.busy

                STFormRow {
                    label: qsTr("Shape")
                    STComboBox {
                        Layout.fillWidth: true
                        model: [qsTr("Box"), qsTr("Sphere")]
                        currentIndex: root.volume.clip_shape
                        onActivated: root.volume.clip_shape = currentIndex
                    }
                }

                STFormRow {
                    label: qsTr("Center (m)")
                    VectorFields {
                        Layout.fillWidth: true
                        vector: root.volume.clip_center
                        onEdited: value => root.volume.clip_center = value
                    }
                }

                STFormRow {
                    label: qsTr("Box Size (m)")
                    visible: root.volume.clip_shape === 0
                    VectorFields {
                        Layout.fillWidth: true
                        minimum: 0.001
                        vector: root.volume.clip_size
                        onEdited: value => root.volume.clip_size = value
                    }
                }

                STFormRow {
                    label: qsTr("Radius (m)")
                    visible: root.volume.clip_shape === 1
                    STDoubleSpinBox {
                        Layout.fillWidth: true
                        from: 0.001
                        to: 1000000000
                        decimals: 3
                        value: root.volume.clip_radius
                        onValueModified: root.volume.clip_radius = value
                    }
                }

                STButton {
                    Layout.fillWidth: true
                    text: qsTr("Fit to Scene")
                    onClicked: root.volume.fit_clip()
                }

                STSwitch {
                    text: qsTr("Show Clipping Region")
                    checked: root.volume.show_clip
                    onToggled: root.volume.show_clip = checked
                }
            }

            STFormPanel {
                title: qsTr("Ray Contributions")
                collapsible: true
                collapsed: true
                enabled: !root.volume.busy

                STComboBox {
                    Layout.fillWidth: true
                    model: [qsTr("All"), qsTr("Coming Immediately From"), qsTr("Coming From")]
                    currentIndex: root.volume.contribution_mode
                    onActivated: root.volume.contribution_mode = currentIndex
                }

                STSearchField {
                    id: filter_search
                    Layout.fillWidth: true
                    visible: root.volume.contribution_mode !== FluxContribution.All
                }

                STButton {
                    Layout.fillWidth: true
                    visible: root.volume.contribution_mode !== FluxContribution.All
                    text: root.picking ? qsTr("Finish Picking") : qsTr("Pick from Viewport")
                    enabled: root.canPick
                    onClicked: App.view.mouse_mode = root.picking ? ViewModule.Camera : ViewModule.SelectRayVolumeUpstreamElement
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 140
                    visible: root.volume.contribution_mode !== FluxContribution.All
                    clip: true
                    model: EntityListFilter {
                        sourceModel: root.visible ? AppData.flux.entity_model : null
                        name_filter: filter_search.text
                    }
                    ScrollBar.vertical: STScrollBar {}
                    delegate: CheckDelegate {
                        required property string name
                        required property db_entity entity
                        width: ListView.view.width
                        text: name
                        checked: root.volume.upstream_elements.some(selected => selected === entity)
                        onToggled: root.volume.set_upstream_selected(entity, checked)
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: !root.filterReady
                    text: qsTr("Select upstream elements.")
                }

                STSwitch {
                    text: qsTr("Include Transmitted Rays")
                    checked: root.volume.include_transmitted
                    onToggled: root.volume.include_transmitted = checked
                }
                STSwitch {
                    text: qsTr("Extend Escaping Rays")
                    checked: root.volume.extend_escaping
                    onToggled: root.volume.extend_escaping = checked
                }
                STButton {
                    Layout.fillWidth: true
                    text: qsTr("Reset Filters")
                    onClicked: { filter_search.text = ""; root.volume.reset_filters() }
                }
            }

            STFormPanel {
                title: qsTr("Created Volumes")
                collapsible: true
                ListView {
                    id: created
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(48, Math.min(count * 38, 180))
                    enabled: !root.volume.busy
                    clip: true
                    model: root.volume.volumes
                    ScrollBar.vertical: STScrollBar {}
                    delegate: STItemDelegate {
                        required property var modelData
                        width: created.width
                        text: modelData.name
                        highlighted: modelData.id === root.volume.selected_id
                        onClicked: root.volume.select_volume(modelData.id)
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: created.count === 0
                        text: qsTr("No generated volumes")
                    }
                }
                STButton {
                    Layout.fillWidth: true
                    text: qsTr("Delete Selected Volume")
                    enabled: !root.volume.busy && root.volume.selected_id.length > 0
                    onClicked: root.volume.delete_volume(root.volume.selected_id)
                }
                Label {
                    Layout.fillWidth: true
                    visible: root.volume.selected_id.length > 0
                    wrapMode: Text.Wrap
                    text: qsTr("%1 retained segments · voxel size %2 m")
                          .arg(root.volume.selected_info.segments ?? 0)
                          .arg(Number(root.volume.selected_info.voxel_size ?? 0).toPrecision(4))
                }

            }

            STFormPanel {
                title: qsTr("Appearance")
                collapsible: true

                STFormRow {
                    label: qsTr("Color Map")
                    STColorMapCombo {
                        Layout.fillWidth: true
                        currentValue: root.volume.color_map_id
                        onActivated: root.volume.color_map_id = currentValue
                    }
                }
                STFormRow {
                    label: qsTr("Lighting")
                    STComboBox {
                        Layout.fillWidth: true
                        model: [qsTr("Unlit"), qsTr("Highest Surface Lit"), qsTr("All Surfaces Lit")]
                        currentIndex: root.volume.lighting_mode
                        onActivated: root.volume.lighting_mode = currentIndex
                    }
                }
                STFormRow {
                    label: qsTr("Surface Mode")
                    STComboBox {
                        Layout.fillWidth: true
                        model: [
                            qsTr("Opaque Shells"),
                            qsTr("Translucent Shells"),
                            qsTr("Fading Front Faces")
                        ]
                        currentIndex: root.volume.surface_mode
                        onActivated: root.volume.surface_mode = currentIndex
                        ToolTip.visible: hovered
                        ToolTip.text: root.volume.surface_mode === 0
                            ? qsTr("Opaque surfaces; show the back faces of the lower isosurfaces.")
                            : root.volume.surface_mode === 1
                              ? qsTr("Translucent lower isosurfaces showing their back faces.")
                              : qsTr("Show front faces of all isosurfaces, fading the lower surfaces toward the outer opacity.")
                    }
                }
                STSwitch {
                    text: qsTr("Show Isosurfaces")
                    checked: root.volume.show_surfaces
                    onToggled: root.volume.show_surfaces = checked
                }
                STSwitch {
                    text: qsTr("Show Scene Geometry")
                    checked: root.volume.show_scene
                    onToggled: root.volume.show_scene = checked
                }
                STFormRow {
                    label: qsTr("Outer Surface Opacity")
                    visible: root.volume.surface_mode !== 0
                    Slider {
                        Layout.fillWidth: true
                        from: 0.05
                        to: 0.8
                        value: root.volume.outer_opacity
                        onMoved: root.volume.outer_opacity = value
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Normalized ray path density")
                    opacity: 0.7
                    wrapMode: Text.Wrap
                }
            }
        }
    }
}
