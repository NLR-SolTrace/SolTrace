#include "conversion.h"
#include "data/components.h"
#include "data/database.h"
#include "data_io/database_notification.h"
#include "support/math_utility.h"

#include <algorithm>
#include <unordered_map>
#include <utility>
#include <vector>

#define GLM_ENABLE_EXPERIMENTAL 1
#include <glm/gtx/io.hpp>

#include <QDebug>

namespace SolTrace::GUI::Data {

TransformComponent extract_tf(SD::Element const& e) {
    auto pos = e.get_origin_ref();

    auto aim = e.get_aim_vector_ref();

    aim = glm::normalize(aim - pos);

    auto quat = dir_roll_to_quat(aim, e.get_zrot_radians());
    (void)quat;

    // TODO: Verify transform conversion against SolTrace coordinate
    // conventions.
    auto quat2 = glm::quat_cast(e.get_local_to_reference());

    return TransformComponent { .position = pos, .rotation = quat2 };
}

TransformComponent extract_tf_stage(SD::Element const& e) {
    auto pos = e.get_origin_stage();

    auto aim = e.get_aim_vector_stage();

    aim = glm::normalize(aim - pos);

    auto quat = dir_roll_to_quat(aim, e.get_zrot_radians());
    (void)quat;

    auto quat2 = glm::quat_cast(e.get_local_to_reference());

    return TransformComponent { .position = pos, .rotation = quat2 };
}

// =============================================================================

struct MaterialMap {
    std::unordered_map<std::shared_ptr<const SD::OpticalPropertySet>,
                       entt::entity>
        map;
};

static void import_optics(
    Database&                                           reg,
    entt::entity                                        entity,
    SD::Element const&                                  item,
    MaterialMap&                                        material_groups,
    std::vector<std::pair<SD::Geometry, entt::entity>>& geometry_groups,
    size_t&                                             material_group_counter,
    size_t& geometry_group_counter) {

    auto& registry = reg.as_registry();

    auto property_sptr = item.get_optical_property_set();

    // If it has no optical data, skip importing optics.
    if (!property_sptr and !item.get_aperture() and !item.get_surface()) {
        // does not have geometry.
        qDebug() << "Skipping optics on" << entt::to_integral(entity);
        return;
    }

    // It should have all or nothing
    if (!property_sptr or !item.get_aperture() or !item.get_surface()) {

        emplace_patch<ImportErrorComponent>(reg, entity, [](auto& c) {
            c.reason += "Missing aperture and surface";
        });
        qWarning() << "Entity" << entt::to_integral(entity)
                   << "missing surface properties";
        return;
    }

    // auto local_mat = MaterialComponent {
    //     .optics_front = *item.get_front_optical_properties(),
    //     .optics_back  = *item.get_back_optical_properties(),
    // };

    auto geometry_ref = item.get_geometry();
    auto geometry     = geometry_ref.get();
    if (!geometry) {
        emplace_patch<ImportErrorComponent>(
            reg, entity, [](auto& c) { c.reason += "Missing geometry"; });
        return;
    }

    SD::Geometry local_geometry(geometry->get_name(),
                                item.get_aperture()->make_copy(),
                                item.get_surface()->make_copy());
    auto         local_geom = GeometryComponent {
        .aperture = local_geometry.get_mutable_aperture(),
        .surface  = local_geometry.get_mutable_surface(),
    };

    if (auto group = material_groups.map.find(property_sptr);
        group != material_groups.map.end()) {
        // we have such a group

        reg.assign_material(entity, group->second);

    } else {
        // no such group

        auto new_group_params = MaterialComponent { *property_sptr };

        auto new_group = MaterialGroupComponent { };

        auto group_entity = reg.create();

        registry.emplace<MaterialGroupComponent>(group_entity, new_group);
        registry.emplace<MaterialComponent>(group_entity, new_group_params);
        auto material_name = QString::fromStdString(property_sptr->get_name());
        if (material_name.isEmpty()) {
            material_name = QString("Material %1").arg(material_group_counter);
        }

        registry.emplace<IdentityComponent>(
            group_entity, IdentityComponent { .name = material_name });

        material_group_counter++;

        material_groups.map.try_emplace(property_sptr, group_entity);

        reg.assign_material(entity, group_entity);
    }

    auto group = std::find_if(
        geometry_groups.begin(), geometry_groups.end(), [&](auto const& entry) {
            return entry.first == local_geometry;
        });
    if (group != geometry_groups.end()) {
        // we have such a group

        reg.assign_geometry(entity, group->second);

    } else {
        // no such group

        auto new_group_params = local_geom;

        auto new_group = GeometryGroupComponent { };

        auto group_entity = reg.create();

        registry.emplace<GeometryGroupComponent>(group_entity, new_group);
        registry.emplace<GeometryComponent>(group_entity, new_group_params);
        auto geometry_name = QString::fromStdString(local_geometry.get_name());
        if (geometry_name.isEmpty()) {
            geometry_name = QString("Geometry %1").arg(geometry_group_counter);
        }
        registry.emplace<IdentityComponent>(group_entity,
                                            IdentityComponent {
                                                .name = geometry_name,
                                            });

        geometry_group_counter++;

        geometry_groups.emplace_back(local_geometry, group_entity);

        reg.assign_geometry(entity, group_entity);
    }
}

void Database::import(SD::SimulationData& data, bool legacy_import) {

    // Assuming we are not re-using registries, which we are not for the moment
    auto imported_tag = create_tag("imported", true);

    std::unordered_map<SD::element_id, entt::entity> element_to_entity;

    auto get_or_create_entity = [&](SD::Element* ptr) -> entt::entity {
        if (!ptr) return entt::null;
        const auto id = ptr->get_id();

        if (auto eiter = element_to_entity.find(id);
            eiter != element_to_entity.end()) {
            return eiter->second;
        } else {
            auto ent              = m_registry.create();
            element_to_entity[id] = ent;

            m_registry.emplace<ElementComponent>(ent,
                                                 ElementComponent { .id = id });

            assign_tag(ent, imported_tag);

            return ent;
        }
    };

    // MAP MAY NOT BE RE-USED!
    MaterialMap                                        material_groups;
    std::vector<std::pair<SD::Geometry, entt::entity>> geometry_groups;

    size_t material_group_counter = 0;
    size_t geometry_group_counter = 0;

    for (auto iter = data.get_iterator(); !data.is_at_end(iter); ++iter) {
        auto const& element = *(iter->second);

        if (element.is_stage()) {
            // Retain the wrapper without exposing a separate GUI element.
            auto c = std::dynamic_pointer_cast<SD::StageElement>(iter->second);

            TransformComponent stage_tf = extract_tf(element);
            auto              stage_entity = m_registry.create();
            m_registry.emplace<StageWrapperComponent>(
                stage_entity,
                StageWrapperComponent {
                    .id        = element.get_id(),
                    .name      = QString::fromStdString(element.get_name()),
                    .stage     = c->get_stage(),
                    .enabled   = element.is_enabled(),
                    .transform = stage_tf,
                });

            for (auto iter = c->get_const_iterator(); !c->is_at_end(iter);
                 ++iter) {

                auto child_ent = get_or_create_entity(iter->second.get());

                m_registry.emplace<StageChildComponent>(
                    child_ent,
                    StageChildComponent {
                        .stage     = Entity(stage_entity),
                        .transform = extract_tf_stage(*iter->second),
                    });
            }

            // Flatten stage members for the GUI; metadata restores the wrapper
            // on export.
            continue;
        }

        entt::entity ent = get_or_create_entity(iter->second.get());

        if (!m_registry.valid(ent)) {
            qWarning() << "Unable to mirror element" << &element;
        }

        // auto position = element.get_origin_ref();

        // auto rotation = convert(element.get_local_to_reference());

        m_registry.emplace<TransformComponent>(ent, extract_tf(element));

        if (!element.get_name().empty()) {

            // for legacy, sometimes the name is just a number

            auto name = QString::fromStdString(element.get_name());

            bool ok = false;

            name.toLong(&ok);

            if (legacy_import && ok) {
                // Legacy numeric names are not descriptive; add context when
                // possible.

                auto id = element.get_id();

                name = QStringLiteral("Element %1").arg(id);
            }

            m_registry.emplace<IdentityComponent>(ent, name);
        }

        if (!element.is_enabled()) {
            m_registry.emplace<DisabledComponent>(ent);
        }

        if (element.is_virtual()) {
            qDebug() << "Adding virtual tag to " << ent;
            m_registry.emplace<VirtualTagComponent>(ent);
        }

        if (element.is_composite()) {
            auto& c = *static_cast<SD::CompositeElement const*>(&element);

            for (auto iter = c.get_const_iterator(); !c.is_at_end(iter);
                 ++iter) {

                auto child_ent = get_or_create_entity(iter->second.get());

                if (m_registry.any_of<ChildOfComponent>(child_ent)) {
                    // Multiple parents indicate invalid hierarchy input.
                    throw std::runtime_error("Multiple parents for element");
                }

                set_parent(child_ent, ent);
            }
        }

        import_optics(*this,
                      ent,
                      element,
                      material_groups,
                      geometry_groups,
                      material_group_counter,
                      geometry_group_counter);
    }

    {
        // burn in globals from a stage

        auto view = m_registry.view<StageChildComponent const>();

        for (auto const& [e, stage_child] : view.each()) {
            auto const& stage =
                m_registry.get<StageWrapperComponent>(stage_child.stage);
            auto new_pos =
                stage.transform.position +
                stage.transform.rotation * stage_child.transform.position;
            auto new_rot =
                stage.transform.rotation * stage_child.transform.rotation;

            m_registry.emplace_or_replace<TransformComponent>(
                e,
                TransformComponent {
                    .position = new_pos,
                    .rotation = new_rot,
                });
        }
    }

    ray_source_resource.set(RaySourceResource {
        .source = data.get_ray_source(),
    });

    simulation_parameters_resource.set(data.get_simulation_parameters());

    qInfo() << "Imported" << this->m_registry.view<ElementComponent>()->size()
            << "elements";

    qInfo() << "Imported"
            << this->m_registry.view<MaterialGroupComponent>()->size()
            << "materials";
    qInfo() << "Imported"
            << this->m_registry.view<GeometryGroupComponent>()->size()
            << "geometries";
}

} // namespace SolTrace::GUI::Data
