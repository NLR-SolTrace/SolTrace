#include "ray_geometry.h"

#include "analysis/rays/ray_clip.h"
#include "data/components.h"
#include "data/database.h"
#include "data/surface.h"
#include "support/math_utility.h"

#include <QLoggingCategory>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <magic_enum/magic_enum.hpp>
#include <optional>

#include <QtConcurrentMap>

#define GLM_ENABLE_EXPERIMENTAL 1

#include <glm/glm.hpp>
#include <glm/gtx/intersect.hpp>
#include <glm/gtx/norm.hpp>

using namespace SolTrace::GUI::Support;

namespace SolTrace::GUI::Analysis {

Q_LOGGING_CATEGORY(rayGeometryLog, "soltrace.gui.raygeometry")

class RayHitInstances final : public QQuick3DInstancing {
public:
    using QQuick3DInstancing::QQuick3DInstancing;

    static void
    append(QByteArray& data, QVector3D position, float color_coordinate) {
        auto entry = calculateTableEntry(position,
                                         QVector3D(1, 1, 1),
                                         { },
                                         Qt::white,
                                         QVector4D(color_coordinate, 0, 0, 0));
        data.append(reinterpret_cast<char const*>(&entry), sizeof(entry));
    }

    void set_data(QByteArray data) {
        if (data.isEmpty() && m_data.isEmpty()) return;
        m_data = std::move(data);
        markDirty();
    }

protected:
    QByteArray getInstanceBuffer(int* count) override {
        if (count) *count = m_data.size() / sizeof(InstanceTableEntry);
        return m_data;
    }

private:
    QByteArray m_data;
};

namespace {

/// Default spheres in QML are super high res.
QQuick3DGeometry* make_marker_geometry(QQuick3DObject* parent) {
    // Viewed along Z, the octahedron projects to a regular hexagon.
    constexpr float     corner_y   = 0.8660254f;
    constexpr float     depth      = 0.7071068f;
    constexpr QVector3D vertices[] = {
        { 1, 0, depth },
        { -0.5f, corner_y, depth },
        { -0.5f, -corner_y, depth },
        { -1, 0, -depth },
        { 0.5f, -corner_y, -depth },
        { 0.5f, corner_y, -depth },
    };
    constexpr uint16_t indices[] = {
        0, 1, 2, 0, 2, 4, 0, 5, 1, 0, 4, 5, 3, 2, 1, 3, 4, 2, 3, 1, 5, 3, 5, 4,
    };

    auto* mesh      = new QQuick3DGeometry(parent);
    using Attribute = QQuick3DGeometry::Attribute;
    mesh->setPrimitiveType(QQuick3DGeometry::PrimitiveType::Triangles);
    mesh->setStride(sizeof(QVector3D));
    mesh->setBounds(QVector3D(-1, -corner_y, -depth),
                    QVector3D(1, corner_y, depth));
    mesh->addAttribute(Attribute::PositionSemantic, 0, Attribute::F32Type);
    mesh->addAttribute(Attribute::IndexSemantic, 0, Attribute::U16Type);
    mesh->setVertexData(
        QByteArray(reinterpret_cast<char const*>(vertices), sizeof(vertices)));
    mesh->setIndexData(
        QByteArray(reinterpret_cast<char const*>(indices), sizeof(indices)));
    return mesh;
}

/// Number of rays to show by default
constexpr quint64 DEFAULT_VISIBLE_RAY_COUNT = 10000;

constexpr uint32_t COLOR_MAP_BIN_COUNT = 128;

uint32_t lowbias32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}

float colormap_bin_for_entity(entt::entity e) {
    auto bin = lowbias32(entt::to_integral(e)) % COLOR_MAP_BIN_COUNT;
    return float(bin) / COLOR_MAP_BIN_COUNT;
}

/// Percent of a ray count. Used in a few places.
float percent_for_ray_count(quint64 count, quint64 available) {
    if (available == 0) return 0.0f;
    return static_cast<float>(count * 100.0 / available);
}

/// From percent of a count, to the actual count
size_t visible_ray_limit(size_t available, float show_percent) {
    const auto effective_percent = std::clamp(show_percent, 0.0f, 100.0f);
    const auto requested_rays =
        static_cast<double>(available) * effective_percent / 100.0;
    return std::min(available,
                    static_cast<size_t>(std::llround(requested_rays)));
}

/// Ray segment clipping
enum class RaySphereTestResult {
    /// Ray segment is fully inside the sphere
    Ok,
    /// Ray segment should be clipped
    Clip,
    /// Ray segment is fully outside the sphere
    Skip
};


/// Test a segment against the same spherical clip used for volume analysis.
static RaySphereTestResult
test_ray_sphere(QVector3D& fa, QVector3D& fb, double radius) {
    const auto a = convert(fa);
    const auto b = convert(fb);
    const RayClipRegion clip { .shape = RayClipShape::Sphere, .radius = radius };
    const auto segment = clip_segment(clip, a, b);
    if (!segment) return RaySphereTestResult::Skip;
    if (segment->start == a && segment->end == b) return RaySphereTestResult::Ok;
    fa = convert(segment->start);
    fb = convert(segment->end);
    return RaySphereTestResult::Clip;
}

/// Ask if our event filter contains an event.
bool includes_event(EventTypeContainer const&         filter,
                    SolTrace::GUI::Data::RayEventType event) {
    return filter.events.contains(event);
}

std::optional<SolTrace::GUI::Data::Mesh>
make_world_mesh(SolTrace::GUI::Data::Database const& database,
                SolTrace::GUI::Data::Entity          entity) {
    auto* membership = database.geometry_group_membership.get(entity);
    if (!membership) return std::nullopt;

    auto* geometry = database.geometry_parameters.get(membership->group);
    if (!geometry) return std::nullopt;

    auto options = SolTrace::GUI::Data::SurfaceGenerationOptions { };
    options.subdivide_polygon_apertures = true;

    auto mesh = SolTrace::GUI::Data::generate_surface(
        geometry->surface, geometry->aperture, options);
    if (!mesh) return std::nullopt;

    auto global = database.global_transform.get(entity);
    auto world =
        global ? *global
               : SolTrace::GUI::Data::GlobalTransformComponent::compute_for(
                     database.as_registry(), entity);

    for (auto& vertex : mesh->vertex) {
        vertex.position = glm::vec3(
            world.position + world.rotation * glm::dvec3(vertex.position));
        vertex.normal = glm::normalize(
            glm::vec3(world.rotation * glm::dvec3(vertex.normal)));
    }

    return mesh;
}

std::optional<glm::vec3>
surface_normal_at(SolTrace::GUI::Data::Mesh const& mesh,
                  TriangleBvh const&               bvh,
                  glm::dvec3 const&                point) {
    auto closest = bvh.closest_point(glm::vec3(point));
    if (!closest) return std::nullopt;

    auto const& triangle = mesh.triangles[closest->triangle_index];
    auto const& a        = mesh.vertex[triangle.x];
    auto const& b        = mesh.vertex[triangle.y];
    auto const& c        = mesh.vertex[triangle.z];

    auto normal = a.normal * closest->barycentric.x +
                  b.normal * closest->barycentric.y +
                  c.normal * closest->barycentric.z;

    if (glm::length2(normal) < 1e-12f) {
        normal = glm::cross(b.position - a.position, c.position - a.position);
    }

    if (glm::length2(normal) < 1e-12f) return std::nullopt;
    return glm::normalize(normal);
}

bool interaction_matches_side(SolTrace::GUI::Data::RayRecord const& path,
                              size_t                   interaction_index,
                              RayGeometry::SurfaceSide side,
                              SolTrace::GUI::Data::Mesh const* mesh,
                              TriangleBvh const*               bvh) {
    if (side == RayGeometry::SurfaceSide::Either) return true;
    if (!mesh || !bvh || interaction_index >= path.events.size()) return false;

    auto const& interaction = path.events[interaction_index];
    auto        normal = surface_normal_at(*mesh, *bvh, interaction.location);
    if (!normal) return false;

    glm::dvec3 direction = interaction.direction;
    if (interaction_index > 0) {
        auto const from_previous =
            interaction.location - path.events[interaction_index - 1].location;
        if (glm::length2(from_previous) > 1e-20) direction = from_previous;
    }

    if (glm::length2(direction) < 1e-20) return false;

    // A ray arrives on the front when it travels against the outward normal.
    auto const alignment =
        glm::dot(glm::normalize(direction), glm::dvec3(*normal));
    if (std::abs(alignment) < 1e-10) return false;

    return side == RayGeometry::SurfaceSide::Front ? alignment < 0.0
                                                   : alignment > 0.0;
}

bool includes_entity(SolTrace::GUI::Data::RayRecord const& path,
                     SolTrace::GUI::Data::Entity           entity,
                     RayGeometry::SurfaceSide              side,
                     SolTrace::GUI::Data::Mesh const*      mesh,
                     TriangleBvh const*                    bvh) {
    if (!entity.is_valid()) return true;

    for (size_t i = 0; i < path.events.size(); ++i) {
        if (path.events[i].entity == entity.value &&
            interaction_matches_side(path, i, side, mesh, bvh)) {
            return true;
        }
    }

    return false;
}

bool includes_interaction_side(SolTrace::GUI::Data::RayRecord const& path,
                               size_t                      interaction_index,
                               SolTrace::GUI::Data::Entity entity,
                               RayGeometry::SurfaceSide    side,
                               SolTrace::GUI::Data::Mesh const* mesh,
                               TriangleBvh const*               bvh) {
    if (!entity.is_valid() || side == RayGeometry::SurfaceSide::Either ||
        path.events[interaction_index].entity != entity.value) {
        return true;
    }

    return interaction_matches_side(path, interaction_index, side, mesh, bvh);
}

bool point_inside_sphere(QVector3D const& point, double radius) {
    auto const p = convert(point);
    return glm::distance2(p, glm::dvec3(0)) < radius * radius;
}

struct ClippedSegment {
    QVector3D start;
    QVector3D end;
};

std::optional<ClippedSegment>
visible_segment(QVector3D const& start, QVector3D const& end, double radius) {
    auto clipped_start = start;
    auto clipped_end   = end;

    switch (test_ray_sphere(clipped_start, clipped_end, radius)) {
    case RaySphereTestResult::Ok:
    case RaySphereTestResult::Clip:
        return ClippedSegment {
            .start = clipped_start,
            .end   = clipped_end,
        };
    case RaySphereTestResult::Skip: return std::nullopt;
    }

    return std::nullopt;
}


double extract_total_ray_distance(SolTrace::GUI::Data::RayRecord const& path,
                                  EventTypeContainer const&   include_events,
                                  double                      filter_sphere,
                                  SolTrace::GUI::Data::Entity entity,
                                  RayGeometry::SurfaceSide    side,
                                  SolTrace::GUI::Data::Mesh const* mesh,
                                  TriangleBvh const*               bvh) {
    QVector3D last_point;
    bool      have_last_point    = false;
    double    total_ray_distance = 0.0;

    for (size_t i = 0; i < path.events.size(); ++i) {
        auto const& interaction = path.events[i];

        if (!includes_event(include_events, interaction.event)) continue;
        if (!includes_interaction_side(path, i, entity, side, mesh, bvh))
            continue;

        auto p = convert(interaction.location);

        if (!have_last_point) {
            last_point      = p;
            have_last_point = true;
            continue;
        }

        auto clipped = visible_segment(last_point, p, filter_sphere);

        if (clipped) {
            total_ray_distance += (clipped->end - clipped->start).length();
        }

        last_point = p;
    }


    return total_ray_distance;
}


} // namespace

