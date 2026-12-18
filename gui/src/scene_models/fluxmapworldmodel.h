#pragma once

#include <QMutex>
#include <QObject>
#include <QQuaternion>
#include <QQuick3DTextureData>
#include <QQuickImageProvider>
#include <QVariantMap>

#include <unordered_set>

#include "analysis/flux/flux_map.h"
#include "data/database.h"
#include "data/simulationresult.h"
#include "editing/geometryeditor.h"
#include "scene_models/entity_name_model.h"

namespace SolTrace::GUI::Analysis {
class FluxMapComputer;
}

namespace SolTrace::GUI::Data {

class FluxMapProvider;

QString flux_map_image_key(SimulationResult const& result, quint64 map_id);

/// Quick3D texture data backed by a generated flux-map image.
class FluxTextureData : public QQuick3DTextureData {
    Q_OBJECT

public:
    explicit FluxTextureData(QQuick3DObject* parent = nullptr);

    /// Replace texture contents with image data.
    void set_image(QImage const& image);
};

// ============================================================================

/// One pending flux-map computation exposed to QML.
struct FluxMappedPendingItem {
    quint64 map_id = 0;
    int    progress = 0;

    RECORD_META(FluxMappedPendingItem,
                SM_EXPOSE_RO(map_id),
                SM_EXPOSE_RO(progress));
};

/// Tracks in-progress surface flux-map computations for one result set.
///
/// Also owns the FluxMapComputer and creates the image provider used by QML.
class PendingFluxMapModel
    : public Support::StructModelAdapter<FluxMappedPendingItem> {
    Q_OBJECT
    QPointer<Database const>                           m_host;
    SolTrace::GUI::Data::SimulationResultPtr           m_results;
    QPointer<SolTrace::GUI::Analysis::FluxMapComputer> m_compute;
    std::unordered_set<quint64> m_active_requests;
    quint64 m_last_map_id = 0;
    QHash<quint64, QString> m_failures;

    bool is_current(SolTrace::GUI::Analysis::FluxMapRequestId const&) const;

private slots:
    void on_changed();

    void on_ready(SolTrace::GUI::Analysis::FluxMapRequestId,
                  SolTrace::GUI::Analysis::BakedFluxMapPtr);
    void on_failed(SolTrace::GUI::Analysis::FluxMapRequestId, QString);
    void on_progress(SolTrace::GUI::Analysis::FluxMapRequestId, int);

public:
    // TODO: Make sure we have bins counts and bin areas to export
    // power per ray

    Q_WRITABLE_PROPERTY(int, mesh_resolution_multiply, 2);
    Q_WRITABLE_PROPERTY(QSize, image_resolution, (QSize { 1024, 1024 }));
    Q_WRITABLE_PROPERTY(int, smoothing_radius, 2);
    Q_WRITABLE_PROPERTY(QColor, mesh_line_color, "black");
    Q_WRITABLE_PROPERTY(bool, show_mesh_grid, false);
    Q_WRITABLE_PROPERTY(QString, color_map_id, "classic");
    Q_WRITABLE_PROPERTY(double, dni, 1000.0);
    Q_WRITABLE_PROPERTY(bool, include_direct_sun_rays, true);
    Q_WRITABLE_PROPERTY(bool, terminal_interactions_only, false);
    Q_WRITABLE_PROPERTY(SolTrace::GUI::Analysis::FluxContribution::Mode,
                        contribution_mode,
                        SolTrace::GUI::Analysis::FluxContribution::All);
    Q_READONLY_PROPERTY(QList<SolTrace::GUI::Data::Entity>, upstream_elements);

    explicit PendingFluxMapModel(QObject* parent = nullptr);
    virtual ~PendingFluxMapModel() = default;

    /// Reset computation state for a new simulation result.
    void reset(SolTrace::GUI::Data::SimulationResultPtr);

    /// Database associated with the current simulation result, if any.
    Database const* database() { return m_host; }

    /// Create a provider for flux map textures. This MUST be done at the start
    /// of the app, and before any databases!
    FluxMapProvider* make_new_provider();

    bool remove_map(quint64 map_id);
    quint64 start_generate(Entity, Analysis::FluxMapBakeOptions);
    QString failure(quint64 id) const { return m_failures.value(id); }

public slots:
    void set_upstream_selected(SolTrace::GUI::Data::Entity entity, bool selected);
    void reset_contribution_filters();

    /// Start generating a flux map for entity.
    bool start_generate_for(SolTrace::GUI::Data::Entity);

    void cancel_all();

signals:
    /// A new flux map is ready, for an entity, from a given database
    void ready(quint64 map_id,
               SolTrace::GUI::Data::Entity,
               SolTrace::GUI::Analysis::BakedFluxMapPtr,
               SolTrace::GUI::Data::Database const*,
               QString image_key);
    void failed(SolTrace::GUI::Data::Entity, QString);
    void removed(QString image_key);
    void map_count_changed(SolTrace::GUI::Data::Database const*);
    void cleared();

    void all_done();
};

// ============================================================================

/// One rendered flux map and its transform in the 3D result scene.
struct FluxMappedItem {
    Entity                                     flux_entity;
    quint64                                    map_id;
    std::shared_ptr<FluxTextureData>           flux_texture_data;
    QString                                    flux_image_path;
    QString                                    flux_point_image_path;
    QString                                    flux_color_map_id;
    QString                                    flux_color_map_source;
    QVector3D                                  flux_position;
    QQuaternion                                flux_rotation;
    std::shared_ptr<SurfaceGeometry>           flux_geometry;
    SolTrace::GUI::Analysis::BakedFluxMapStats flux_stats;

