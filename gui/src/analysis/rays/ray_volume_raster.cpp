#include "ray_volume_raster.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>

#include <glm/geometric.hpp>
#include <glm/gtx/component_wise.hpp>

namespace SolTrace::GUI::Analysis {
namespace {

bool finite(glm::dvec3 const& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z);
}

/// A contribution is evaluated on each outgoing segment. Virtual hits do
/// not change the most recent physical interaction.
template <class Sink>
void retained_segments(Data::RayRecord const&                  ray,
                       RayVolumeSettings const&                settings,
                       std::unordered_set<entt::entity> const& selected,
                       Sink                                    sink) {
    using Event                           = Data::RayEventType;
    bool                  has_interaction = false;
    bool                  recent_match    = false;
    bool                  ever_matched    = false;
    bool                  transmitted     = false;
    Data::RayEvent const* previous        = nullptr;

    const auto eligible = [&] {
        if (!has_interaction || (transmitted && !settings.include_transmitted))
            return false;
        if (settings.contribution_mode == FluxContribution::All) return true;
        if (settings.contribution_mode == FluxContribution::ImmediatelyFrom)
            return recent_match;
        return ever_matched;
    };
    const auto emit_segment =
        [&](std::optional<ClippedRaySegment> const& segment) {
            if (segment && finite(segment->start) && finite(segment->end) &&
                glm::length(segment->end - segment->start) > 0.0)
                sink(*segment);
        };

    for (auto const& event : ray.events) {
        if (previous && eligible() && finite(previous->location) &&
            finite(event.location)) {
            emit_segment(clip_segment(
                settings.clip, previous->location, event.location));
            if (event.event == Event::EXIT && settings.extend_escaping &&
                finite(event.direction) && glm::length(event.direction) > 0.0) {
                emit_segment(clip_ray(settings.clip,
                                      event.location,
                                      glm::normalize(event.direction),
                                      std::numeric_limits<double>::infinity()));
            }
        }
        if (event.event == Event::CREATE) {
            has_interaction = recent_match = ever_matched = transmitted = false;
        } else if (event.event == Event::REFLECT ||
                   event.event == Event::TRANSMIT) {
            has_interaction = true;
            transmitted     = event.event == Event::TRANSMIT;
            recent_match    = selected.contains(event.entity);
            ever_matched    = ever_matched || recent_match;
        } else if (event.event == Event::ABSORB || event.event == Event::EXIT ||
                   event.event == Event::UNKNOWN) {
            has_interaction = false;
        }
        previous = &event;
    }
}

} // namespace

glm::ivec3 ray_volume_grid_dimensions(glm::dvec3 extent, unsigned resolution) {
    const auto longest = glm::compMax(extent);
    if (!finite(extent) || !(longest > 0) || glm::compMin(extent) < 0 ||
        resolution < 8 || resolution > 256)
        return { };
    return glm::ivec3(
               glm::ceil(extent / longest * static_cast<double>(resolution))) +
           5;
}

void raster_segment(RayVolumeField& field, ClippedRaySegment const& segment) {
    const auto   start     = (segment.start - field.origin) / field.voxel_size;
    const auto   direction = (segment.end - segment.start) / field.voxel_size;
    const double length    = glm::length(segment.end - segment.start);
    if (!(length > 0.0)) return;

    const glm::ivec3 dimensions(
        field.values.size_x(), field.values.size_y(), field.values.size_z());
    auto       cell = glm::ivec3(glm::floor(start));
    glm::ivec3 step(0);
    glm::dvec3 next(std::numeric_limits<double>::infinity());
    glm::dvec3 delta(std::numeric_limits<double>::infinity());
    for (int axis = 0; axis < 3; ++axis) {
        if (direction[axis] == 0.0) continue;
        step[axis]            = direction[axis] > 0.0 ? 1 : -1;
        const double boundary = cell[axis] + (step[axis] > 0 ? 1.0 : 0.0);
        next[axis]            = (boundary - start[axis]) / direction[axis];
        delta[axis]           = 1.0 / std::abs(direction[axis]);
    }

    double    t         = 0.0;
    const int max_steps = dimensions.x + dimensions.y + dimensions.z + 3;
    for (int i = 0; i < max_steps && t < 1.0; ++i) {
        const double end = std::clamp(glm::compMin(next), t, 1.0);
        if (end > t && glm::all(glm::greaterThanEqual(cell, glm::ivec3(0))) &&
            glm::all(glm::lessThan(cell, dimensions))) {
            field.values(cell.x, cell.y, cell.z) +=
                static_cast<float>((end - t) * length);
        }
        if (end >= 1.0) break;
        // Advance all tied boundaries, including exact edge/corner crossings.
        for (int axis = 0; axis < 3; ++axis) {
            if (next[axis] <= end + 1e-12) {
                cell[axis] += step[axis];
                next[axis] += delta[axis];
            }
        }
        t = end;
    }
}

