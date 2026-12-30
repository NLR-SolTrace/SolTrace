#include "volume_to_mesh.h"
#include "analysis/rays/ray_volume_raster.h"

#include <QCoreApplication>
#include <algorithm>
#include <array>
#include <unordered_map>
#include <glm/geometric.hpp>

namespace SolTrace::GUI::Analysis {
namespace {

using Values = std::array<double, 8>;

// Keep the same face diagonals in adjacent cubes. These six tetrahedra
// partition every cube along its (0,0,0) to (1,1,1) diagonal.
constexpr std::array<glm::ivec3, 8>         corners { { { 0, 0, 0 },
                                                        { 1, 0, 0 },
                                                        { 1, 1, 0 },
                                                        { 0, 1, 0 },
                                                        { 0, 0, 1 },
                                                        { 1, 0, 1 },
                                                        { 1, 1, 1 },
                                                        { 0, 1, 1 } } };
constexpr std::array<std::array<int, 4>, 6> tetrahedra { { { 0, 1, 2, 6 },
                                                           { 0, 1, 5, 6 },
                                                           { 0, 3, 2, 6 },
                                                           { 0, 3, 7, 6 },
                                                           { 0, 4, 5, 6 },
                                                           { 0, 4, 7, 6 } } };

// Avoid zero-area triangles when a sample equals the isovalue. Moving
// signed values slightly away from zero keeps their ordering strictly
// monotone with respect to the level, preserving nesting even at ties.
constexpr double sample_bias = 1e-4;

class Mesher {
    RayVolumeField const&                m_field;
    double                               m_level;
    std::unordered_map<size_t, uint32_t> m_vertices;
    Data::Mesh                           m_mesh;

    uint32_t vertex(glm::ivec3 anchor, Values const& values, int a, int b) {
        auto start = anchor + corners[a];
        auto end   = anchor + corners[b];

        // All tetrahedron edges have a nonnegative direction when sorted
        // this way. A start sample and one of seven direction masks uniquely
        // identify a grid edge, face diagonal, or body diagonal.
        const auto index = [&](glm::ivec3 p) {
            return m_field.values.index(p.x, p.y, p.z);
        };
        if (index(start) > index(end)) {
            std::swap(start, end);
            std::swap(a, b);
        }
        const auto   delta     = end - start;
        const int    direction = delta.x | (delta.y << 1) | (delta.z << 2);
        const size_t key       = index(start) * 8 + direction;
        if (auto it = m_vertices.find(key); it != m_vertices.end())
            return it->second;

        const double t        = -values[a] / (values[b] - values[a]);
        const auto   position = glm::dvec3(start) + t * glm::dvec3(delta);
        const auto   id       = static_cast<uint32_t>(m_mesh.vertex.size());
        m_mesh.vertex.append(
            Data::Vertex { glm::vec3(position),
                           glm::vec3(0),
                           glm::vec2(static_cast<float>(m_level), 0.5f) });
        m_vertices.emplace(key, id);
        return id;
    }

    void triangle(uint32_t a, uint32_t b, uint32_t c, glm::vec3 outward) {
        const auto& pa     = m_mesh.vertex[a].position;
        const auto& pb     = m_mesh.vertex[b].position;
        const auto& pc     = m_mesh.vertex[c].position;
        auto        normal = glm::cross(pb - pa, pc - pa);
        if (glm::dot(normal, outward) < 0.0f) {
            std::swap(b, c);
            normal = -normal;
        }
        m_mesh.triangles.append(glm::uvec3(a, b, c));
        m_mesh.vertex[a].normal += normal;
        m_mesh.vertex[b].normal += normal;
        m_mesh.vertex[c].normal += normal;
    }

    void march_tetrahedron(glm::ivec3                anchor,
                           Values const&             values,
                           std::array<int, 4> const& tetrahedron) {
        std::array<int, 4> inside, outside;
        int                n_inside = 0, n_outside = 0;
        for (int corner : tetrahedron) {
            if (values[corner] > 0.0) inside[n_inside++] = corner;
            else
                outside[n_outside++] = corner;
        }
        if (n_inside == 0 || n_outside == 0) return;

        // The scalar gradient along any inside-to-outside edge points
        // toward lower values, allowing a consistent outward winding.
        const auto outward =
            glm::vec3(corners[outside[0]] - corners[inside[0]]);
        const auto intersection = [&](int a, int b) {
            return vertex(anchor, values, a, b);
        };
        if (n_inside == 1 || n_outside == 1) {
            const int   single = n_inside == 1 ? inside[0] : outside[0];
            const auto& others = n_inside == 1 ? outside : inside;
            triangle(intersection(single, others[0]),
                     intersection(single, others[1]),
                     intersection(single, others[2]),
                     outward);
        } else {
            // A two-versus-two split is a planar quadrilateral. Both
            // triangles are on the same linear contour within this tetrahedron.
            const auto a = intersection(inside[0], outside[0]);
            const auto b = intersection(inside[0], outside[1]);
            const auto c = intersection(inside[1], outside[1]);
            const auto d = intersection(inside[1], outside[0]);
            triangle(a, b, c, outward);
            triangle(a, c, d, outward);
        }
    }

public:
    Mesher(RayVolumeField const& field, double level)
        : m_field(field), m_level(level) { }

