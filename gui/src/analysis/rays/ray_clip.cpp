#include "ray_clip.h"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>

namespace SolTrace::GUI::Analysis {

std::optional<ClippedRaySegment> clip_ray(RayClipRegion const& region,
                                          glm::dvec3           origin,
                                          glm::dvec3           direction,
                                          double               max_parameter) {
    const auto local = origin - region.center;
    double     enter = 0.0;
    double     exit  = max_parameter;

    if (region.shape == RayClipShape::Sphere) {
        const double a = glm::dot(direction, direction);
        const double b = glm::dot(local, direction);
        const double c = glm::dot(local, local) - region.radius * region.radius;
        if (!(a > 0.0)) {
            if (c <= 0.0) return ClippedRaySegment { origin, origin };
            return std::nullopt;
        }
        const double discriminant = b * b - a * c;
        if (!(discriminant >= 0.0)) return std::nullopt;
        const double root = std::sqrt(discriminant);
        enter             = std::max(enter, (-b - root) / a);
        exit              = std::min(exit, (-b + root) / a);
    } else {
        for (int axis = 0; axis < 3; ++axis) {
            const double half = region.half_extent[axis];
            if (direction[axis] == 0.0) {
                if (std::abs(local[axis]) > half) return std::nullopt;
                continue;
            }
            double first = (-half - local[axis]) / direction[axis];
            double last  = (half - local[axis]) / direction[axis];
            if (first > last) std::swap(first, last);
            enter = std::max(enter, first);
            exit  = std::min(exit, last);
        }
    }

    if (enter > exit || !std::isfinite(enter) || !std::isfinite(exit))
        return std::nullopt;
    return ClippedRaySegment { origin + enter * direction,
                               origin + exit * direction };
}

} // namespace SolTrace::GUI::Analysis