EventTypeContainer::EventTypeContainer(
    std::initializer_list<SolTrace::GUI::Data::RayEventType> l)
    : events(l) { }

EventTypeContainer::EventTypeContainer(QStringList l) {
    for (auto const& item : l) {
        auto str = item.toUpper().toStdString();

        auto maybe_enum =
            magic_enum::enum_cast<SolTrace::GUI::Data::RayEventType>(str);

        if (!maybe_enum) {
            qDebug() << "Unknown enum name" << item;
            continue;
        }

        events.insert(*maybe_enum);
    }
}

QStringList EventTypeContainer::to_list() const {
    QStringList ret;

    for (auto item : events) {
        ret << QString(magic_enum::enum_name(item).data()).toLower();
    }

    return ret;
}

struct LineVertex {
    QVector3D position;
    QVector2D uv;
};

QVariantMap RayGeometry::content_bounds() const {
    return QVariantMap {
        { QStringLiteral("valid"), m_content_bounds_valid },
        { QStringLiteral("min"),
          m_content_bounds_valid ? m_content_bounds_min : QVector3D() },
        { QStringLiteral("max"),
          m_content_bounds_valid ? m_content_bounds_max : QVector3D() },
    };
}

QQuick3DInstancing* RayGeometry::marker_instances() const {
    return m_marker_instances;
}