    void march(glm::ivec3 anchor) {
        Values values;
        int    inside_count = 0;
        for (int i = 0; i < 8; ++i) {
            const auto   p     = anchor + corners[i];
            const double value = m_field.values(p.x, p.y, p.z) - m_level;
            inside_count += value > 0.0;
            values[i] = value + (value > 0.0 ? sample_bias : -sample_bias);
        }
        if (inside_count == 0 || inside_count == 8) return;
        for (const auto& tetrahedron : tetrahedra)
            march_tetrahedron(anchor, values, tetrahedron);
    }

    Data::Mesh finish() {
        for (auto& v : m_mesh.vertex) {
            const float magnitude = glm::length(v.normal);
            if (magnitude > 0.0f) v.normal /= magnitude;
            v.position =
                glm::vec3(m_field.origin +
                          (glm::dvec3(v.position) + 0.5) * m_field.voxel_size);
        }
        return std::move(m_mesh);
    }
};

} // namespace

Support::Result<Data::Mesh, QString>
volume_to_mesh(Support::TaskControl& control,
               RayVolumeField const& field,
               double                level,
               int                   progress_start,
               int                   progress_end) {
    if (!(level > 0.0 && level < 1.0) || field.values.size_x() < 2 ||
        field.values.size_y() < 2 || field.values.size_z() < 2)
        return QCoreApplication::translate(
            "RayVolume", "Invalid isovalue or volume dimensions.");
    Mesher mesher(field, level);
    control.setProgressValueAndText(
        progress_start,
        QCoreApplication::translate("RayVolume", "Extracting isosurface %1")
            .arg(level));
    for (int z = 0; z < static_cast<int>(field.values.size_z()) - 1; ++z) {
        if (control.cancelRequested()) return QStringLiteral("Canceled");
        for (int y = 0; y < static_cast<int>(field.values.size_y()) - 1; ++y)
            for (int x = 0; x < static_cast<int>(field.values.size_x()) - 1;
                 ++x)
                mesher.march({ x, y, z });
        control.setProgressValue(progress_start +
                                 (progress_end - progress_start) * (z + 1) /
                                     (field.values.size_z() - 1));
    }
    return mesher.finish();
}

Support::Result<RayVolumePtr, QString>
generate_ray_volume(Support::TaskControl&     control,
                    RayVolumeSettings         settings,
                    QVector<double>           levels,
                    Data::SimulationResultPtr results,
                    RayVolumePtr              previous) {
    if (levels.isEmpty() || levels.size() > 12 ||
        std::any_of(levels.begin(), levels.end(), [](double n) {
            return !(n > 0 && n < 1);
        }))
        return QCoreApplication::translate(
            "RayVolume",
            "Enter between 1 and 12 isovalues between zero and one.");
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
    auto      reuse = previous ? previous->field : nullptr;
    const int start = reuse ? 0 : 50;
    if (!reuse) {
        auto raster = compute_ray_volume_raster(control, settings, results);
        if (raster.is_failure()) return raster.get_failure();
        reuse = std::move(raster.get_success());
    }
    auto volume      = std::make_shared<RayVolume>();
    volume->settings = settings;
    volume->field    = std::move(reuse);
    for (int i = 0; i < levels.size(); ++i) {
        if (control.cancelRequested()) return QStringLiteral("Canceled");
        if (previous) {
            const auto it = std::find_if(previous->surfaces.begin(),
                                         previous->surfaces.end(),
                                         [&](auto const& surface) {
                                             return surface.level == levels[i];
                                         });
            if (it != previous->surfaces.end()) {
                volume->surfaces.append(*it);
                control.setProgressValue(start + (100 - start) * (i + 1) /
                                                     levels.size());
                continue;
            }
        }
        auto mesh =
            volume_to_mesh(control,
                           *volume->field,
                           levels[i],
                           start + (100 - start) * i / levels.size(),
                           start + (100 - start) * (i + 1) / levels.size());
        if (mesh.is_failure()) return mesh.get_failure();
        volume->surfaces.append(
            RayVolumeSurface { levels[i], std::move(mesh.get_success()) });
    }
    return RayVolumePtr(std::move(volume));
}

} // namespace SolTrace::GUI::Analysis
