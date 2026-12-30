#include "scene_models/surface_parameter_model.h"
#include "editing/apertureeditor.h"
#include "support/enummodel.h"

#include <magic_enum/magic_enum.hpp>

#include <QtMath>

#include <algorithm>

namespace SolTrace::GUI::Data {

namespace {

QVector<SurfaceParameter> make_parameters_for(SD::SurfaceType type) {
    QVector<SurfaceParameter> ret;

    switch (type) {
    case SD::CONE:
        ret = {
            {
                .name    = SurfaceParameterModel::tr("Half angle (deg)"),
                .content = M_PI / 4.0,
                .min     = 0.0,
                .max     = M_PI / 2.0,
                .type    = AngleSurfaceParameter,
            },
        };
        break;
    case SD::CYLINDER:
        ret = {
            {
                .name    = SurfaceParameterModel::tr("Vertex curvature"),
                .content = 1.0,
                .min     = 0.0,
            },
        };
        break;
    case SD::FLAT: break;
    case SD::PARABOLA:
        ret = {
            { .name    = SurfaceParameterModel::tr("Vertex curvature X"),
              .content = 1.0 },
            { .name    = SurfaceParameterModel::tr("Vertex curvature Y"),
              .content = 1.0 },
        };
        break;
    case SD::SPHERE:
        ret = {
            { .name    = SurfaceParameterModel::tr("Vertex curvature"),
              .content = 1.0 },
        };
        break;
    case SD::HYPER:
    case SD::GENERAL_SPENCER_MURTY:
    case SD::TORUS:
    case SD::SURFACE_UNKNOWN: break;
    }

    return ret;
}

std::vector<double>
factory_arguments_for(SD::SurfaceType                  type,
                      QVector<SurfaceParameter> const& records) {
    std::vector<double> ret;

    switch (type) {
    case SD::CONE:
    case SD::CYLINDER:
    case SD::SPHERE:
    case SD::PARABOLA:
        ret.reserve(records.size());
        for (auto const& record : records) {
            ret.push_back(record.content);
        }
        break;
    case SD::FLAT:
    case SD::HYPER:
    case SD::GENERAL_SPENCER_MURTY:
    case SD::TORUS:
    case SD::SURFACE_UNKNOWN: break;
    }

    return ret;
}

} // namespace

SurfaceParameterModel::SurfaceParameterModel(QObject* parent)
    : StructTableModel(parent),
      m_surface_type_model(
          new Support::EnumModel<SD::SurfaceType,
                                 SD::SurfaceType::CONE,
                                 SD::SurfaceType::HYPER,
                                 SD::SurfaceType::GENERAL_SPENCER_MURTY,
                                 SD::SurfaceType::TORUS,
                                 SD::SurfaceType::SURFACE_UNKNOWN>(
              this,
              [](SD::SurfaceType type) {
                  switch (type) {
                  case SD::CYLINDER:
                      return SurfaceParameterModel::tr("Cylinder");
                  case SD::FLAT: return SurfaceParameterModel::tr("Flat");
                  case SD::PARABOLA:
                      return SurfaceParameterModel::tr("Parabola");
                  case SD::SPHERE: return SurfaceParameterModel::tr("Sphere");
                  default: return QString();
                  }
              })) {

    connect(this,
            &SurfaceParameterModel::dataChanged,
            this,
            &SurfaceParameterModel::updated);

    connect(this,
            &SurfaceParameterModel::dataChanged,
            this,
            [this](auto const&, auto const&, auto const&) {
                if (!database()) return;

                database()->geometry_parameters.try_patch(
                    m_current_group, [this](GeometryComponent& params) {
                        if (params.surface) { write_back(params.surface); }
                    });
            });

    connect(this,
            &SurfaceParameterModel::surface_kind_changed,
            this,
            &SurfaceParameterModel::updated);

    connect(this,
            &SurfaceParameterModel::surface_kind_changed,
            this,
            &SurfaceParameterModel::surf_changed);
}

void SurfaceParameterModel::set(Database* database, entt::entity group) {
    observe(database);
    m_current_group = group;

    parameters_changed(group);
}

void SurfaceParameterModel::set_new_database_connections(Database* ptr) {
    add_connection(connect(ptr->geometry_parameters.self(),
                           &ComponentAPIBase::changed,
                           this,
                           &SurfaceParameterModel::parameters_changed));
}

void SurfaceParameterModel::parameters_changed(entt::entity e) {
    if (!this->database()) return;
    if (m_current_group != e) return;

    auto* params = database()->geometry_parameters.get(m_current_group);
    if (!params) return;

    auto new_surf = SD::SurfaceType::FLAT;

    if (params->surface) {
        new_surf = params->surface->my_type;
        set_from(*params->surface);
    } else {
        set_for(new_surf);
    }

    m_syncing_from_database = true;
    set_surface_kind(static_cast<qint32>(new_surf));
    m_syncing_from_database = false;
}

void SurfaceParameterModel::set_for(SD::SurfaceType type) {
    this->reset(make_parameters_for(type));
}

void SurfaceParameterModel::set_from(SD::Surface const& surface) {
    auto ret = make_parameters_for(surface.my_type);

    switch (surface.my_type) {
    case SD::CONE: {
        auto const* ptr = dynamic_cast<SD::Cone const*>(&surface);
        if (!ptr) break;
        ret[0].content = ptr->half_angle;
        break;
    }
    case SD::CYLINDER: {
        auto const* ptr = dynamic_cast<SD::Cylinder const*>(&surface);
        if (!ptr) break;
        ret[0].content = ptr->radius == 0.0 ? 0.0 : 1.0 / ptr->radius;
        break;
    }
    case SD::FLAT: break;
    case SD::PARABOLA: {
        auto const* ptr = dynamic_cast<SD::Parabola const*>(&surface);
        if (!ptr) break;
        ret[0].content = ptr->vertex_curv_x;
        ret[1].content = ptr->vertex_curv_y;
        break;
    }
    case SD::SPHERE: {
        auto const* ptr = dynamic_cast<SD::Sphere const*>(&surface);
        if (!ptr) break;
        ret[0].content = ptr->vertex_curv;
        break;
    }
    case SD::HYPER:
    case SD::GENERAL_SPENCER_MURTY:
    case SD::TORUS:
    case SD::SURFACE_UNKNOWN: break;
    }

    this->reset(ret);
}

void SurfaceParameterModel::write_back(SD::surface_ptr& surface) const {
    switch (surface->my_type) {
    case SD::CONE: {
        auto* ptr = dynamic_cast<SD::Cone*>(surface.get());
        if (!ptr || m_records.isEmpty()) break;
        ptr->half_angle = m_records[0].content;
        break;
    }
    case SD::CYLINDER: {
        auto* ptr = dynamic_cast<SD::Cylinder*>(surface.get());
        if (!ptr || m_records.isEmpty()) break;
        ptr->radius =
            m_records[0].content == 0.0 ? 0.0 : 1.0 / m_records[0].content;
        break;
    }
    case SD::FLAT: break;
    case SD::PARABOLA: {
        auto* ptr = dynamic_cast<SD::Parabola*>(surface.get());
        if (!ptr || m_records.size() < 2) break;
        auto const curvature_x = m_records[0].content;
        auto const curvature_y = m_records[1].content;
        if (curvature_x == 0.0 && curvature_y == 0.0) {
            surface = SD::make_surface<SD::Flat>();
        } else {
            ptr->vertex_curv_x = curvature_x;
            ptr->vertex_curv_y = curvature_y;
        }
        break;
    }
    case SD::SPHERE: {
        auto* ptr = dynamic_cast<SD::Sphere*>(surface.get());
        if (!ptr || m_records.isEmpty()) break;
        ptr->vertex_curv = m_records[0].content;
        break;
    }
    case SD::HYPER:
    case SD::GENERAL_SPENCER_MURTY:
    case SD::TORUS:
    case SD::SURFACE_UNKNOWN: break;
    }
}

void SurfaceParameterModel::make_new_surface(SD::SurfaceType type) {
    if (!database()) return;

    set_for(type);

    auto replacement = SD::make_surface_from_type(
        type, factory_arguments_for(type, m_records));

    if (!replacement) {
        parameters_changed(m_current_group);
        return;
    }

    database()->geometry_parameters.try_patch(
        m_current_group, [&](GeometryComponent& params) {
            params.surface = replacement;

            auto valid_apertures =
                ApertureParameterModel::valid_apertures_for_surf(type);
            auto aperture_is_valid =
                params.aperture &&
                std::find(valid_apertures.begin(),
                          valid_apertures.end(),
                          params.aperture->my_type) != valid_apertures.end();

            if (!aperture_is_valid) {
                params.aperture = SD::Aperture::make_aperture_from_type(
                    SD::ApertureType::RECTANGLE, { 1.0, 1.0 });
            }

            if (type == SD::SurfaceType::CYLINDER) {
                auto* cylinder =
                    dynamic_cast<SD::Cylinder*>(params.surface.get());
                auto* rectangle =
                    dynamic_cast<SD::Rectangle*>(params.aperture.get());
                if (cylinder && rectangle) {
                    rectangle->set_x_coord(-cylinder->radius);
                    rectangle->set_x_length(2.0 * cylinder->radius);
                }
            }
        });
}

void SurfaceParameterModel::surf_changed() {
    if (m_syncing_from_database) return;

    auto new_surf = static_cast<SD::SurfaceType>(surface_kind());
    if (!magic_enum::enum_contains(new_surf)) {
        new_surf = SD::SurfaceType::SURFACE_UNKNOWN;
    }

    set_surface_kind(static_cast<qint32>(new_surf));
    make_new_surface(new_surf);
}

} // namespace SolTrace::GUI::Data
