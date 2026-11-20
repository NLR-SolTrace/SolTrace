/**
 * @file geometry.hpp
 * @brief A named aperture and surface shared by model elements
 */

#ifndef SOLTRACE_GEOMETRY_H
#define SOLTRACE_GEOMETRY_H

#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "aperture.hpp"
#include "resource_registry.hpp"
#include "surface.hpp"

namespace SolTrace::Data
{

class Geometry
{
public:
    Geometry(std::string name, aperture_ptr aperture, surface_ptr surface);
    explicit Geometry(const nlohmann::ordered_json &jnode);
    Geometry(const Geometry &other);
    Geometry &operator=(const Geometry &other);

    const std::string &get_name() const { return this->name_; }
    std::shared_ptr<const Aperture> get_aperture() const
    {
        return this->aperture_;
    }
    std::shared_ptr<const Surface> get_surface() const
    {
        return this->surface_;
    }

    void set_name(std::string name);
    void set_aperture(aperture_ptr aperture);
    void set_surface(surface_ptr surface);

    aperture_ptr get_mutable_aperture() { return this->aperture_; }
    surface_ptr get_mutable_surface() { return this->surface_; }

    void validate() const;
    void write_json(nlohmann::ordered_json &jnode) const;

    bool operator==(const Geometry &other) const;
    bool operator!=(const Geometry &other) const
    {
        return !(*this == other);
    }

private:
    static void validate_pair(const std::string &name,
                              const Aperture *aperture,
                              const Surface *surface);

    std::string name_;
    aperture_ptr aperture_;
    surface_ptr surface_;
};

using geometry_id = resource_id;
using GeometryRef = ResourceRef<Geometry>;
using GeometryRegistry = ResourceRegistry<Geometry>;
using GeometryContainer = GeometryRegistry::container_type;

} // namespace SolTrace::Data

#endif