void RayGeometry::rebuild_geometry() {
    // Kickoff
    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "Start";
    clear();
    m_content_bounds_valid = false;
    m_content_bounds_min   = QVector3D();
    m_content_bounds_max   = QVector3D();

    // No db, no geom for you
    if (!m_database) {
        qCDebug(rayGeometryLog) << Q_FUNC_INFO << "No database";
        m_marker_instances->set_data({ });
        update(); // note that we have cleared
        return;
    }

    const size_t ray_limit =
        visible_ray_limit(m_database->records.size(), this->show_percent());
    const bool is_point_mode = isect_mode() == IntersectionMode::Point;

    // set up max volume
    double filter_sphere = max_ray_distance();
    auto   texture_mode  = this->texture_mode();
    auto   filter_entity = entity_filter();
    auto   filter_side   = surface_side_filter();
    auto* filter_mesh = m_entity_filter_mesh ? &*m_entity_filter_mesh : nullptr;
    auto* filter_bvh  = m_entity_filter_bvh.get();


    std::vector<LineVertex> verts;
    std::vector<uint32_t>   index;
    QByteArray              marker_data;

    auto target_span = std::span(m_database->records);
    if (m_selected_ray_id >= 0) {
        auto const selected = static_cast<size_t>(m_selected_ray_id);
        target_span         = selected < target_span.size()
                                  ? target_span.subspan(selected, 1)
                                  : target_span.first(0);
    }
    target_span = target_span.first(std::min(ray_limit, target_span.size()));

    if (!is_point_mode) {
        size_t vertex_count = 0;
        for (auto const& path : target_span) {
            vertex_count += path.events.size();
        }
        verts.reserve(vertex_count);
        index.reserve(vertex_count * 2);
    }

    auto include_in_bounds = [this](QVector3D position) {
        if (!m_content_bounds_valid) {
            m_content_bounds_min   = position;
            m_content_bounds_max   = position;
            m_content_bounds_valid = true;
        } else {
            m_content_bounds_min.setX(
                std::min(m_content_bounds_min.x(), position.x()));
            m_content_bounds_min.setY(
                std::min(m_content_bounds_min.y(), position.y()));
            m_content_bounds_min.setZ(
                std::min(m_content_bounds_min.z(), position.z()));
            m_content_bounds_max.setX(
                std::max(m_content_bounds_max.x(), position.x()));
            m_content_bounds_max.setY(
                std::max(m_content_bounds_max.y(), position.y()));
            m_content_bounds_max.setZ(
                std::max(m_content_bounds_max.z(), position.z()));
        }
    };
    auto append_vertex = [&verts, &include_in_bounds](LineVertex vertex) {
        include_in_bounds(vertex.position);
        verts.push_back(vertex);
    };

    {
        for (auto const& path : target_span) {
            if (!includes_entity(
                    path, filter_entity, filter_side, filter_mesh, filter_bvh))
                continue;

            double total_ray_distance = 1.0;
            if (!is_point_mode) {
                total_ray_distance =
                    extract_total_ray_distance(path,
                                               m_include_events,
                                               filter_sphere,
                                               filter_entity,
                                               filter_side,
                                               filter_mesh,
                                               filter_bvh);
                if (total_ray_distance == 0.0) continue;
            }


            entt::entity last_entity = entt::null;
            QVector3D    last_point;
            bool         have_last_point = false;
            // Since events are filtered, compute UV ranges from visible events.
            size_t visible_point_index  = 0;
            double current_ray_distance = 0.0;

            bool flip_flip = false;


            for (size_t interaction_index = 0;
                 interaction_index < path.events.size();
                 ++interaction_index) {
                auto const& interaction = path.events[interaction_index];

                if (!includes_event(m_include_events, interaction.event))
                    continue;
                if (!includes_interaction_side(path,
                                               interaction_index,
                                               filter_entity,
                                               filter_side,
                                               filter_mesh,
                                               filter_bvh))
                    continue;

                auto p = convert(interaction.location);

                if (is_point_mode) {
                    if (point_inside_sphere(p, filter_sphere)) {
                        auto at = 0.0f;

                        switch (texture_mode) {
                        case TextureMode::SolidColor: break;
                        case TextureMode::Length:
                            at = static_cast<float>(visible_point_index) /
                                 static_cast<float>(
                                     std::max<size_t>(1, path.events.size()));
                            break;
                        case TextureMode::Segment:
                            at        = float(flip_flip) * .5f + .25f;
                            flip_flip = !flip_flip;
                            break;

                        case TextureMode::Element:
                            at = colormap_bin_for_entity(interaction.entity);
                        }

                        include_in_bounds(p);
                        RayHitInstances::append(marker_data, p, at);

                        visible_point_index += 1;
                    }

                    continue;
                }

                if (!have_last_point) {
                    last_entity     = interaction.entity;
                    last_point      = p;
                    have_last_point = true;
                    continue;
                }

                auto clipped = visible_segment(last_point, p, filter_sphere);

                if (!clipped) {
                    last_entity = interaction.entity;
                    last_point  = p;
                    continue;
                }

                auto segment_distance =
                    (clipped->end - clipped->start).length();

                if (segment_distance == 0.0) {
                    last_entity = interaction.entity;
                    last_point  = p;
                    continue;
                }

                // Segments are flip flopped for simplicity

                switch (texture_mode) {
                case TextureMode::SolidColor: {
                    static QVector2D uv {
                        0.0,
                        0.0,
                    };


                    auto prev = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->start,
                        .uv       = uv,
                    });

                    auto cur = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->end,
                        .uv       = uv,
                    });

                    index.push_back(prev);
                    index.push_back(cur);
                    break;
                }
                case TextureMode::Length: {
                    // bool is_active =
                    //     m_selected_ray_id < 0 || ray.id == m_selected_ray_id;

                    QVector2D start_uv {
                        static_cast<float>(current_ray_distance /
                                           total_ray_distance),
                        0.0,
                    };

                    current_ray_distance += segment_distance;

                    QVector2D end_uv {
                        static_cast<float>(current_ray_distance /
                                           total_ray_distance),
                        0.0,
                    };

                    auto prev = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->start,
                        .uv       = start_uv,
                    });

                    auto cur = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->end,
                        .uv       = end_uv,
                    });

                    index.push_back(prev);
                    index.push_back(cur);
                    break;
                }
                case TextureMode::Segment: {
                    float at = float(flip_flip) * .5 + .25;

                    auto prev = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->start,
                        .uv       = { at, 0.0f },
                    });

                    auto cur = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->end,
                        .uv       = { at, 0.0f },
                    });

                    index.push_back(prev);
                    index.push_back(cur);

                    flip_flip = !flip_flip;
                    break;
                }
                case TextureMode::Element: {

                    QVector2D start_uv {
                        colormap_bin_for_entity(last_entity),
                        0.0,
                    };

                    current_ray_distance += segment_distance;

                    QVector2D end_uv {
                        colormap_bin_for_entity(interaction.entity),
                        0.0,
                    };

                    auto prev = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->start,
                        .uv       = start_uv,
                    });

                    auto cur = static_cast<uint32_t>(verts.size());
                    append_vertex({
                        .position = clipped->end,
                        .uv       = end_uv,
                    });

                    index.push_back(prev);
                    index.push_back(cur);
                    break;
                }
                }

                // Keep the raw event point for the next ray segment. Clipped
                // endpoints are render-only.
                last_entity = interaction.entity;
                last_point  = p;
                visible_point_index += 1;
            }
        }
    }

    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "New buffers ready";

    m_marker_instances->set_data(std::move(marker_data));
    if (is_point_mode) {
        update();
        return;
    }

    // install all computed geometry

    auto vertex_buffer = QByteArray(reinterpret_cast<const char*>(verts.data()),
                                    verts.size() * sizeof(LineVertex));

    QByteArray index_buffer;

    if (index.size()) {
        index_buffer = QByteArray(reinterpret_cast<const char*>(index.data()),
                                  index.size() * sizeof(uint32_t));
    }


    addAttribute(QQuick3DGeometry::Attribute::PositionSemantic,
                 0,
                 QQuick3DGeometry::Attribute::ComponentType::F32Type);

    addAttribute(QQuick3DGeometry::Attribute::TexCoord0Semantic,
                 3 * sizeof(float),
                 QQuick3DGeometry::Attribute::ComponentType::F32Type);

    setStride(sizeof(LineVertex));
    setVertexData(vertex_buffer);

    if (index.size()) {
        addAttribute(QQuick3DGeometry::Attribute::IndexSemantic,
                     0,
                     QQuick3DGeometry::Attribute::ComponentType::U32Type);

        setIndexData(index_buffer);
    }

    setBounds(m_content_bounds_valid ? m_content_bounds_min : QVector3D(),
              m_content_bounds_valid ? m_content_bounds_max : QVector3D());

    setPrimitiveType(QQuick3DGeometry::PrimitiveType::Lines);

    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "Update";
    update();
}

