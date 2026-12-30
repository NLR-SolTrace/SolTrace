#pragma once

#include <glm/vec3.hpp>
#include <optional>

namespace SolTrace::GUI::Analysis {

enum class RayClipShape { Box, Sphere };

/// A world-space region used by ray visualization and volume analysis.
struct RayClipRegion {
    RayClipShape shape = RayClipShape::Box;
    glm::dvec3   center { 0.0 };
    glm::dvec3   half_extent { 1.0 };
    double       radius = 1.0;
};

struct ClippedRaySegment {
    glm::dvec3 start;
    glm::dvec3 end;
};

/// Clip p(t) = origin + direction * t to a region and parameter interval.
/// Use an infinite maximum parameter for an escaping ray.
std::optional<ClippedRaySegment> clip_ray(RayClipRegion const& region,
                                          glm::dvec3           origin,
                                          glm::dvec3           direction,
                                          double               max_parameter);

inline std::optional<ClippedRaySegment>
clip_segment(RayClipRegion const& region, glm::dvec3 start, glm::dvec3 end) {
    return clip_ray(region, start, end - start, 1.0);
}

} // namespace SolTrace::GUI::Analysis
