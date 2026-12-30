#include "ray_volume_module.h"

#include "analysis/volume/volume_to_mesh.h"
#include "analysis/rays/ray_volume_raster.h"
#include "modules/simulation_module.h"

#include <QVariant>
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace SolTrace::GUI::App {
namespace {
glm::dvec3 to_glm(QVector3D value) {
    return { value.x(), value.y(), value.z() };
}
QVector3D to_qt(glm::dvec3 value) {
    return { static_cast<float>(value.x),
             static_cast<float>(value.y),
             static_cast<float>(value.z) };
}

QList<double> volume_levels(Analysis::RayVolume const& volume) {
    QList<double> values;
    for (auto const& surface : volume.surfaces)
        values.append(surface.level);
    return values;
}

} // namespace

RayVolumeModule::RayVolumeModule(SimulationModule* simulation, QObject* parent)
    : QObject(parent), m_simulation(simulation) {
    m_clip_geometry = new QQuick3DGeometry();
    m_clip_geometry->setParent(this);
    connect(this,
            &RayVolumeModule::clip_shape_changed,
            this,
            &RayVolumeModule::update_clip_geometry);
    connect(this,
            &RayVolumeModule::clip_center_changed,
            this,
            &RayVolumeModule::update_clip_geometry);
    connect(this,
            &RayVolumeModule::clip_size_changed,
            this,
            &RayVolumeModule::update_clip_geometry);
    connect(this,
            &RayVolumeModule::clip_radius_changed,
            this,
            &RayVolumeModule::update_clip_geometry);
    connect(this,
            &RayVolumeModule::resolution_changed,
            this,
            &RayVolumeModule::update_grid_estimate);
    connect(this,
            &RayVolumeModule::resolution_changed,
            this,
            &RayVolumeModule::update_clip_geometry);
    connect(this,
            &RayVolumeModule::clip_shape_changed,
            this,
            &RayVolumeModule::update_grid_estimate);
    connect(this,
            &RayVolumeModule::clip_size_changed,
            this,
            &RayVolumeModule::update_grid_estimate);
    connect(this,
            &RayVolumeModule::clip_radius_changed,
            this,
            &RayVolumeModule::update_grid_estimate);
    set_isovalues({ 0.10, 0.25, 0.50, 0.75, 0.90 });
    update_grid_estimate();
    update_clip_geometry();
}

void RayVolumeModule::set_results(Data::SimulationResultPtr results) {
    if (results == m_result) return;
    cancel();
    m_request = { };
    m_task    = nullptr;
    set_busy(false);
    set_remeshing(false);
    set_canceling(false);
    set_progress(0);
    set_status({ });
    m_result = std::move(results);
    set_has_results(bool(m_result));
    set_selected_id({ });
    reset_filters();
    if (m_result && !m_result->ray_volumes.empty()) {
        m_next_id = std::max(m_next_id, m_result->ray_volumes.rbegin()->first);
        select_volume(QString::number(m_result->ray_volumes.rbegin()->first));
    } else {
        fit_clip();
        refresh_surfaces();
    }
    refresh_volumes();
}

void RayVolumeModule::fit_clip() {
    if (!m_result) return;
    const auto bounds =
        m_simulation
            ? m_simulation->world_geometry_model()->content_bounds(true, true)
            : QVariantMap { };
    auto        minimum = bounds.value("valid").toBool()
                              ? bounds.value("min").value<QVector3D>()
                              : to_qt(m_result->bounds_min);
    auto        maximum = bounds.value("valid").toBool()
                              ? bounds.value("max").value<QVector3D>()
                              : to_qt(m_result->bounds_max);
    const auto  extent  = maximum - minimum;
    const float longest =
        std::max({ extent.x(), extent.y(), extent.z(), 1.0f });
    // Pad every dimension, including planar scenes.
    const float padding = longest * 0.2f;
    set_clip_center((maximum + minimum) * 0.5f);
    set_clip_size(QVector3D(std::max(0.0f, extent.x()) + padding,
                            std::max(0.0f, extent.y()) + padding,
                            std::max(0.0f, extent.z()) + padding));
    set_clip_radius(clip_size().length() * 0.5);
}

void RayVolumeModule::set_upstream_selected(Data::Entity entity,
                                            bool         selected) {
    if (!m_result || !m_result->database || !m_result->database->valid(entity))
        return;
    auto elements = upstream_elements();
    if (selected && !elements.contains(entity)) elements.append(entity);
    if (!selected) elements.removeAll(entity);
    set_upstream_elements(elements);
}

void RayVolumeModule::reset_filters() {
    set_contribution_mode(Analysis::FluxContribution::All);
    set_upstream_elements({ });
    set_include_transmitted(true);
    set_extend_escaping(true);
}

Analysis::RayVolumeSettings RayVolumeModule::settings() const {
    return {
        .clip = {
            .shape = clip_shape() == 1 ? Analysis::RayClipShape::Sphere : Analysis::RayClipShape::Box,
            .center = to_glm(clip_center()),
            .half_extent = 0.5 * to_glm(clip_size()),
            .radius = clip_radius(),
        },
        .resolution = static_cast<unsigned>(resolution()),
        .contribution_mode = contribution_mode(),
        .upstream_elements = upstream_elements(),
        .include_transmitted = include_transmitted(),
        .extend_escaping = extend_escaping(),
    };
}

Analysis::RayVolumePtr RayVolumeModule::selected_volume() const {
    if (!m_result) return { };
    const auto record = m_result->ray_volumes.find(selected_id().toULongLong());
    return record == m_result->ray_volumes.end() ? nullptr : record->second;
}

void RayVolumeModule::add_isovalue() {
    if ((busy() && !remeshing()) || canceling() || isovalues().size() >= 12)
        return;
    auto levels = isovalues();
    // Place the new contour midway through the largest gap.
    double start = 0.0, gap = 0.0, candidate = 0.5;
    for (double end : levels + QList<double> { 1.0 }) {
        if (end - start > gap) {
            gap       = end - start;
            candidate = (start + end) * 0.5;
        }
        start = end;
    }
    levels.append(std::round(candidate * 1000.0) / 1000.0);
    std::sort(levels.begin(), levels.end());
    set_isovalues(levels);
    regenerate_surfaces();
}

bool RayVolumeModule::edit_isovalue(int index, double value) {
    if ((busy() && !remeshing()) || canceling() || index < 0 ||
        index >= isovalues().size() || !(value > 0 && value < 1))
        return false;
    auto levels = isovalues();
    if (levels[index] == value) return true;
    if (levels.contains(value)) return false;
    levels[index] = value;
    std::sort(levels.begin(), levels.end());
    set_isovalues(levels);
    regenerate_surfaces();
    return true;
}

void RayVolumeModule::remove_isovalue(int index) {
    if ((busy() && !remeshing()) || canceling() || isovalues().size() <= 1 ||
        index < 0 || index >= isovalues().size())
        return;
    auto levels = isovalues();
    levels.removeAt(index);
    set_isovalues(levels);
    regenerate_surfaces();
}

void RayVolumeModule::update_grid_estimate() {
    const auto clip   = settings().clip;
    const auto extent = clip.shape == Analysis::RayClipShape::Sphere
                            ? glm::dvec3(2.0 * clip.radius)
                            : 2.0 * clip.half_extent;
    const auto dims =
        Analysis::ray_volume_grid_dimensions(extent, resolution());
    const auto cube =
        Analysis::ray_volume_grid_dimensions(glm::dvec3(1.0), resolution());
    const auto bytes = [](glm::ivec3 n) {
        return static_cast<quint64>(n.x) * n.y * n.z * sizeof(float);
    };
    set_grid_estimate({ { "bytes", QVariant::fromValue(bytes(dims)) },
                        { "max_bytes", QVariant::fromValue(bytes(cube)) },
                        { "x", dims.x },
                        { "y", dims.y },
                        { "z", dims.z } });
}

void RayVolumeModule::generate() {
    if (!m_result || busy()) return;
    launch(settings(), ++m_next_id);
}

void RayVolumeModule::regenerate_surfaces() {
    auto volume = selected_volume();
    if (!volume || busy() || volume_levels(*volume) == isovalues()) return;
    launch(volume->settings, selected_id().toULongLong(), volume);
}

void RayVolumeModule::launch(Analysis::RayVolumeSettings config,
                             quint64                     id,
                             Analysis::RayVolumePtr      previous) {
    const auto levels = isovalues();
    m_request         = QUuid::createUuid();
    m_pending_id      = id;
    set_canceling(false);
    set_remeshing(bool(previous));
    set_busy(true);
    set_progress(0);
    set_status(tr("Starting"));
    m_task = Support::launch_async_task<Analysis::RayVolumePtr, QString>(
        m_request,
        this,
        &RayVolumeModule::ready,
        &RayVolumeModule::failed,
        Analysis::generate_ray_volume,
        std::move(config),
        levels,
        m_result,
        std::move(previous));
    connect(m_task,
            &Support::AsyncTaskBase::progress,
            this,
            [this, request = m_request](int value) {
                if (m_request == request) set_progress(value);
            });
    connect(m_task,
            &Support::AsyncTaskBase::progress_status,
            this,
            [this, request = m_request](QString text) {
                if (m_request == request) set_status(text);
            });
}

void RayVolumeModule::cancel() {
    if (m_task) {
        set_canceling(true);
        m_task->cancel();
        set_status(tr("Canceling"));
    }
}

void RayVolumeModule::ready(QUuid request, Analysis::RayVolumePtr volume) {
    if (request != m_request || !m_result) return;
    if (canceling()) {
        failed(request, "Canceled");
        return;
    }
    const bool was_remeshing = remeshing();
    m_task                   = nullptr;
    m_request                = { };
    if (was_remeshing && volume_levels(*volume) != isovalues()) {
        // Coalesce edits made while the worker was running. Reuse contours
        // from the intermediate result, but only publish the latest selection.
        launch(volume->settings, m_pending_id, volume);
        return;
    }
    m_result->ray_volumes[m_pending_id] = std::move(volume);
    set_remeshing(false);
    set_busy(false);
    set_progress(100);
    set_status(tr("Complete"));
    if (was_remeshing) {
        refresh_surfaces();
    } else {
        refresh_volumes();
        select_volume(QString::number(m_pending_id));
    }
}

void RayVolumeModule::failed(QUuid request, QString reason) {
    if (request != m_request) return;
    if (remeshing()) {
        // Keep the displayed artifact and its level list consistent if a
        // replacement fails or the user cancels it.
        if (const auto volume = selected_volume())
            set_isovalues(volume_levels(*volume));
    }
    m_task    = nullptr;
    m_request = { };
    set_remeshing(false);
    set_canceling(false);
    set_busy(false);
    set_progress(0);
    if (reason == "Canceled" || reason == "Cancelled") {
        set_status(tr("Canceled"));
    } else {
        set_status(reason);
        emit notify(Support::ANotification::error(
            tr("Ray volume generation failed: %1").arg(reason)));
    }
}

void RayVolumeModule::load_settings(Analysis::RayVolume const& volume) {
    const auto& config = volume.settings;
    set_resolution(config.resolution);
    set_clip_shape(config.clip.shape == Analysis::RayClipShape::Sphere ? 1 : 0);
    set_clip_center(to_qt(config.clip.center));
    set_clip_size(to_qt(config.clip.half_extent * 2.0));
    set_clip_radius(config.clip.radius);
    set_contribution_mode(config.contribution_mode);
    set_upstream_elements(config.upstream_elements);
    set_include_transmitted(config.include_transmitted);
    set_extend_escaping(config.extend_escaping);
    set_isovalues(volume_levels(volume));
}

void RayVolumeModule::select_volume(QString id) {
    if (busy() || !m_result ||
        !m_result->ray_volumes.contains(id.toULongLong()))
        return;
    set_selected_id(id);
    load_settings(*selected_volume());
    refresh_surfaces();
}

void RayVolumeModule::delete_volume(QString id) {
    if (busy() || !m_result || !m_result->ray_volumes.erase(id.toULongLong()))
        return;
    refresh_volumes();
    if (selected_id() != id) return;
    set_selected_id({ });
    if (!m_result->ray_volumes.empty())
        select_volume(QString::number(m_result->ray_volumes.rbegin()->first));
    else
        refresh_surfaces();
}

void RayVolumeModule::refresh_volumes() {
    QVariantList entries;
    if (m_result) {
        for (auto const& [id, volume] : m_result->ray_volumes) {
            auto const& grid = volume->field->values;
            entries.append(QVariantMap {
                { "id", QString::number(id) },
                { "name",
                  tr("Volume %1 · %2 × %3 × %4")
                      .arg(id)
                      .arg(grid.size_x())
                      .arg(grid.size_y())
                      .arg(grid.size_z()) },
            });
        }
    }
    set_volumes(entries);
}

void RayVolumeModule::refresh_surfaces() {
    auto         old_meshes = std::exchange(m_meshes, { });
    QVariantList entries;
    QVariantMap  info;
    const auto   volume = selected_volume();
    if (volume) {
        const auto& field = *volume->field;
        info              = { { "x", static_cast<int>(field.values.size_x()) },
                              { "y", static_cast<int>(field.values.size_y()) },
                              { "z", static_cast<int>(field.values.size_z()) },
                              { "voxel_size", field.voxel_size },
                              { "peak", field.normalization_factor },
                              { "total_length", field.total_length },
                              { "segments", field.segment_count } };
        const bool same_field = m_displayed_field == volume->field;
        const int  count      = volume->surfaces.size();
        for (int i = 0; i < count; ++i) {
            auto const& surface = volume->surfaces[i];
            if (surface.mesh.triangles.isEmpty()) continue;
            auto* mesh = same_field ? old_meshes.take(surface.level) : nullptr;
            if (!mesh) {
                mesh = new Data::QMLMesh();
                mesh->setParent(this);
                mesh->set_current_mesh(surface.mesh);
            }
            m_meshes.insert(surface.level, mesh);
            entries.append(QVariantMap {
                { "geometry", QVariant::fromValue(mesh) },
                { "level", surface.level },
                { "opaque", i == count - 1 },
                { "opacity_fraction",
                  count > 1 ? double(i) / (count - 1) : 1.0 },
            });
        }
    }
    m_displayed_field = volume ? volume->field : nullptr;
    set_selected_info(info);
    set_surfaces(entries);
    for (auto* mesh : old_meshes)
        mesh->deleteLater();
}

QVariantMap RayVolumeModule::content_bounds() const {
    if (!has_results()) return { { "valid", false } };
    bool       valid = false;
    glm::dvec3 minimum, maximum;
    const auto include = [&](glm::dvec3 const& low, glm::dvec3 const& high) {
        minimum = valid ? glm::min(minimum, low) : low;
        maximum = valid ? glm::max(maximum, high) : high;
        valid   = true;
    };
    if (const auto volume = selected_volume(); volume && show_surfaces()) {
        const auto& f = *volume->field;
        const auto  end =
            f.origin + f.voxel_size * glm::dvec3(f.values.size_x(),
                                                 f.values.size_y(),
                                                 f.values.size_z());
        include(f.origin, end);
    }
    if (show_clip()) {
        const auto region = settings().clip;
        const auto extent = region.shape == Analysis::RayClipShape::Sphere
                                ? glm::dvec3(region.radius)
                                : region.half_extent;
        include(region.center - extent, region.center + extent);
    }
    if (!valid) return { { "valid", false } };
    return { { "valid", true },
             { "min", to_qt(minimum) },
             { "max", to_qt(maximum) } };
}

void RayVolumeModule::update_clip_geometry() {
    QVector<QVector3D> lines;
    const auto         center = clip_center();
    if (clip_shape() == 1) {
        constexpr int segments = 64;
        const auto    point    = [&](int axis, int index) {
            const double angle = 2.0 * std::numbers::pi * index / segments;
            QVector3D    p;
            p[(axis + 1) % 3] = clip_radius() * std::cos(angle);
            p[(axis + 2) % 3] = clip_radius() * std::sin(angle);
            return center + p;
        };
        for (int axis = 0; axis < 3; ++axis)
            for (int i = 0; i < segments; ++i) {
                lines.append(point(axis, i));
                lines.append(point(axis, i + 1));
            }
    } else {
        const auto half  = clip_size() * 0.5f;
        const auto point = [&](int index) {
            return center + QVector3D(index & 1 ? half.x() : -half.x(),
                                      index & 2 ? half.y() : -half.y(),
                                      index & 4 ? half.z() : -half.z());
        };
        for (int i = 0; i < 8; ++i)
            for (int axis = 0; axis < 3; ++axis)
                if (!(i & (1 << axis))) {
                    lines.append(point(i));
                    lines.append(point(i | (1 << axis)));
                }
    }
    m_clip_geometry->clear();
    m_clip_geometry->setPrimitiveType(QQuick3DGeometry::PrimitiveType::Lines);
    m_clip_geometry->setStride(sizeof(QVector3D));
    m_clip_geometry->addAttribute(QQuick3DGeometry::Attribute::PositionSemantic,
                                  0,
                                  QQuick3DGeometry::Attribute::F32Type);
    m_clip_geometry->setVertexData(
        QByteArray(reinterpret_cast<char const*>(lines.constData()),
                   lines.size() * sizeof(QVector3D)));
    const auto extent =
        clip_shape() == 1
            ? QVector3D(clip_radius(), clip_radius(), clip_radius())
            : clip_size() * 0.5f;
    m_clip_geometry->setBounds(center - extent, center + extent);
    m_clip_geometry->update();

    const double cell_size =
        resolution() > 0
            ? 2.0 * std::max({ extent.x(), extent.y(), extent.z() }) /
                  resolution()
            : 0.0;
    set_grid_cell_size(cell_size);
    if (clip_shape() == 1) {
        // Place the cube inside the sphere at the point facing the origin.
        const auto direction =
            center.isNull() ? QVector3D(0, 0, -1) : -center.normalized();
        set_grid_cell_center(
            center + direction * std::max(0.0,
                                          clip_radius() - std::sqrt(3.0) *
                                                              cell_size * 0.5));
    } else {
        auto cell_center = center;
        for (int axis = 0; axis < 3; ++axis) {
            const auto low   = center[axis] - extent[axis];
            const auto high  = center[axis] + extent[axis];
            const auto inset = std::min(double(extent[axis]), cell_size * 0.5);
            cell_center[axis] =
                std::abs(low) <= std::abs(high) ? low + inset : high - inset;
        }
        set_grid_cell_center(cell_center);
    }
}

} // namespace SolTrace::GUI::App
