import QtQuick
import QtQuick3D
import QtQuick3D.Helpers
import QtQuick3D.AssetUtils
import QtQuick.Controls.Material

import SolTrace


Node {
    id: world_node
    rotation: Quaternion.fromEulerAngles(-90, 0, 0)

    required property size viewportSize
    required property color geometryColor
    readonly property real elevation: sunVisualization.elevation
    readonly property bool blueprintMode: App.view.sim.sky === SimulationViewState.Blueprint
    readonly property var rayGeometry: AppData.intersections.ray_geometry
    readonly property bool volumeMode: App.view.workflow_phase === ViewModule.Analyze &&
                                       App.view.analyze_section === 3
    readonly property bool pointMode: rayGeometry.isect_mode === RayGeometry.Point
    readonly property bool useRayColorMap: rayGeometry.texture_mode !== RayGeometry.SolidColor

    function applyPerformanceSettings() {
        AppData.simulation.world_geometry_model.set_surface_thickness(
                    App.view.sim.geometry_thickness)
        AppData.simulation.world_geometry_model.set_subdivision_scale(
                    App.view.sim.geometry_subdivision_scale)
        AppData.simulation.world_geometry_model.set_default_color(
                    geometryColor)
        AppData.flux.flux_map_world_model.set_surface_thickness(
                    App.view.sim.geometry_thickness)
        AppData.flux.flux_map_world_model.set_subdivision_scale(
                    App.view.sim.geometry_subdivision_scale)
    }

    Component.onCompleted: applyPerformanceSettings()
    onGeometryColorChanged: AppData.simulation.world_geometry_model.set_default_color(geometryColor)

    SunVisualizationNode {
        id: sunVisualization
        sourcePosition: App.simulation.result_sun_position
        isPointSource: App.simulation.result_sun_is_point_source
    }

    Repeater3D {
        visible: {
            if (App.view.workflow_phase !== ViewModule.Analyze)
                return true

            switch (App.view.analyze_section) {
            case 1:
                return AppData.intersections.show_geometry
            case 2:
                return App.view.mouse_mode === ViewModule.SelectFluxUpstreamElement
                        || flux_repeater.count === 0
                        || AppData.flux.show_other_geometry
            case 3:
                return App.view.mouse_mode === ViewModule.SelectRayVolumeUpstreamElement || AppData.ray_volume.show_scene
            default:
                return true
            }
        }
        model: AppData.simulation.world_geometry_model

        delegate: Model {
            id: geometry_model

            required property var group_instances
            required property var group_geometry
            property bool is_focused: false

            instancing: group_instances
            geometry: group_geometry
            pickable: true

            materials: [
                PrincipledMaterial {
                    metalness: world_node.blueprintMode ? 0 : 1
                    roughness: world_node.blueprintMode ? 1 : 0
                    baseColor: "white"

                    lighting: world_node.blueprintMode ? PrincipledMaterial.NoLighting : PrincipledMaterial.FragmentLighting
                }
            ]
        }
    }

    Connections {
        target: App.view.sim
        function onGeometry_thickness_changed() {
            world_node.applyPerformanceSettings()
        }
        function onGeometry_subdivision_scale_changed() {
            world_node.applyPerformanceSettings()
        }
    }

    Model {
        visible: !world_node.volumeMode && AppData.view.show_intersections && !world_node.pointMode
        opacity: AppData.view.intersection_opacity
        geometry: world_node.rayGeometry

        materials : [
            PrincipledMaterial {
                metalness: 0
                roughness: 1
                lighting: PrincipledMaterial.NoLighting
                baseColor: world_node.useRayColorMap
                           ? "white"
                           : AppData.view.ray_color
                baseColorMap: world_node.useRayColorMap ? rayColorMap : null
            }
        ]
    }

    Texture {
        id: rayColorMap
        source: AppData.color_maps.source_for(App.view.ray_color_map)
    }

    Model {
        visible: !world_node.volumeMode && AppData.view.show_intersections && world_node.pointMode
                 && AppData.view.intersection_opacity > 0
        geometry: world_node.rayGeometry.marker_geometry
        instancing: world_node.rayGeometry.marker_instances
        castsShadows: false
        castsReflections: false

        materials: CustomMaterial {
            shadingMode: CustomMaterial.Unshaded
            vertexShader: "qrc:/assets/shaders/ray-marker.vert"
            fragmentShader: "qrc:/assets/shaders/ray-marker.frag"

            property vector2d viewportPixels: Qt.vector2d(world_node.viewportSize.width,
                                                         world_node.viewportSize.height)
            property real markerSize: AppData.view.point_size
            property real markerOpacity: AppData.view.intersection_opacity
            property color markerColor: AppData.view.ray_color
            property bool useColorMap: world_node.useRayColorMap
            property TextureInput colorMap: TextureInput { texture: rayColorMap }

            readonly property bool translucent: markerOpacity < 1
                                                 || (!useColorMap && markerColor.a < 1)
            sourceBlend: translucent ? CustomMaterial.SrcAlpha : CustomMaterial.NoBlend
            destinationBlend: translucent ? CustomMaterial.OneMinusSrcAlpha : CustomMaterial.NoBlend
        }
    }

    Repeater3D {
        id: flux_repeater
        visible: !world_node.volumeMode
        model: AppData.flux.flux_map_world_model

        delegate: Model {
            objectName: "flux_map_geometry"

            required property var flux_entity
            required property var flux_position
            required property var flux_rotation
            required property var flux_geometry
            required property var flux_texture_data
            required property string flux_image_path

            geometry: flux_geometry
            pickable: true
            //source: "#Cube"

            position: flux_position
            rotation: flux_rotation

            materials: [
                PrincipledMaterial {
                    metalness: 1
                    roughness: 0
                    baseColor: "white"

                    lighting: PrincipledMaterial.NoLighting

                    cullMode: PrincipledMaterial.NoCulling
                    baseColorMap: Texture {
                        textureData: flux_texture_data
                    }
                }
            ]
        }
    }

    Model {
        visible: world_node.volumeMode && AppData.ray_volume.has_results && AppData.ray_volume.show_clip
        geometry: AppData.ray_volume.clip_geometry
        castsShadows: false
        receivesShadows: false
        materials: PrincipledMaterial {
            baseColor: "#8bb8de"
            lighting: PrincipledMaterial.NoLighting
            cullMode: PrincipledMaterial.NoCulling
        }
    }

    Model {
        objectName: "volume_grid_cell"
        visible: world_node.volumeMode && AppData.ray_volume.has_results &&
                 AppData.ray_volume.show_clip && AppData.ray_volume.grid_cell_size > 0
        source: "#Cube"
        position: AppData.ray_volume.grid_cell_center
        readonly property real cellScale: AppData.ray_volume.grid_cell_size / 100
        scale: Qt.vector3d(cellScale, cellScale, cellScale)
        castsShadows: false
        receivesShadows: false
        materials: PrincipledMaterial {
            baseColor: "#8bb8de"
            roughness: 1
            metalness: 0
        }
    }

    Texture {
        id: volumeColorMap
        source: AppData.color_maps.source_for(AppData.ray_volume.color_map_id)
    }

    Repeater3D {
        visible: world_node.volumeMode && AppData.ray_volume.show_surfaces
        model: AppData.ray_volume.surfaces
        delegate: Model {
            id: surface_model
            required property var modelData
            readonly property int surfaceMode: AppData.ray_volume.surface_mode
            readonly property real outerOpacity: AppData.ray_volume.outer_opacity
            geometry: modelData.geometry
            opacity: {
                if (modelData.opaque || surfaceMode === 0)
                    return 1.0
                if (surfaceMode === 2)
                    return outerOpacity + (1.0 - outerOpacity) * modelData.opacity_fraction
                return outerOpacity
            }
            castsShadows: false
            receivesShadows: false
            materials: PrincipledMaterial {
                baseColor: "white"
                baseColorMap: volumeColorMap
                roughness: 1
                metalness: 0
                lighting: AppData.ray_volume.lighting_mode === 2 ||
                    (AppData.ray_volume.lighting_mode === 1 && modelData.opaque)
                    ? PrincipledMaterial.FragmentLighting : PrincipledMaterial.NoLighting
                cullMode: modelData.opaque || surface_model.surfaceMode === 2
                    ? PrincipledMaterial.BackFaceCulling : PrincipledMaterial.FrontFaceCulling
                depthDrawMode: surface_model.opacity === 1.0
                    ? PrincipledMaterial.OpaqueOnlyDepthDraw : PrincipledMaterial.NeverDepthDraw
            }
        }
    }
}