void RayGeometry::inclusion_list_update() {
    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "List changed";
    m_include_events = EventTypeContainer(event_include());

    rebuild_geometry();
}

void RayGeometry::entity_filter_update() {
    if (!m_database || !m_database->database || !entity_filter().is_valid()) {
        set_entity_filter_name(QString());
    } else {
        set_entity_filter_name(m_database->database->name_of(entity_filter()));
    }

    update_entity_filter_mesh();
    rebuild_geometry();
}

void RayGeometry::update_entity_filter_mesh() {
    m_entity_filter_bvh.reset();
    m_entity_filter_mesh.reset();

    if (!m_database || !m_database->database || !entity_filter().is_valid())
        return;

    m_entity_filter_mesh =
        make_world_mesh(*m_database->database, entity_filter());
    if (m_entity_filter_mesh && !m_entity_filter_mesh->triangles.empty()) {
        m_entity_filter_bvh =
            std::make_unique<TriangleBvh>(*m_entity_filter_mesh);
    }
}

void RayGeometry::selected_ray_change_update_table() {
    if (!m_database || !m_database->database || m_selected_ray_id < 0) {
        m_selected_ray_interactions->reset();
        return;
    }

    if (m_selected_ray_id >= m_database->records.size()) {
        m_selected_ray_interactions->reset();
        return;
    }

    auto const& selected_ray = m_database->records[m_selected_ray_id];

    QVector<UIRayRecord> new_records;

    static auto names = []() {
        QHash<SolTrace::GUI::Data::RayEventType, QString> ret;

        for (auto [value, name] :
             magic_enum::enum_entries<SolTrace::GUI::Data::RayEventType>()) {
            auto str =
                QString::fromLocal8Bit(name.data(), name.length()).toLower();
            str[0]     = str[0].toTitleCase();
            ret[value] = str;
        }

        return ret;
    }();

    for (auto const& event : selected_ray.events) {
        auto const has_entity = m_database->database->valid(event.entity);
        new_records << UIRayRecord {
            .has_entity  = has_entity,
            .entity      = entt::to_integral(event.entity),
            .entity_name = has_entity
                               ? m_database->database->name_of(event.entity)
                               : QString(),
            .interaction_type = names[event.event],
            .location         = convert(event.location),
        };
    }

    m_selected_ray_interactions->reset(new_records);
}