    RECORD_META(FluxMappedItem,
                SM_EXPOSE_RO(flux_entity),
                SM_EXPOSE_RO(flux_texture_data),
                SM_EXPOSE_RO(flux_image_path),
                SM_EXPOSE_RO(flux_point_image_path),
                SM_EXPOSE_RO(flux_color_map_id),
                SM_EXPOSE_RO(flux_color_map_source),
                SM_EXPOSE_RO(flux_position),
                SM_EXPOSE_RO(flux_rotation),
                SM_EXPOSE_RO(flux_geometry),
                SM_EXPOSE_RO(flux_stats));
};

/// Model of completed flux maps shown in the 3D result scene.
class FluxMapWorldModel : public Support::StructModelAdapter<FluxMappedItem> {
    Q_OBJECT

    double   m_surface_thickness = 0.05;
    unsigned m_subdivision_scale = 2;

    void apply_surface_options(
        std::shared_ptr<SurfaceGeometry> const& geometry) const;

public:
    // TODO: power per ray

    explicit FluxMapWorldModel(QObject* parent = nullptr);
    virtual ~FluxMapWorldModel() = default;

public slots:
    /// Compute current completed flux-map geometry bounds on demand.
    Q_INVOKABLE QVariantMap content_bounds() const;

    /// Update generated surface thickness on all completed flux maps.
    void set_surface_thickness(double thickness);

    /// Update generated surface subdivision on all completed flux maps.
    void set_subdivision_scale(unsigned scale);

    /// Clear all completed flux map rows.
    void on_reset();
    void remove_map(Entity);

    /// Add or replace the completed map for an entity.
    void show_map(quint64 map_id,
                  Entity,
                  SolTrace::GUI::Analysis::BakedFluxMapPtr,
                  Database const*,
                  QString image_key);
};

// ============================================================================

/// Image provider for QML image://fluxmap requests.
class FluxMapProvider : public QQuickImageProvider {
    Q_OBJECT

    QHash<QString, SolTrace::GUI::Analysis::BakedFluxMapPtr> m_store;
    QMutex                                                   m_lock;

public:
    FluxMapProvider();

    /// Return a generated flux-map image for id.
    QImage requestImage(QString const& id,
                        QSize*         size,
                        QSize const&   requestedSize) override;

public slots:
    /// Store a completed flux map under its generated image id.
    void on_ready(quint64 map_id,
                  Entity,
                  SolTrace::GUI::Analysis::BakedFluxMapPtr,
                  Database const*,
                  QString image_key);

    /// Remove all stored images.
    void clear();
    void remove_map(QString const& image_key);
};

// =============================================================================

struct ComputedFluxMapItem {
    Entity entity;
    QString name;
    quint64 map_id;
    QString map_name;

    RECORD_META(ComputedFluxMapItem,
                SM_EXPOSE_RO(entity),
                SM_EXPOSE_RO(name),
                SM_EXPOSE_RO(map_id),
                SM_EXPOSE_RO(map_name));
};

/// Model listing the individual computed flux maps for the selected result.
class AllComputedMapsModel
    : public Support::StructModelAdapter<ComputedFluxMapItem> {
    Q_OBJECT

    SolTrace::GUI::Data::SimulationResultPtr m_results;
    QPointer<Database>                       m_host;

    std::unordered_map<quint64, int> m_reverse;

    QVector<ComputedFluxMapItem> rebuild_lists();

private slots:
    void recompute();
    void ident_changed(entt::entity);

public:
    explicit AllComputedMapsModel(QObject* parent = nullptr);
    ~AllComputedMapsModel() override = default;

    /// Observe a result and rebuild the computed-map list from its map store.
    void reset(SolTrace::GUI::Data::SimulationResultPtr results);

    /// Refresh after the authoritative result store changes.
    void map_count_changed(SolTrace::GUI::Data::Database const*);

    QString name_of_map(quint64 map_id) const;

public slots:
    /// Rename a computed map. An empty name restores the generated label.
    bool rename_map(quint64 map_id, QString const& name);

    /// Return the row for a computed flux map, or -1 if absent.
    int index_of(quint64 map_id) const;

    /// Return the computed flux map ID at row, or zero if absent.
    quint64 map_id_at(int index) const;
};


} // namespace SolTrace::GUI::Data
