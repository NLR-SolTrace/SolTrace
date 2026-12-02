#include "components.h"
#include "sun.hpp"
#include <QtGui/qmatrix4x4.h>
#include <stdexcept>

namespace SolTrace::GUI::Data {

glm::dmat4 TransformComponent::as_matrix() const {
    glm::dmat4 m { 1.0 };

    m = glm::translate(m, position);
    m = m * glm::mat4_cast(rotation);

    return m;
}

glm::dmat4 GlobalTransformComponent::as_matrix() const {
    glm::dmat4 m { 1.0 };

    m = glm::translate(m, position);
    m = m * glm::mat4_cast(rotation);

    return m;
}

GlobalTransformComponent
GlobalTransformComponent::compute_for(entt::registry const& reg,
                                      entt::entity          entity) {

    GlobalTransformComponent out;
    out.position = glm::dvec3 { 0.0 };
    out.rotation = glm::dquat { 1.0, 0.0, 0.0, 0.0 };

    entt::entity current = entity;

    while (current != entt::null) {
        if (auto* t = reg.try_get<TransformComponent>(current)) {
            // apply current local, then whatever accumulated so
            // far.
            out.position = t->position + t->rotation * out.position;
            out.rotation = t->rotation * out.rotation;
        }

        if (auto* child_of = reg.try_get<ChildOfComponent>(current)) {
            current = child_of->parent;

            if (auto* global = reg.try_get<GlobalTransformComponent>(current)) {
                out.position =
                    global->position + global->rotation * out.position;
                out.rotation = global->rotation * out.rotation;
                break;
            }
        } else {
            break;
        }
    }

    return out;
}

namespace {

bool is_equal(SD::aperture_ptr const& a, SD::aperture_ptr const& b) {
    if (!a || !b) return a == b;
    return a->equals(*b);
}

bool is_equal(SD::surface_ptr const& a, SD::surface_ptr const& b) {
    if (!a || !b) return a == b;
    return a->equals(*b);
}

} // namespace

bool MaterialComponent::operator==(
    SolTrace::GUI::Data::MaterialComponent const& b) const {
    return optics == b.optics;
}

RaySourceResource RaySourceResource::clone() const {
    if (!source) { return { .source = { }, .type = type }; }

    if (auto sun = std::dynamic_pointer_cast<SD::Sun>(source)) {
        std::vector<double> user_angle;
        std::vector<double> user_intensity;
        sun->get_user_data(user_angle, user_intensity);

        auto copy = SD::make_ray_source<SD::Sun>();
        copy->set_position(sun->get_position());
        copy->set_shape(sun->get_shape(),
                        sun->get_sigma(),
                        sun->get_half_width(),
                        sun->get_circumsolar_ratio(),
                        user_angle,
                        user_intensity);

        return { .source = copy, .type = type };
    }

    throw std::runtime_error("Unsupported ray source type in clone()");
}

DatabaseNameResource DatabaseNameResource::clone() const {
    return DatabaseNameResource {
        .name = this->name,
    };
}

GeometryComponent GeometryComponent::clone() const {
    GeometryComponent copy;

    if (aperture) { copy.aperture = aperture->make_copy(); }

    if (surface) {
        nlohmann::ordered_json node;
        surface->write_json(node);
        copy.surface = SD::make_surface_from_json(node);
    }

    return copy;
}

bool GeometryComponent::operator==(
    SolTrace::GUI::Data::GeometryComponent const& b) const {
    return is_equal(aperture, b.aperture) and is_equal(surface, b.surface);
}


} // namespace SolTrace::GUI::Data