RayGeometry::RayGeometry(QQuick3DObject* parent)
    : QQuick3DGeometry(parent),
      m_marker_geometry(make_marker_geometry(this)),
      m_marker_instances(new RayHitInstances(this)),
      m_selected_ray_interactions(new RayInteractionTable(this)) {

    m_include_events = EventTypeContainer({
        SolTrace::GUI::Data::RayEventType::ABSORB,
        SolTrace::GUI::Data::RayEventType::REFLECT,
        SolTrace::GUI::Data::RayEventType::TRANSMIT,
    });

    set_event_include(m_include_events.to_list());

    connect(this,
            &RayGeometry::event_include_changed,
            this,
            &RayGeometry::inclusion_list_update);

    connect(this,
            &RayGeometry::show_percent_changed,
            this,
            &RayGeometry::rebuild_geometry);

    connect(this,
            &RayGeometry::selected_ray_id_changed,
            this,
            &RayGeometry::rebuild_geometry);

    connect(this,
            &RayGeometry::selected_ray_id_changed,
            this,
            &RayGeometry::selected_ray_change_update_table);

    connect(this,
            &RayGeometry::entity_filter_changed,
            this,
            &RayGeometry::entity_filter_update);

    connect(this,
            &RayGeometry::surface_side_filter_changed,
            this,
            &RayGeometry::rebuild_geometry);

    connect(this,
            &RayGeometry::texture_mode_changed,
            this,
            &RayGeometry::rebuild_geometry);

    connect(this,
            &RayGeometry::max_ray_distance_changed,
            this,
            &RayGeometry::rebuild_geometry);

    connect(this,
            &RayGeometry::isect_mode_changed,
            this,
            &RayGeometry::rebuild_geometry);
}

