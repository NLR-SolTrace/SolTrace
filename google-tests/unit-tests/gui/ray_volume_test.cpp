#include "analysis/rays/ray_volume_raster.h"
#include "analysis/volume/volume_to_mesh.h"

#include <gtest/gtest.h>
#include <glm/geometric.hpp>
#include <glm/gtx/norm.hpp>
#include <map>
#include <vector>
#include <random>

namespace SolTrace::GUI::Analysis
{
namespace
{

struct Control : Support::TaskControl
{
    void suspendIfRequested() const override { }
    bool cancelRequested() const override { return false; }
    void setProgressValue(int) const override { }
    void setProgressValueAndText(int, QString) const override { }
};

TEST(RayVolume, ClipsCrossingSegmentsAndEscapingRays)
{
    RayClipRegion sphere { .shape  = RayClipShape::Sphere,
                           .center = { 2, 0, 0 },
                           .radius = 1 };
    auto          crossing = clip_segment(sphere, { 0, 0, 0 }, { 4, 0, 0 });
    ASSERT_TRUE(crossing);
    EXPECT_EQ(crossing->start, glm::dvec3(1, 0, 0));
    EXPECT_EQ(crossing->end, glm::dvec3(3, 0, 0));
    auto escaped = clip_ray(sphere, { 2, 0, 0 }, { 0, 1, 0 }, INFINITY);
    ASSERT_TRUE(escaped);
    EXPECT_EQ(escaped->end, glm::dvec3(2, 1, 0));
    RayClipRegion box { .center = { 2, 0, 0 }, .half_extent = { 1, 2, 3 } };
    auto          through = clip_segment(box, { 0, 0, 0 }, { 4, 0, 0 });
    ASSERT_TRUE(through);
    EXPECT_EQ(through->start, glm::dvec3(1, 0, 0));
    EXPECT_EQ(through->end, glm::dvec3(3, 0, 0));
    EXPECT_FALSE(clip_ray(box, { 4, 0, 0 }, { 1, 0, 0 }, INFINITY));
}

TEST(RayVolume, RasterConservesDistanceIncludingTiedCrossings)
{
    RayVolumeField field;
    field.values = Support::Grid3D<float>(4, 4, 4);
    field.values.fill(0);
    raster_segment(field, { { 0.25, 0.25, 0.25 }, { 2.75, 0.25, 0.25 } });
    EXPECT_NEAR(field.values(0, 0, 0), 0.75, 1e-6);
    EXPECT_NEAR(field.values(1, 0, 0), 1.0, 1e-6);
    EXPECT_NEAR(field.values(2, 0, 0), 0.75, 1e-6);
    field.values.fill(0);
    raster_segment(field, { { 0, 0, 0 }, { 3, 3, 3 } });
    double total = 0;
    for (auto value : field.values)
        total += value;
    EXPECT_NEAR(total, 3 * std::sqrt(3.0), 1e-6);
    EXPECT_NEAR(field.values(1, 1, 1), std::sqrt(3.0), 1e-6);
    EXPECT_EQ(field.values(0, 1, 0), 0);
    field.values.fill(0);
    raster_segment(field, { { 3, 3, 3 }, { 0, 0, 0 } });
    EXPECT_NEAR(field.values(1, 1, 1), std::sqrt(3.0), 1e-6);
}

TEST(RayVolume, FiltersPerSegmentAndExtendsEscapes)
{
    using Event = Data::RayEventType;
    auto result = std::make_shared<Data::SimulationResult>();
    auto a = static_cast<entt::entity>(1), b = static_cast<entt::entity>(2);
    auto event =
        [](glm::dvec3 point, Event type, entt::entity entity = entt::null)
    { return Data::RayEvent { point, { 1, 0, 0 }, entity, type }; };
    result->records = {
        { 0,
          { event({ -1, 0, 0 }, Event::CREATE),
            event({ 1, 0, 0 }, Event::ABSORB) } },
        { 1,
          { event({ -1, 0, 0 }, Event::CREATE),
            event({ 0, 0, 0 }, Event::REFLECT, a),
            event({ 1, 0, 0 }, Event::VIRTUAL),
            event({ 2, 0, 0 }, Event::TRANSMIT, b),
            event({ 3, 0, 0 }, Event::ABSORB) } },
        { 2,
          { event({ -1, 0, 0 }, Event::CREATE),
            event({ 0, 1, 0 }, Event::REFLECT, b),
            event({ 0, 1, 0 }, Event::EXIT) } },
    };
    RayVolumeSettings config;
    config.clip.half_extent = { 3, 3, 3 };
    config.resolution       = 16;
    Control control;
    auto    all = compute_ray_volume_raster(control, config, result);
    ASSERT_TRUE(all.is_success());
    auto const& field = *all.get_success();
    EXPECT_EQ(field.segment_count, 4u);
    EXPECT_NEAR(field.total_length, 6, 1e-8);
    double total = 0;
    for (auto value : field.values.as_vector())
        total += value * field.normalization_factor;
    EXPECT_NEAR(total, 6, 1e-5);

    config.contribution_mode = FluxContribution::ImmediatelyFrom;
    config.upstream_elements = { Data::Entity { a } };
    auto immediate = compute_ray_volume_raster(control, config, result);
    ASSERT_TRUE(immediate.is_success());
    EXPECT_NEAR(immediate.get_success()->total_length, 2, 1e-8);
    config.contribution_mode = FluxContribution::From;
    auto upstream = compute_ray_volume_raster(control, config, result);
    ASSERT_TRUE(upstream.is_success());
    EXPECT_NEAR(upstream.get_success()->total_length, 3, 1e-8);
    config.include_transmitted = false;
    auto reflected = compute_ray_volume_raster(control, config, result);
    ASSERT_TRUE(reflected.is_success());
    EXPECT_NEAR(reflected.get_success()->total_length, 2, 1e-8);
}

TEST(RayVolume, RasterKeepsEmptyOuterHaloForParallelBoundaryRays)
{
    using Event = Data::RayEventType;
    auto result = std::make_shared<Data::SimulationResult>();
    // The lower coordinate is intentionally inexact in binary floating point.
    const double y        = -15.476943;
    const double x_length = 32 * 0.964914;
    result->records       = {
        { 0,
          { { { 0, y, -1 }, { 1, 0, 0 }, entt::null, Event::REFLECT },
            { { x_length, y, -1 }, { 1, 0, 0 }, entt::null, Event::ABSORB } } }
    };
    RayVolumeSettings config;
    config.resolution       = 32;
    config.clip.half_extent = { 100, 100, 100 };
    Control control;
    auto    raster = compute_ray_volume_raster(control, config, result);
    ASSERT_TRUE(raster.is_success());
    const auto& grid = raster.get_success()->values;
    for (size_t z = 0; z < grid.size_z(); ++z)
        for (size_t y = 0; y < grid.size_y(); ++y)
            for (size_t x = 0; x < grid.size_x(); ++x)
                if (x == 0 || y == 0 || z == 0 || x + 1 == grid.size_x() ||
                    y + 1 == grid.size_y() || z + 1 == grid.size_z())
                    ASSERT_EQ(grid(x, y, z), 0);
}

void expect_closed(Data::Mesh const& mesh)
{
    ASSERT_FALSE(mesh.triangles.isEmpty());
    std::map<std::pair<uint32_t, uint32_t>, std::pair<int, int>> incidence;
    for (const auto triangle : mesh.triangles)
    {
        for (int i = 0; i < 3; ++i)
        {
            auto a = triangle[i], b = triangle[(i + 1) % 3];
            ASSERT_NE(a, b);
            auto& [count, winding] = incidence[std::minmax(a, b)];
            ++count;
            winding += a < b ? 1 : -1;
        }
    }
    for (auto const& [edge, counts] : incidence)
    {
        ASSERT_EQ(counts.first, 2) << edge.first << "," << edge.second;
        ASSERT_EQ(counts.second, 0) << edge.first << "," << edge.second;
    }
}

TEST(RayVolume, SphereIsClosedAndOutward)
{
    RayVolumeField field;
    field.values = Support::Grid3D<float>(12, 12, 12);
    field.origin = { -6, -6, -6 };
    for (size_t z = 0; z < 12; ++z)
        for (size_t y = 0; y < 12; ++y)
            for (size_t x = 0; x < 12; ++x)
            {
                const auto position = glm::dvec3(x, y, z) + field.origin + 0.5;
                field.values(x, y, z) =
                    std::max(0.0, 1.0 - glm::length(position) / 5.0);
            }
    Control control;
    auto    mesh = volume_to_mesh(control, field, 0.3);
    ASSERT_TRUE(mesh.is_success());
    expect_closed(mesh.get_success());
    for (auto const& v : mesh.get_success().vertex)
    {
        EXPECT_NEAR(v.uv.x, 0.3, 1e-6);
        EXPECT_NEAR(v.uv.y, 0.5, 1e-6);
        EXPECT_GT(glm::dot(v.normal, v.position), 0);
        EXPECT_NEAR(glm::length(v.position), 3.5, 0.15);
    }
}

TEST(RayVolume, GridDimensionsIncludeHalo)
{
    const auto dims = ray_volume_grid_dimensions({ 2, 1, 0.5 }, 128);
    EXPECT_EQ(dims, glm::ivec3(133, 69, 37));
    EXPECT_EQ(ray_volume_grid_dimensions({ 1, 1, 1 }, 256), glm::ivec3(261));
}

TEST(RayVolume, ContourEditsReuseFieldAndUnchangedMeshes)
{
    auto field    = std::make_shared<RayVolumeField>();
    field->values = Support::Grid3D<float>(5, 5, 5);
    field->values.fill(0);
    field->values(2, 2, 2) = 1.0f;
    auto previous          = std::make_shared<RayVolume>();
    previous->field        = field;
    Control control;
    auto    first =
        generate_ray_volume(control, { }, { 0.2, 0.5 }, nullptr, previous);
    ASSERT_TRUE(first.is_success());
    const auto original = first.get_success();
    auto       edited =
        generate_ray_volume(control, { }, { 0.2, 0.7 }, nullptr, original);
    ASSERT_TRUE(edited.is_success());
    EXPECT_EQ(edited.get_success()->field, original->field);
    ASSERT_EQ(edited.get_success()->surfaces.size(), 2);
    EXPECT_EQ(edited.get_success()->surfaces[0].mesh.vertex.constData(),
              original->surfaces[0].mesh.vertex.constData());
    EXPECT_DOUBLE_EQ(edited.get_success()->surfaces[1].level, 0.7);
    expect_closed(edited.get_success()->surfaces[1].mesh);
}

TEST(RayVolume, AmbiguousFieldHasSharedOrientedEdges)
{
    RayVolumeField field;
    field.values = Support::Grid3D<float>(8, 8, 8);
    field.values.fill(0);
    std::mt19937                          random(42);
    std::uniform_real_distribution<float> distribution(0, 1);
    for (size_t z = 1; z < 7; ++z)
        for (size_t y = 1; y < 7; ++y)
            for (size_t x = 1; x < 7; ++x)
                field.values(x, y, z) = distribution(random);
    Control control;
    auto    mesh = volume_to_mesh(control, field, 0.5);
    ASSERT_TRUE(mesh.is_success());
    expect_closed(mesh.get_success());
}

using Triangle      = std::array<glm::dvec3, 3>;
using CellTriangles = std::map<std::array<int, 3>, std::vector<Triangle>>;

CellTriangles triangles_by_cell(Data::Mesh const& mesh)
{
    CellTriangles cells;
    for (const auto indices : mesh.triangles)
    {
        Triangle points;
        for (int i = 0; i < 3; ++i)
            points[i] = glm::dvec3(mesh.vertex[indices[i]].position) - 0.5;
        const auto center =
            glm::floor((points[0] + points[1] + points[2]) / 3.0);
        cells[{ int(center.x), int(center.y), int(center.z) }].push_back(
            points);
    }
    return cells;
}

// Strict edge-through-triangle intersections detect contours crossing
// each other rather than merely meeting at a numerical boundary.
bool edge_crosses_triangle(glm::dvec3 start, glm::dvec3 end, Triangle const& t)
{
    const auto   direction = end - start;
    const auto   e1 = t[1] - t[0], e2 = t[2] - t[0];
    const auto   p           = glm::cross(direction, e2);
    const double determinant = glm::dot(e1, p);
    if (std::abs(determinant) < 1e-12) return false;

    const auto       offset    = start - t[0];
    const auto       q         = glm::cross(offset, e1);
    const double     u         = glm::dot(offset, p) / determinant;
    const double     v         = glm::dot(direction, q) / determinant;
    const double     distance  = glm::dot(e2, q) / determinant;
    constexpr double tolerance = 1e-7;
    return u > tolerance && v > tolerance && u + v < 1 - tolerance &&
           distance > tolerance && distance < 1 - tolerance;
}

bool triangles_cross(Triangle const& a, Triangle const& b)
{
    for (int i = 0; i < 3; ++i)
        if (edge_crosses_triangle(a[i], a[(i + 1) % 3], b) ||
            edge_crosses_triangle(b[i], b[(i + 1) % 3], a))
            return true;
    return false;
}

TEST(RayVolume, IsosurfacesDoNotCrossInSaddleCells)
{
    RayVolumeField field;
    field.values = Support::Grid3D<float>(8, 8, 8);
    field.values.fill(0);
    // A mixture of steep gradients, saddles and samples on an isovalue.
    std::mt19937                       random(42);
    std::uniform_int_distribution<int> distribution(0, 4);
    for (size_t z = 1; z < 7; ++z)
        for (size_t y = 1; y < 7; ++y)
            for (size_t x = 1; x < 7; ++x)
                field.values(x, y, z) = distribution(random) / 4.0f;

    Control       control;
    CellTriangles lower;
    for (double level : { 0.1, 0.25, 0.499, 0.5, 0.501, 0.75, 0.9 })
    {
        SCOPED_TRACE(level);
        auto mesh = volume_to_mesh(control, field, level);
        ASSERT_TRUE(mesh.is_success());
        expect_closed(mesh.get_success());
        auto higher = triangles_by_cell(mesh.get_success());
        for (auto const& [cell, triangles] : lower)
        {
            auto other = higher.find(cell);
            if (other == higher.end()) continue;
            for (auto const& a : triangles)
                for (auto const& b : other->second)
                    ASSERT_FALSE(triangles_cross(a, b))
                        << "Cell " << cell[0] << "," << cell[1] << ","
                        << cell[2];
        }
        lower = std::move(higher);
    }
}

TEST(RayVolume, BinaryCasesAndThresholdTiesAreClosed)
{
    RayVolumeField field;
    field.values = Support::Grid3D<float>(4, 4, 4);
    constexpr std::array<glm::ivec3, 8> corners { { { 1, 1, 1 },
                                                    { 2, 1, 1 },
                                                    { 2, 2, 1 },
                                                    { 1, 2, 1 },
                                                    { 1, 1, 2 },
                                                    { 2, 1, 2 },
                                                    { 2, 2, 2 },
                                                    { 1, 2, 2 } } };
    Control                             control;
    for (int mask = 1; mask < 256; ++mask)
    {
        SCOPED_TRACE(mask);
        field.values.fill(0);
        for (int i = 0; i < 8; ++i)
        {
            const auto p                = corners[i];
            field.values(p.x, p.y, p.z) = mask & (1 << i) ? 1.0f : 0.5f;
        }
        auto mesh = volume_to_mesh(control, field, 0.5);
        ASSERT_TRUE(mesh.is_success());
        expect_closed(mesh.get_success());
    }
}

} // namespace
} // namespace SolTrace::GUI::Analysis
