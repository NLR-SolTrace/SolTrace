#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QPointer>
#include <QVector3D>
#include <QVector>

#include "data/database.h"

namespace SolTrace::GUI::Scripting {

/// JavaScript-facing database API exposed to user scripts as `db`.
///
/// Methods intentionally use JSON-compatible values at the boundary so scripts
/// do not need to construct C++/Qt value types directly.
class ScriptDBInterface : public QObject {
    Q_OBJECT

    QPointer<SolTrace::GUI::Data::Database> m_database;
    QString                                 m_working_directory;

public:
    explicit ScriptDBInterface(SolTrace::GUI::Data::Database*,
                               QObject* parent = nullptr);

    /// Retarget the API to a new current database.
    void set_database(SolTrace::GUI::Data::Database*);

    /// Update the base directory used by get_text_content/get_json_content.
    void update_working_directory(QString);

signals:
    void database_changed(SolTrace::GUI::Data::Database* database);

public slots:
    /// Construct a 3-vector with all components set to value.
    QJsonArray vec3(double value);

    /// Construct a 3-vector from explicit components.
    QJsonArray vec3(double x, double y, double z);

    /// Vector addition.
    QJsonArray vec3_add(QJsonValue a, QJsonValue b);

    /// Vector subtraction.
    QJsonArray vec3_sub(QJsonValue a, QJsonValue b);

    /// Scale a vector by a scalar.
    QJsonArray vec3_scale(QJsonValue value, double scale);

    /// Dot product of two vectors.
    double vec3_dot(QJsonValue a, QJsonValue b);

    /// Cross product of two vectors.
    QJsonArray vec3_cross(QJsonValue a, QJsonValue b);

    /// Euclidean length of a vector.
    double vec3_length(QJsonValue value);

    /// Euclidean distance between two vectors.
    double vec3_distance(QJsonValue a, QJsonValue b);

    /// Normalize a vector.
    QJsonArray vec3_normalize(QJsonValue value);

    /// Construct a quaternion in w, x, y, z order.
    QJsonArray quat(double w, double x, double y, double z);

    /// Identity quaternion.
    QJsonArray quat_identity();

    /// Construct a quaternion rotation from axis and degrees.
    QJsonArray quat_from_axis_angle(QJsonValue axis, double degrees);

    /// Quaternion multiplication.
    QJsonArray quat_mul(QJsonValue a, QJsonValue b);

    /// Quaternion conjugate.
    QJsonArray quat_conjugate(QJsonValue value);

    /// Quaternion inverse.
    QJsonArray quat_inverse(QJsonValue value);

    /// Normalize a quaternion.
    QJsonArray quat_normalize(QJsonValue value);

    /// Rotate a vector by a quaternion.
    QJsonArray quat_rotate_vec3(QJsonValue rotation, QJsonValue value);

    /// Read the database-wide ray source as a JSON object.
    QJsonObject get_ray_source();

    /// Replace the database-wide ray source from a JSON object.
    void set_ray_source(QJsonObject source);

    /// Set a directional sun vector.
    void set_sun_direction(QJsonValue direction);

    /// Set a point-source sun position.
    void set_sun_position(QJsonValue position);

    /// Set the sun shape definition.
    void set_sun_shape(QJsonObject shape);

    /// Return all element entities in the database.
    QVector<SolTrace::GUI::Data::Entity> get_all_elements();

    /// Describe the current scene and its element/material/geometry counts.
    QJsonObject get_scene_summary();
    /// Query element summaries with optional name, tag, offset and limit.
    QJsonObject get_elements(QJsonObject filter = {});
    /// Inspect an element and its assigned geometry/material.
    QJsonObject get_element(SolTrace::GUI::Data::Entity entity);
    /// Convert a database-scoped entity handle to a numeric ID.
    QJsonValue entity_id(SolTrace::GUI::Data::Entity entity);
    /// Resolve a numeric ID in the current database.
    SolTrace::GUI::Data::Entity entity_from_id(QJsonValue id);

    /// Create a new element entity.
    SolTrace::GUI::Data::Entity create();

    /// Destroy an entity and its database-owned relationships.
    void destroy_entity(SolTrace::GUI::Data::Entity entity);

    /// Return an element's parent, or an invalid handle when top-level.
    SolTrace::GUI::Data::Entity get_parent(SolTrace::GUI::Data::Entity entity);

    /// Return an element's immediate children.
    QVector<SolTrace::GUI::Data::Entity>
    get_children(SolTrace::GUI::Data::Entity entity);