void RayGeometry::set_results(SolTrace::GUI::Data::SimulationResultPtr data) {
    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "New ray geometry database";
    m_database = std::move(data);
    m_entity_filter_bvh.reset();
    m_entity_filter_mesh.reset();
    set_entity_filter({ });
    set_surface_side_filter(SurfaceSide::Either);
    set_selected_ray_id(-1);
    m_selected_ray_interactions->reset();
    const auto available =
        m_database ? static_cast<quint64>(m_database->records.size()) : 0;
    set_available_rays(available);

    const auto default_percent = percent_for_ray_count(
        std::min(DEFAULT_VISIBLE_RAY_COUNT, available), available);
    const bool percent_changed = show_percent() != default_percent;
    set_show_percent(default_percent);
    if (!percent_changed) rebuild_geometry();
}

void RayGeometry::select_entity_filter(SolTrace::GUI::Data::Entity entity) {
    set_entity_filter(entity);
}

void RayGeometry::clear_entity_filter() {
    set_entity_filter({ });
}

/// Classic; give me the closest point on a line segment to a ray
/// A and B are line points, P is the query ray start, rayDir is the query ray
/// direction.
///
/// Output is the distance, and the closest point is the closestOnSegment out
/// param
static float dist_segment_ray_closest_points(glm::vec3  A,
                                             glm::vec3  B,
                                             glm::vec3  P,
                                             glm::vec3  ray_dir,
                                             glm::vec3& closest_on_segment) {
    glm::vec3 u = B - A;
    glm::vec3 v = ray_dir;
    glm::vec3 w = A - P;

    float a = dot(u, u);
    float b = dot(u, v);
    float c = dot(v, v);
    float d = dot(u, w);
    float e = dot(v, w);

    const float EPS = 1e-8;

    // Degenerate segment: A == B
    if (a < EPS) {
        closest_on_segment = A;

        if (c < EPS) {
            // Degenerate ray too: ray is just point C
            return length(closest_on_segment - P);
        }

        float t            = glm::max(dot(A - P, v) / c, 0.0f);
        auto  closestOnRay = P + t * v;
        return length(closest_on_segment - closestOnRay);
    }

    // Degenerate ray direction: ray is just point C
    if (c < EPS) {
        auto closestOnRay = P;

        float s            = glm::clamp(dot(P - A, u) / a, 0.0f, 1.0f);
        closest_on_segment = A + s * u;
        return length(closest_on_segment - closestOnRay);
    }

    float denom = a * c - b * b;

    float s;
    float t;

    if (denom > EPS) {
        // Closest points on the infinite supporting lines
        s = (b * e - c * d) / denom;
        t = (a * e - b * d) / denom;
    } else {
        // Nearly parallel
        s = 0.0;
        t = e / c;
    }

    // Enforce segment and ray constraints
    s = glm::clamp(s, 0.0f, 1.0f);
    t = glm::max(t, 0.0f);

    // Recompute after clamping to handle endpoint/ray-origin cases
    s = glm::clamp((b * t - d) / a, 0.0f, 1.0f);
    t = glm::max((b * s + e) / c, 0.0f);

    closest_on_segment = A + s * u;
    auto closestOnRay  = P + t * v;

    return length(closest_on_segment - closestOnRay);
}

