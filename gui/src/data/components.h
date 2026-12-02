#pragma once

#include <QColor>
#include <QImage>
#include <QObject>
#include <QVector>

#include <entt/entt.hpp>
#include <glm/gtc/quaternion.hpp>

#include <optional>

#include "aperture.hpp"
#include "element_id.hpp"
#include "entity.h"
#include "optical_properties.hpp"
#include "ray_source.hpp"
#include "surface.hpp"

namespace SD = SolTrace::Data;

namespace SolTrace::GUI::Data {

// When adding components, be sure to add them to the database clone function!

/// Tag component for visually hiding an element
struct InvisibleComponent { };

/// Tag for disabling an element in the simulation
struct DisabledComponent { };

/// An identity, or non-unique name for an entity (various semantics)
struct IdentityComponent {
    QString name;
};

/// The entity represents an element in the world
struct ElementComponent {
    std::optional<SD::element_id> id;
};

/// The entity is virtual, or a non-interacting probe element
struct VirtualTagComponent { };

/// Describes the parent of this entity, if it has one. DO NOT modify this
/// component directly!
struct ChildOfComponent {
    Entity parent;

    template <class M>
    void remap_entities(M& mapper) {
        parent = mapper(parent);
    }
};

/// Describes the children of an entity. DO NOT modify this component directly!
struct ChildrenComponent {
    QVector<Entity> children;

    template <class M>
    void remap_entities(M& mapper) {
        for (auto& e : children) {
            e = mapper(e);
        }
    }
};

/// Describe the attitude of this entity.
struct TransformComponent {
    glm::dvec3 position;
    glm::dquat rotation;

    glm::dmat4 as_matrix() const;

    static TransformComponent from_json(QJsonObject const&);
    QJsonObject               to_json() const;
};

struct StageWrapperComponent {
    SD::element_id    id;
    QString           name;
    int_fast64_t      stage;
    bool              enabled;
    TransformComponent transform;
};

struct StageChildComponent {
    Entity              stage;
    TransformComponent  transform;

    template <class M>
    void remap_entities(M& mapper) {
        stage = mapper(stage);
    }
};

/// Describe the global attitude of this entity.
struct GlobalTransformComponent {
    glm::dvec3 position;
    glm::dquat rotation;

    glm::dmat4 as_matrix() const;

    static GlobalTransformComponent compute_for(entt::registry const& reg,
                                                entt::entity          entity);
};

/// A Global describing the ray source.
enum class RaySourceType { Directional, PointSource };

struct RaySourceResource {
    SD::ray_source_ptr source;
    RaySourceType      type = RaySourceType::Directional;

    RaySourceResource clone() const;
};

struct DatabaseNameResource {
    QString name;

    DatabaseNameResource clone() const;
};

/// A set of material properties.
struct MaterialComponent {
    SD::OpticalPropertySet optics;

    bool operator==(MaterialComponent const&) const;
};

/// A group using the same material. DO NOT modify the member information
/// directly.
struct MaterialGroupComponent {
    QVector<Entity> members;

    template <class M>
    void remap_entities(M& mapper) {
        for (auto& e : members) {
            e = mapper(e);
        }
    }
};

/// Describes the material group this entity belongs to. DO NOT modify this
/// component directly!
struct MaterialGroupMemberComponent {
    Entity group;

    template <class M>
    void remap_entities(M& mapper) {
        group = mapper(group);
    }
};

/// A set of geometry properties.
struct GeometryComponent {
    SD::aperture_ptr aperture;
    SD::surface_ptr  surface;

    bool operator==(GeometryComponent const&) const;

    GeometryComponent clone() const;
};

/// A group using the same geometry. DO NOT modify the member information
/// directly.
struct GeometryGroupComponent {
    QVector<Entity> members;

    template <class M>
    void remap_entities(M& mapper) {
        for (auto& e : members) {
            e = mapper(e);
        }
    }
};

/// Describes the geometry group this entity belongs to. DO NOT modify this
/// component directly!
struct GeometryGroupMemberComponent {
    Entity group;

    template <class M>
    void remap_entities(M& mapper) {
        group = mapper(group);
    }
};

/// A component indicating this entity is a Tag description
struct TagComponent { };

/// Marks an internal tag that should not be presented in user-facing tag
/// selectors. Hidden tags otherwise behave exactly like ordinary tags.
struct HiddenTagComponent { };

/// This is a tag component that is used, with a string, to indicate membership
/// in a tag. Do not modify this directly!
struct ATagMemberComponent { };

/// Lists the string tags this entity has
struct TagMembershipComponent {
    QVector<Entity> tags;

    template <class M>
    void remap_entities(M& mapper) {
        for (auto& e : tags) {
            e = mapper(e);
        }
    }
};

/// Cardinality of a script-visible, database-scoped entity reference.
enum class ScriptReferenceKind { Single, Group };

/// A shared reference name used by scripts to find scene entities across
/// otherwise stateless invocations. These references are intentionally not
/// serialized until the simulation data format has a metadata representation.
struct ScriptReference {
    QString             scope;
    QString             name;
    ScriptReferenceKind kind = ScriptReferenceKind::Single;

    bool operator==(ScriptReference const&) const = default;
};

/// All script references currently attached to an entity.
struct ScriptReferenceComponent {
    QVector<ScriptReference> references;
};

/// Denotes an entity that could not be imported properly
struct ImportErrorComponent {
    QString reason;
};

/// Denotes whether an instance or group has been selected through object
/// picking
struct SelectedComponent { };

/// Color of the model
struct ColorComponent {
    QColor color = Qt::white;
};

/// Result-scene rendering marker for an entity with a flux map.
///
/// The map artifact is owned by SimulationResult; this marker contains no
/// analysis data and is intentionally not copied into editable scene clones.
struct HasFluxMapComponent { };

} // namespace SolTrace::GUI::Data
