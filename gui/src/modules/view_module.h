#pragma once

#include "support/qt_helpers.h"
#include <QColor>
#include <QObject>
#include <QQmlEngine>

namespace SolTrace::GUI::App {

/// Width and visibility state for a side panel.
class SplitPanelData : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit SplitPanelData(QObject* parent = nullptr);

    Q_WRITABLE_PROPERTY(int, width, 550)

    Q_WRITABLE_PROPERTY(bool, visible, false)

    // Q_WRITABLE_PROPERTY(bool, tags, false)
    // Idea: show walkthrough tags just for this section

public slots:
    /// Mark the panel visible.
    void show();

    /// Mark the panel hidden.
    void hide();
};

/// User-configurable state for the 3D simulation viewport.
class SimulationViewState : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double grid_spacing READ grid_spacing WRITE set_grid_spacing
                   NOTIFY grid_spacing_changed)

public:
    enum class Camera { WASD = 0, Orbital = 1 };

    enum class Perspective { Normal = 0, Orthographic = 1 };

    enum class SkyType { Day, Blueprint, Adaptive, Realistic };
    enum class RealisticSkyType { Clear, PartlyCloudy, LowSun };
    enum class BlueprintPreset { ClassicBlue, Dark, Paper };

    explicit SimulationViewState(QObject* parent = nullptr)
        : QObject(parent) { }

    Q_ENUM(Camera)
    Q_ENUM(Perspective)
    Q_ENUM(SkyType)
    Q_ENUM(RealisticSkyType)
    Q_ENUM(BlueprintPreset)

    Q_WRITABLE_PROPERTY(Camera, camera, Camera::Orbital)
    Q_WRITABLE_PROPERTY(Perspective, perspective, Perspective::Normal)

    Q_WRITABLE_PROPERTY(bool, sun_viz, true)
    Q_WRITABLE_PROPERTY(SkyType, sky, SkyType::Adaptive)
    Q_WRITABLE_PROPERTY(RealisticSkyType,
                        realistic_sky,
                        RealisticSkyType::Clear)
    Q_WRITABLE_PROPERTY(BlueprintPreset,
                        blueprint_preset,
                        BlueprintPreset::ClassicBlue)

    Q_WRITABLE_PROPERTY(double, sun_viz_scale, 50)
    Q_WRITABLE_PROPERTY(QColor, sun_color, "yellow")
    Q_WRITABLE_PROPERTY(QColor, geometry_color, "white")
    Q_WRITABLE_PROPERTY(bool, show_grid, true)
    Q_WRITABLE_PROPERTY(double, geometry_thickness, 0.05)
    Q_WRITABLE_PROPERTY(unsigned, geometry_subdivision_scale, 2)

    Q_WRITABLE_PROPERTY(int, fps_walk_speed, 10)

    double grid_spacing() const { return m_grid_spacing; }
    void set_grid_spacing(double spacing);

Q_SIGNALS:
    void grid_spacing_changed();

private:
    double m_grid_spacing = 1.0;
};

/// Top-level QML-facing state machine for panels, workflow sections, and view
/// modes.
class ViewModule : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit ViewModule(QObject* parent = nullptr);

    enum WorkflowPhase { Start, Load, Configure, Simulate, Analyze };

    enum MouseMode {
        Camera                 = 0,
        SelectElement          = 1,
        SelectMaterial         = 2,
        SelectGeometry         = 3,
        EditElement            = 4,
        PickRay                = 5,
        SelectRayFilterElement = 6,
        EditPosition           = 7,
        SelectFluxUpstreamElement = 8,
        SelectRayVolumeUpstreamElement = 9
    };

    Q_ENUM(MouseMode)
    Q_ENUM(WorkflowPhase)

    // Panel Data
    QOBJECT_READONLY_PROPERTY(SplitPanelData, left_panel)
    QOBJECT_READONLY_PROPERTY(SplitPanelData, right_panel)

    // Left Panel Section State
    Q_WRITABLE_PROPERTY(WorkflowPhase, workflow_phase, Load)
    Q_WRITABLE_PROPERTY(int, configure_section, 0)
    Q_WRITABLE_PROPERTY(int, simulate_section, 0)
    Q_WRITABLE_PROPERTY(int, analyze_section, 0)

    Q_WRITABLE_PROPERTY(int, sun_section, 0)
    Q_WRITABLE_PROPERTY(int, info_section, 0)
    Q_WRITABLE_PROPERTY(int, settings_section, 0)

    // Right Panel Section State
    Q_WRITABLE_PROPERTY(int, right_panel_section, 0)

    // Editor State
    Q_WRITABLE_PROPERTY(bool, editing_material, false)
    Q_WRITABLE_PROPERTY(bool, editing_geometry, false)
    Q_WRITABLE_PROPERTY(bool, editing_layout, false)
    Q_WRITABLE_PROPERTY(bool, editing_appearance, false)

    // Simulation State
    Q_WRITABLE_PROPERTY(bool, simulation_content_view, false)
    Q_WRITABLE_PROPERTY(bool, show_intersections, true)
    Q_WRITABLE_PROPERTY(double, intersection_opacity, 1.0)
    Q_WRITABLE_PROPERTY(QColor, ray_color, "white")
    Q_WRITABLE_PROPERTY(QString, ray_color_map, "classic")
    Q_WRITABLE_PROPERTY(int, point_size, 1)
    Q_WRITABLE_PROPERTY(MouseMode, mouse_mode, MouseMode::Camera)

    // Viewport State
    QOBJECT_READONLY_PROPERTY(SimulationViewState, sim)

public slots:
    /// Adjust split-panel widths and visibility to fit the available window
    /// width.
    void fit_panels(int  available_width,
                    bool expanding_right_panel = false,
                    bool resizing_window       = false,
                    int  margin                = 30);

    /// Open the left workflow panel and refit available width.
    void open_left_panel(int available_width);

    /// Close the left workflow panel.
    void close_left_panel();

    /// Toggle the left workflow panel.
    void toggle_left_panel(int available_width);

    /// Open the right details panel and refit available width.
    void open_right_panel(int availalbe_width);

    /// Close the right details panel.
    void close_right_panel();

    /// Toggle the right details panel.
    void toggle_right_panel(int available_width);
};

} // namespace SolTrace::GUI::App
