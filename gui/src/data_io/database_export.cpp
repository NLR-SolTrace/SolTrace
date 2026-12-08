#include "conversion.h"
#include "data/components.h"
#include "data/database.h"
#include "data/database_clone.h"

#include "simulation_data_api.hpp"

#include <unordered_map>
#include <unordered_set>

#include <QDateTime>
#include <QDebug>

namespace SolTrace::GUI::Data {

// TODO: Remove once vector aim export semantics are finalized.
static void install_transform(SD::element_ptr           ptr,
                              TransformComponent const& tf_comp) {

    glm::dvec3 aim  = { };
    double     roll = { };
    quat_to_dir_roll(tf_comp.rotation, aim, roll);

    auto origin = tf_comp.position;
    ptr->set_origin(origin.x, origin.y, origin.z);

    aim = (origin + aim * 100.0);

    ptr->set_aim_vector(aim.x, aim.y, aim.z);

    ptr->set_zrot_radians(roll);
}

static void install_group(SD::element_ptr          ptr,
                          SD::OpticsRef            param,
                          GeometryComponent const& geom_param,
                          std::string const&       geometry_name,
                          SD::SimulationData&      data) {
    ptr->set_geometry(data.find_or_add_geometry(
        SD::Geometry(geometry_name, geom_param.aperture, geom_param.surface)));

    ptr->set_optical_property_set(param);
}

static SD::OpticalPropertySet
with_optical_name(SD::OpticalPropertySet const& optics, QString const& name) {
    nlohmann::ordered_json node;
    optics.write_json(node);
    node["my_name"] = name.toStdString();
    return SD::OpticalPropertySet(node);
}

Support::Result<std::shared_ptr<DatabaseExport>, QString>
Database::export_to_simdata() {
    // Built in place: the elements are created for this model, so it is not
    // moved afterwards.
    auto  data = std::make_shared<SD::SimulationData>();
    auto& ret  = *data;

    auto param_ptr = simulation_parameters_resource.get();
    if (!param_ptr) {
        return QStringLiteral("Internal error: simulation is missing "
                              "simulation parameters resource.");
    }

    ret.get_simulation_parameters() = *param_ptr;

    auto ray_source_ptr = ray_source_resource.get();
    if (!ray_source_ptr) {
        return QStringLiteral("Ray source is not defined for this simulation.");
    }

    ret.add_ray_source(ray_source_ptr->source);

    {
        auto view = m_registry.view<const ElementComponent>();
        if (view->size() == 0) {
            return QStringLiteral("There are no elements in this simulation.");
        }
    }

    std::unordered_map<entt::entity, SD::element_ptr> entity_element_map;

    // Elements are created before their parents are known, so each one is held
    // in a handle until it is attached to a parent or committed.
    std::unordered_map<entt::entity, SD::PendingElement<SD::Element>> pending;
    std::unordered_map<entt::entity, SD::StageElement*> stage_element_map;

    // Reserve all persistent IDs before issuing IDs for new elements or
    // temporary proxy elements.
    auto create = [&](entt::entity e,
                      bool restore_id) -> SD::PendingElement<SD::Element> {
        const auto saved_id     = m_registry.get<ElementComponent>(e).id;
        const bool has_children = !children_of(e).empty();
        const bool is_virtual   = m_registry.all_of<VirtualTagComponent>(e);
        Q_ASSERT(!restore_id || saved_id.has_value());

        if (has_children) {
            if (restore_id) {
                return ret.create_element_with_id<SD::CompositeElement>(
                    *saved_id);
            }
            return ret.create_element<SD::CompositeElement>();
        }
        if (is_virtual) {
            if (restore_id) {
                return ret.create_element_with_id<SD::VirtualElement>(
                    *saved_id);
            }
            return ret.create_element<SD::VirtualElement>();
        }
        if (restore_id) {
            return ret.create_element_with_id<SD::SingleElement>(*saved_id);
        }
        return ret.create_element<SD::SingleElement>();
    };

    auto add_element = [&](entt::entity e, bool restore_id) -> QString {
        try {
            auto handle = create(e, restore_id);
            auto ptr    = handle.get();
            ptr->set_name(name_of(e).toStdString());

            const auto [pending_iter, pending_inserted] =
                pending.emplace(e, std::move(handle));
            Q_ASSERT(pending_inserted);
            (void)pending_iter;

            const auto [element_iter, element_inserted] =
                entity_element_map.emplace(e, std::move(ptr));
            Q_ASSERT(element_inserted);
            (void)element_iter;
        } catch (std::exception const& error) {
            return QStringLiteral("Unable to create GUI element %1: %2")
                .arg(entt::to_integral(e))
                .arg(QString::fromStdString(error.what()));
        }
        return { };
    };

    std::unordered_set<SD::element_id> saved_ids;
    {
        auto view = m_registry.view<const StageWrapperComponent>();
        for (auto const& [e, stage] : view.each()) {
            (void)e;
            if (!saved_ids.insert(stage.id).second) {
                return QStringLiteral(
                           "Multiple GUI elements have the same SolTrace "
                           "element ID: %1.")
                    .arg(stage.id);
            }
        }
    }

    {
        auto view = m_registry.view<const ElementComponent>();
        for (auto const& [e, component] : view.each()) {
            (void)e;
            if (!component.id) continue;
            if (!saved_ids.insert(*component.id).second) {
                return QStringLiteral(
                           "Multiple GUI elements have the same SolTrace "
                           "element ID: %1.")
                    .arg(*component.id);
            }
        }
    }

    {
        auto view = m_registry.view<const StageWrapperComponent>();
        for (auto const& [e, stage] : view.each()) {
            try {
                auto handle =
                    ret.create_element_with_id<SD::StageElement>(stage.id,
                                                                 stage.stage);
                handle->set_name(stage.name.toStdString());
                install_transform(handle.get(), stage.transform);

                auto* stage_element = handle.get().get();
                const auto [pending_iter, pending_inserted] =
                    pending.emplace(e, std::move(handle));
                Q_ASSERT(pending_inserted);
                (void)pending_iter;

                const auto [stage_iter, stage_inserted] =
                    stage_element_map.emplace(e, stage_element);
                Q_ASSERT(stage_inserted);
                (void)stage_iter;
            } catch (std::exception const& error) {
                return QStringLiteral("Unable to create GUI stage %1: %2")
                    .arg(entt::to_integral(e))
                    .arg(QString::fromStdString(error.what()));
            }
        }
    }

    {
        auto view = m_registry.view<const ElementComponent>();
        for (auto const& [e, component] : view.each()) {
            if (!component.id) continue;
            if (auto error = add_element(e, true); !error.isEmpty()) {
                return error;
            }
        }

        for (auto const& [e, component] : view.each()) {
            if (component.id) continue;
            if (auto error = add_element(e, false); !error.isEmpty()) {
                return error;
            }
        }
    }

    {
        auto view = m_registry.view<const TransformComponent>();
        for (auto const& [e, tf] : view.each()) {
            auto const* stage_child =
                m_registry.try_get<StageChildComponent>(e);
            if (!stage_child) {
                install_transform(entity_element_map.at(e), tf);
                continue;
            }

            auto const& stage =
                m_registry.get<StageWrapperComponent>(stage_child->stage);
            const auto inverse_stage_rotation =
                glm::inverse(stage.transform.rotation);
            TransformComponent local_transform {
                .position = inverse_stage_rotation *
                            (tf.position - stage.transform.position),
                .rotation = inverse_stage_rotation * tf.rotation,
            };
            install_transform(entity_element_map.at(e), local_transform);
        }
    }

    {
        auto view =
            m_registry.view<const ElementComponent, const IdentityComponent>();
        for (auto const& [e, element_component, ident] : view.each()) {
            (void)element_component;
            entity_element_map.at(e)->set_name(ident.name.toStdString());
        }
    }

    {
        auto view = m_registry.view<const DisabledComponent>();
        for (auto const& [e] : view.each()) {
            entity_element_map.at(e)->disable();
        }
    }

    std::unordered_map<entt::entity, SD::OpticsRef> prop_map;

    {
        auto view =
            m_registry
                .view<const MaterialGroupComponent, const MaterialComponent>();
        for (auto const& [e, mat_members, mat_data] : view.each()) {
            auto named_optics = with_optical_name(mat_data.optics, name_of(e));
            auto ref = ret.find_or_add_optical_property_set(named_optics);

            prop_map.try_emplace(e, ref);
        }
    }

    std::unordered_map<SD::element_id, entt::entity> proxy_entity_map;

    {
        auto view = m_registry.view<const MaterialGroupMemberComponent,
                                    const GeometryGroupMemberComponent>();
        for (auto const& [e, mat, geom] : view.each()) {

            // get group, we assume this is valid
            auto const& mat_group = prop_map.at(mat.group);
            auto const& geom_group =
                m_registry.get<GeometryComponent>(geom.group);

            auto element = entity_element_map.at(e);

            if (auto ptr = m_registry.try_get<ChildrenComponent>(e); ptr) {
                if (!ptr->children.empty()) {
                    // it has children AND a group component. add a proxy that
                    // will only hold the geometry

                    auto composite =
                        dynamic_cast<SD::CompositeElement*>(element.get());
                    Q_ASSERT(composite);

                    auto n = composite->create_child<SD::SingleElement>();
                    install_group(n,
                                  mat_group,
                                  geom_group,
                                  name_of(geom.group).toStdString(),
                                  ret);
                    proxy_entity_map.emplace(n->get_id(), e);

                    continue;
                }
            }

            // has no children

            install_group(element,
                          mat_group,
                          geom_group,
                          name_of(geom.group).toStdString(),
                          ret);
        }
    }

    {
        auto view = m_registry.view<const ChildrenComponent>();
        for (auto const& [e, children] : view.each()) {

            if (children.children.empty()) continue;

            const auto parent_iter = entity_element_map.find(e);
            auto*      composite =
                parent_iter == entity_element_map.end()
                         ? nullptr
                         : dynamic_cast<SD::CompositeElement*>(
                          parent_iter->second.get());
            if (!composite) {
                return QStringLiteral(
                           "Internal error: element %1 (%2) has children but "
                           "is not a composite element.")
                    .arg(entt::to_integral(e))
                    .arg(name_of(e));
            }

            for (Entity const child : children.children) {
                const auto child_id = entt::to_integral(child.value);

                auto iter = entity_element_map.find(child);
                if (iter == entity_element_map.end()) {
                    return QStringLiteral(
                               "Internal error: child %1 of element %2 (%3) "
                               "is not an element.")
                        .arg(child_id)
                        .arg(entt::to_integral(e))
                        .arg(name_of(e));
                }

                if (iter->second->is_composite()) {
                    return QStringLiteral(
                               "Element %1 (%2) has children and is a child "
                               "of element %3 (%4). Nested groups are only "
                               "supported inside stages.")
                        .arg(child_id)
                        .arg(name_of(child))
                        .arg(entt::to_integral(e))
                        .arg(name_of(e));
                }

                auto pending_iter = pending.find(child);
                const auto status =
                    pending_iter == pending.end()
                        ? SD::ELEMENT_NULL
                        : composite->add_child(std::move(pending_iter->second));
                if (!SD::Element::is_success(status)) {
                    return QStringLiteral(
                               "Internal error: unable to add element %1 (%2) "
                               "to element %3 (%4) (status %5).")
                        .arg(child_id)
                        .arg(name_of(child))
                        .arg(entt::to_integral(e))
                        .arg(name_of(e))
                        .arg(status);
                }
            }
        }
    }

    {
        auto view = m_registry.view<const StageChildComponent>();
        for (auto const& [e, stage_child] : view.each()) {
            auto const stage_iter = stage_element_map.find(stage_child.stage);
            if (stage_iter == stage_element_map.end()) {
                return QStringLiteral(
                    "Internal error: a stage member has no stage wrapper.");
            }

            auto status =
                stage_iter->second->add_child(std::move(pending.at(e)));
            if (!SD::Element::is_success(status)) {
                return QStringLiteral(
                           "Internal error: unable to add element %1 to stage "
                           "%2.")
                    .arg(entt::to_integral(e))
                           .arg(entt::to_integral(stage_child.stage.value));
            }
        }
    }

    {
        auto view = m_registry.view<const StageWrapperComponent>();
        for (auto const& [e, stage] : view.each()) {
            if (!stage.enabled) stage_element_map.at(e)->disable();
        }
    }

    // Install all elements into the sim engine
    for (auto const& iter : entity_element_map) {
        if (m_registry.any_of<ChildOfComponent, StageChildComponent>(
                iter.first)) {
            // Only add top-level elements; composites will add subelements.
            continue;
        }
        auto const& ptr = iter.second;
        try {
            pending.at(iter.first).commit();
        } catch (std::exception const& e) {
            qCritical() << "Unable to export element"
                        << entt::to_integral(iter.first)
                        << iter.second->get_name() << e.what();

            return QStringLiteral(
                       "Internal error: element %1 (%2) could not be "
                       "exported: %3")
                .arg(entt::to_integral(iter.first))
                .arg(name_of(iter.first))
                .arg(QString::fromStdString(e.what()));
        }
    }

    {
        auto view = m_registry.view<const StageWrapperComponent>();
        for (auto const& [e, stage] : view.each()) {
            try {
                pending.at(e).commit();
            } catch (std::exception const& error) {
                qCritical() << "Unable to export stage"
                            << entt::to_integral(e) << error.what();
                return QStringLiteral(
                           "Internal error: stage %1 (%2) could not be "
                           "exported: %3")
                    .arg(entt::to_integral(e))
                    .arg(stage.name)
                    .arg(QString::fromStdString(error.what()));
            }
        }
    }

    std::unordered_map<SD::element_id, entt::entity> entity_rev_map;

    for (auto iter = entity_element_map.begin();
         iter != entity_element_map.end();
         ++iter) {
        const auto id = iter->second->get_id();
        entity_rev_map.emplace(id, iter->first);
        m_registry.get<ElementComponent>(iter->first).id = id;
    }

    {
        auto view = m_registry.view<const StageWrapperComponent>();
        for (auto const& [e, stage] : view.each()) {
            entity_rev_map.emplace(stage.id, e);
        }
    }

    for (const auto& [proxy_id, owner] : proxy_entity_map) {
        entity_rev_map.emplace(proxy_id, owner);
    }

    auto new_name = QString("%1 v%2")
                        .arg(this->name())
                        .arg(QDateTime::currentSecsSinceEpoch());

    auto clone_result =
        clone_database_with_entity_map(*this, new_name, nullptr);

    for (auto& [element_id, entity] : entity_rev_map) {
        auto iter = clone_result.old_to_new_map.find(entity);
        if (iter != clone_result.old_to_new_map.end()) {
            entity = iter->second;
        } else {
            entity = entt::null;
        }
    }

    DatabaseExport export_ret;
    export_ret.data            = std::move(data);
    export_ret.element_map     = std::move(entity_rev_map);
    export_ret.source_database = std::move(clone_result.database);

    return std::make_shared<DatabaseExport>(std::move(export_ret));
}

} // namespace SolTrace::GUI::Data
