#pragma once

#include "data/simulationresult.h"
#include "scene_models/mesh_qml_bridge.h"
#include "support/asynctask.h"
#include "support/notification.h"
#include "support/qt_helpers.h"

#include <QMap>
#include <QVariantList>
#include <QVariantMap>

namespace SolTrace::GUI::App {

class SimulationModule;

/// Manages explicitly requested, result-owned volume and isosurface artifacts.
class RayVolumeModule : public QObject {
    Q_OBJECT

    QPointer<SimulationModule>                      m_simulation;
    Data::SimulationResultPtr                       m_result;
    QPointer<Support::AsyncTaskBase>                m_task;
    QUuid                                           m_request;
    quint64                                         m_pending_id = 0;
    quint64                                         m_next_id    = 0;
    QMap<double, Data::QMLMesh*>                    m_meshes;
    std::shared_ptr<const Analysis::RayVolumeField> m_displayed_field;

    Q_READONLY_PROPERTY(bool, has_results)
    Q_READONLY_PROPERTY(bool, busy)
    Q_READONLY_PROPERTY(bool, remeshing)
    Q_READONLY_PROPERTY(bool, canceling)
    Q_READONLY_PROPERTY(QVariantMap, grid_estimate)
    Q_READONLY_PROPERTY(QList<double>, isovalues)
    Q_READONLY_PROPERTY(int, progress)
    Q_READONLY_PROPERTY(QString, status)
    Q_READONLY_PROPERTY(QString, selected_id)
    Q_READONLY_PROPERTY(QVariantList, volumes)
    Q_READONLY_PROPERTY(QVariantList, surfaces)
    Q_READONLY_PROPERTY(QVariantMap, selected_info)
    QOBJECT_READONLY_PROPERTY(QQuick3DGeometry, clip_geometry)
    Q_READONLY_PROPERTY(QVector3D, grid_cell_center)
    Q_READONLY_PROPERTY(double, grid_cell_size)

    Q_WRITABLE_PROPERTY(int, resolution, 128)
    Q_WRITABLE_PROPERTY(int, clip_shape, 0)
    Q_WRITABLE_PROPERTY(QVector3D, clip_center, { })
    Q_WRITABLE_PROPERTY(QVector3D, clip_size, (QVector3D(2, 2, 2)))
    Q_WRITABLE_PROPERTY(double, clip_radius, 1.0)
    Q_WRITABLE_PROPERTY(bool, show_clip, true)
    Q_WRITABLE_PROPERTY(bool, show_surfaces, true)
    Q_WRITABLE_PROPERTY(bool, show_scene, true)
    Q_WRITABLE_PROPERTY(double, outer_opacity, 0.22)
    Q_WRITABLE_PROPERTY(QString, color_map_id, QStringLiteral("classic"))
    Q_WRITABLE_PROPERTY(int, lighting_mode, 1)
    Q_WRITABLE_PROPERTY(int, surface_mode, 1)
    Q_WRITABLE_PROPERTY(bool, include_transmitted, true)
    Q_WRITABLE_PROPERTY(bool, extend_escaping, true)
    Q_WRITABLE_PROPERTY(SolTrace::GUI::Analysis::FluxContribution::Mode,
                        contribution_mode,
                        Analysis::FluxContribution::All)
    Q_READONLY_PROPERTY(QList<SolTrace::GUI::Data::Entity>, upstream_elements)
public:
    explicit RayVolumeModule(SimulationModule*, QObject* parent = nullptr);

public slots:
    void        set_results(Data::SimulationResultPtr results);
    void        fit_clip();
    void        set_upstream_selected(Data::Entity entity, bool selected);
    void        reset_filters();
    void        generate();
    void        add_isovalue();
    bool        edit_isovalue(int index, double value);
    void        remove_isovalue(int index);
    void        select_volume(QString id);
    void        delete_volume(QString id);
    void        cancel();
    QVariantMap content_bounds() const;

signals:
    void notify(Support::ANotification);

private:
    Analysis::RayVolumeSettings settings() const;
    Analysis::RayVolumePtr      selected_volume() const;
    void                        regenerate_surfaces();
    void                        update_grid_estimate();
    void                        launch(Analysis::RayVolumeSettings,
                                       quint64                id,
                                       Analysis::RayVolumePtr previous = { });
    void ready(QUuid request, Analysis::RayVolumePtr volume);
    void failed(QUuid request, QString reason);
    void refresh_volumes();
    void refresh_surfaces();
    void load_settings(Analysis::RayVolume const&);
    void update_clip_geometry();
};

} // namespace SolTrace::GUI::App
