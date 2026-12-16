
#include "virtual_element.hpp"

namespace SolTrace::Data {


VirtualElement::VirtualElement(ElementKey key)
    : SingleElement(key)
{
    this->set_optical_property_set(virtual_optics());
}

VirtualElement::VirtualElement(ElementKey key,
    const nlohmann::ordered_json& jnode,
    const OpticalPropertySetResolver& resolve_optics,
    const GeometryResolver& resolve_geometry)
    : SingleElement(key, jnode, resolve_optics, resolve_geometry)
{
    this->set_optical_property_set(virtual_optics());
}

VirtualElement::~VirtualElement()
{
}

VirtualPlane::VirtualPlane(ElementKey key, double x_len, double y_len)
    : VirtualElement(key)
{
    Geometry plane("Virtual plane",
                   make_aperture<Rectangle>(x_len, y_len),
                   make_surface<Flat>());
    this->SingleElement::set_geometry(
        this->model_context.find_or_add_geometry(plane, this->model_token));
}

VirtualPlane::~VirtualPlane()
{
}

} // namespace SolTrace::Data
