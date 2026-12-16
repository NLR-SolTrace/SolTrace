/**
 * @file virtual_element.hpp
 * @brief Virtual element for non-interacting ray tracking
 *
 * Defines virtual elements that can track rays without optical
 * interaction, useful for coordinate system definitions and ray tracking.
 * Virtual elements allow rays to pass through without reflection,
 * refraction, or absorption, while still recording ray intersections.
 */

#ifndef SOLTRACE_VIRTUAL_ELEMENT_H
#define SOLTRACE_VIRTUAL_ELEMENT_H

#include <stdexcept>

#include "single_element.hpp"

namespace SolTrace::Data {

class VirtualElement : public SingleElement
{
public:
    explicit VirtualElement(ElementKey key);
    VirtualElement(ElementKey key,
        const nlohmann::ordered_json& jnode,
        const OpticalPropertySetResolver& resolve_optics,
        const GeometryResolver& resolve_geometry);
    virtual ~VirtualElement();

    virtual bool is_virtual() const override { return true; }

    //virtual void set_optical_property_set_id(optics_id) override {}
    //virtual optics_id get_optical_property_set_id() const override 
    //{
    //    return opt_id;  // TODO: return identifier saying it's permanent/virtual
    //}
};

class VirtualPlane : public VirtualElement
{
public:
    VirtualPlane(ElementKey key, double x_len, double y_len);
    virtual ~VirtualPlane();

private:
    // The plane's geometry is fixed by the constructor.
    void set_geometry(const GeometryRef&) override
    {
        throw std::logic_error("VirtualPlane geometry cannot be changed");
    }
};

} // namespace SolTrace::Data

#endif