    /// Check whether a parent relationship would be valid and acyclic.
    bool can_set_parent(SolTrace::GUI::Data::Entity child,
                        SolTrace::GUI::Data::Entity parent);

    /// Assign an element's parent.
    bool set_parent(SolTrace::GUI::Data::Entity child,
                    SolTrace::GUI::Data::Entity parent);

    /// Make an element top-level.
    bool clear_parent(SolTrace::GUI::Data::Entity child);

    /// Return all user-visible tags in the database.
    QVector<SolTrace::GUI::Data::Entity> get_all_tags();

    /// Create a user-visible tag with a sanitized, unique name.
    SolTrace::GUI::Data::Entity create_tag(QString name);

    /// Return an exact-name visible tag, creating it when absent.
    SolTrace::GUI::Data::Entity ensure_tag(QString name);

    /// Find an exact-name visible tag.
    SolTrace::GUI::Data::Entity find_tag(QString name);

    /// Return the visible tags assigned to an entity.
    QVector<SolTrace::GUI::Data::Entity>
    get_tags(SolTrace::GUI::Data::Entity entity);

    /// Return the entities assigned to a visible tag.
    QVector<SolTrace::GUI::Data::Entity>
    get_tagged(SolTrace::GUI::Data::Entity tag);

    /// Assign an entity to a visible tag.
    bool assign_tag(SolTrace::GUI::Data::Entity entity,
                    SolTrace::GUI::Data::Entity tag);

    /// Remove an entity from a visible tag.
    bool unassign_tag(SolTrace::GUI::Data::Entity entity,
                      SolTrace::GUI::Data::Entity tag);

    /// Delete a visible tag without deleting its members.
    bool delete_tag(SolTrace::GUI::Data::Entity tag);

    /// Check whether an entity is valid in the current database.
    bool valid(SolTrace::GUI::Data::Entity entity);

    /// Get an entity display name.
    QString get_identity(SolTrace::GUI::Data::Entity entity);

    /// Set an entity display name.
    void set_identity(SolTrace::GUI::Data::Entity entity, QString name);

    /// Get whether an entity is hidden in the scene.
    bool get_invisible(SolTrace::GUI::Data::Entity entity);

    /// Set whether an entity is hidden in the scene.
    void set_invisible(SolTrace::GUI::Data::Entity entity, bool invisible);

    /// Get local transform as JSON.
    QJsonObject get_transform(SolTrace::GUI::Data::Entity entity);

    /// Set local transform from JSON.
    void set_transform(SolTrace::GUI::Data::Entity entity,
                       QJsonObject                 transform);

    /// Return all material group entities.
    QVector<SolTrace::GUI::Data::Entity> get_all_materials();

    /// Create a material group.
    SolTrace::GUI::Data::Entity create_material();

    /// Get material optical properties as JSON.
    QJsonObject get_material_properties(SolTrace::GUI::Data::Entity material);

    /// Set material optical properties from JSON.
    void set_material_properties(SolTrace::GUI::Data::Entity material,
                                 QJsonObject                 properties);

    /// Remove a material group.
    void remove_material(SolTrace::GUI::Data::Entity material);

    /// Return all geometry group entities.
    QVector<SolTrace::GUI::Data::Entity> get_all_geometries();

    /// Create a geometry group.
    SolTrace::GUI::Data::Entity create_geometry();

    /// Get geometry surface/aperture properties as JSON.
    QJsonObject get_geometry_properties(SolTrace::GUI::Data::Entity geometry);

    /// Set geometry surface/aperture properties from JSON.
    void set_geometry_properties(SolTrace::GUI::Data::Entity geometry,
                                 QJsonObject                 properties);

    /// Remove a geometry group.
    void remove_geometry(SolTrace::GUI::Data::Entity geometry);

    /// Get the material group assigned to an element.
    SolTrace::GUI::Data::Entity
    get_material_of(SolTrace::GUI::Data::Entity entity);

    /// Assign a material group to an element.
    void set_material_of(SolTrace::GUI::Data::Entity entity,
                         SolTrace::GUI::Data::Entity material);

    /// Get the geometry group assigned to an element.
    SolTrace::GUI::Data::Entity
    get_geometry_of(SolTrace::GUI::Data::Entity entity);

    /// Assign a geometry group to an element.
    void set_geometry_of(SolTrace::GUI::Data::Entity entity,
                         SolTrace::GUI::Data::Entity geometry);

    /// Read a text file relative to the current working directory.
    QString get_text_content(QString relative_path);

    /// Read and parse a JSON file relative to the current working directory.
    QJsonValue get_json_content(QString relative_path);
};

} // namespace SolTrace::GUI::Scripting