Support::Result<std::shared_ptr<const RayVolumeField>, QString>
compute_ray_volume_raster(Support::TaskControl&     control,
                          RayVolumeSettings         settings,
                          Data::SimulationResultPtr results) {
    if (!results || settings.resolution < 8 || settings.resolution > 256)
        return QCoreApplication::translate(
            "RayVolume",
            "Invalid volume resolution or missing simulation result.");
    const auto& clip = settings.clip;
    if (!finite(clip.center) ||
        (clip.shape == RayClipShape::Sphere
             ? !std::isfinite(clip.radius) || clip.radius <= 0.0
             : !finite(clip.half_extent) ||
                   glm::compMin(clip.half_extent) <= 0.0))
        return QCoreApplication::translate("RayVolume",
                                           "Invalid clipping region.");

    std::unordered_set<entt::entity> selected;
    for (auto entity : settings.upstream_elements)
        selected.insert(entity.value);
    if (settings.contribution_mode != FluxContribution::All && selected.empty())
        return QCoreApplication::translate(
            "RayVolume", "Select at least one upstream element.");

    auto       field = std::make_shared<RayVolumeField>();
    glm::dvec3 minimum(std::numeric_limits<double>::infinity());
    glm::dvec3 maximum(-std::numeric_limits<double>::infinity());

    control.setProgressValueAndText(
        0, QCoreApplication::translate("RayVolume", "Bounding filtered rays"));
    size_t count = 0;
    for (auto const& ray : results->records) {
        if (control.cancelRequested()) return QStringLiteral("Canceled");
        retained_segments(ray, settings, selected, [&](auto const& segment) {
            minimum = glm::min(minimum, glm::min(segment.start, segment.end));
            maximum = glm::max(maximum, glm::max(segment.start, segment.end));
            field->total_length += glm::length(segment.end - segment.start);
            ++field->segment_count;
        });
        if (++count % 4096 == 0)
            control.setProgressValue(
                static_cast<int>(15.0 * count / results->records.size()));
    }
    if (!field->segment_count)
        return QCoreApplication::translate(
            "RayVolume",
            "No post-interaction ray segments intersect the clipping region.");

    const auto extent = maximum - minimum;
    field->voxel_size = glm::compMax(extent) / settings.resolution;
    if (!(field->voxel_size > 0.0) || !std::isfinite(field->voxel_size))
        return QCoreApplication::translate("RayVolume",
                                           "Invalid filtered ray bounds.");

    // A two-cell halo guarantees an empty outer layer even when floating-point
    // rounding puts a ray lying on a minimum face into the adjacent voxel.
    field->origin = minimum - glm::dvec3(2.0 * field->voxel_size);
    const auto dimensions =
        ray_volume_grid_dimensions(extent, settings.resolution);
    field->values =
        Support::Grid3D<float>(dimensions.x, dimensions.y, dimensions.z);
    field->values.fill(0.0f);

    control.setProgressValueAndText(
        15,
        QCoreApplication::translate("RayVolume",
                                    "Rasterizing retained ray segments"));
    count = 0;
    for (auto const& ray : results->records) {
        if (control.cancelRequested()) return QStringLiteral("Canceled");
        retained_segments(ray, settings, selected, [&](auto const& segment) {
            raster_segment(*field, segment);
        });
        if (++count % 4096 == 0)
            control.setProgressValue(
                15 + static_cast<int>(35.0 * count / results->records.size()));
    }

    float peak = 0.0f;
    for (auto value : field->values)
        peak = std::max(peak, value);
    if (!(peak > 0.0f) || !std::isfinite(peak))
        return QCoreApplication::translate(
            "RayVolume", "The raster has no finite nonzero cells.");
    field->normalization_factor = peak;
    for (auto& value : field->values)
        value /= peak;
    control.setProgressValueAndText(
        50, QCoreApplication::translate("RayVolume", "Ray volume normalized"));
    return std::shared_ptr<const RayVolumeField>(std::move(field));
}

} // namespace SolTrace::GUI::Analysis