/// Ray cast query result
struct RayCastRayResult {
    /// Ray id, -1 if not found
    int64_t ray_id = -1;
    /// World position, valid only if valid ray
    glm::dvec3 world_pos;
};

/// For a traced ray, and a query ray, check if this 'intersects' with some
/// tolerance
static RayCastRayResult
check_distance(SolTrace::GUI::Data::RayRecord const& record,
               glm::dvec3 const&                     world_position,
               glm::dvec3 const&                     world_direction,
               EventTypeContainer const&             filter,
               SolTrace::GUI::Data::Entity           entity,
               RayGeometry::SurfaceSide              side,
               SolTrace::GUI::Data::Mesh const*      mesh,
               TriangleBvh const*                    bvh,
               double                                filter_sphere,
               float                                 angle_tolerance_rads_cos) {
    if (record.events.empty()) return RayCastRayResult { };


    bool       have_segment_start = false;
    glm::dvec3 segment_a;

    // we assemble ray segments from non-ignored events

    for (size_t event_index = 0; event_index < record.events.size();
         ++event_index) {
        auto const& event = record.events[event_index];

        // Skip filtered events
        if (!includes_event(filter, event.event)) continue;
        if (!includes_interaction_side(
                record, event_index, entity, side, mesh, bvh))
            continue;

        if (!have_segment_start) {
            segment_a          = event.location;
            have_segment_start = true;
            continue;
        }

        glm::dvec3 segment_b = event.location;

        QVector3D clipped_start = convert(segment_a);
        QVector3D clipped_end   = convert(segment_b);

        auto clipped =
            visible_segment(clipped_start, clipped_end, filter_sphere);
        if (!clipped) {
            segment_a = segment_b;
            continue;
        }

        glm::vec3 closest_segment_point;

        dist_segment_ray_closest_points(convert(clipped->start),
                                        convert(clipped->end),
                                        world_position,
                                        world_direction,
                                        closest_segment_point);

        auto angle = glm::dot(
            glm::normalize(glm::dvec3(closest_segment_point) - world_position),
            world_direction);

        if (angle > angle_tolerance_rads_cos) {
            return RayCastRayResult {
                .ray_id    = static_cast<int64_t>(record.id),
                .world_pos = closest_segment_point,
            };
        }

        segment_a = segment_b;
    }

    return RayCastRayResult { };
}

void RayGeometry::pick_ray(QVector3D world_position,
                           QVector3D world_direction,
                           float     angle_tolerance_rads) {

    // Sanitize tolerance
    angle_tolerance_rads = std::clamp<float>(angle_tolerance_rads, 0, M_PI);
    float angle_tolerance_rads_cos = std::cos(angle_tolerance_rads);

    // No database, bail
    if (!m_database) return;

    // Sanitize query ray

    auto glm_world_pos =
        glm::dvec3(world_position.x(), world_position.y(), world_position.z());

    auto glm_world_dir = glm::dvec3(
        world_direction.x(), world_direction.y(), world_direction.z());

    if (glm::length2(glm_world_dir) == 0.0) return;

    glm_world_dir = glm::normalize(glm_world_dir);

    // Get filter

    const auto  event_filter = m_include_events;
    const auto  entity       = entity_filter();
    const auto  side         = surface_side_filter();
    const auto* filter_mesh =
        m_entity_filter_mesh ? &*m_entity_filter_mesh : nullptr;
    const auto* filter_bvh    = m_entity_filter_bvh.get();
    const auto  filter_sphere = max_ray_distance();

    // Build iteration over all rays, bounded by what we can see

    auto start_iter = m_database->records.begin();
    auto end_iter =
        m_database->records.begin() +
        visible_ray_limit(m_database->records.size(), this->show_percent());

    // Do this in parallel
    RayCastRayResult result = QtConcurrent::blockingMappedReduced(
        start_iter,
        end_iter,
        [=](SolTrace::GUI::Data::RayRecord const& record) {
            if (!includes_entity(record, entity, side, filter_mesh, filter_bvh))
                return RayCastRayResult { };

            return check_distance(record,
                                  glm_world_pos,
                                  glm_world_dir,
                                  event_filter,
                                  entity,
                                  side,
                                  filter_mesh,
                                  filter_bvh,
                                  filter_sphere,
                                  angle_tolerance_rads_cos);
        },
        [=](RayCastRayResult& dest, RayCastRayResult const& next) {
            if (next.ray_id < 0) return;

            if (dest.ray_id < 0) {
                dest = next;
                return;
            }

            auto curr_dist = glm::distance2(glm_world_pos, dest.world_pos);
            auto next_dist = glm::distance2(glm_world_pos, next.world_pos);

            if (next_dist < curr_dist) { dest = next; }
        });

    if (result.ray_id < 0) {
        qCDebug(rayGeometryLog) << Q_FUNC_INFO << "No hit";
        return;
    }

    qCDebug(rayGeometryLog) << Q_FUNC_INFO << "Hit" << result.ray_id;

    set_selected_ray_id(result.ray_id);
}

} // namespace SolTrace::GUI::Analysis
