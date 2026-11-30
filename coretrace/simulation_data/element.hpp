/**
 * @file element.hpp
 * @brief Base element class and element management
 *
 * Defines the base ElementBase class and element management utilities.
 * All optical elements in SolTrace derive from this base class, providing
 * common functionality for positioning, orientation, and optical properties.
 *
 * @defgroup elements Optical Elements
 * @{
 */

#ifndef SOLTRACE_ELEMENT_H
#define SOLTRACE_ELEMENT_H

// #include <memory>
#include <string>

#include <nlohmann/json.hpp>
#include <glm/vec3.hpp>
#include <glm/mat3x3.hpp>

#include "constants.hpp"
#include "container.hpp"
#include "element_id.hpp"
#include "geometry.hpp"
#include "model_context.hpp"
#include "optical_properties.hpp"
#include "ray_source.hpp"


namespace SolTrace::Data {

// Forward declaration of the Element class so we can define ElementContainer
class Element;

using ElementContainer = Container<element_id, Element>;
using element_ptr = ElementContainer::value_pointer;

class Element
{
public:
  static bool is_success(element_id id)
  {
    return id >= 0;
  }

  Element() {};
  virtual ~Element() {};

  // Accessors for any element
  /// @brief Disable the element for ray tracing
  virtual void disable() const = 0;
  /// @brief Enable the element for ray tracing
  virtual void enable() const = 0;
  /// @brief Check whether element is enabled/disabled
  /// @return true if enabled, false otherwise
  virtual bool is_enabled() const = 0;

  /// @brief Check whether the element is a CompositeElement
  /// @return true if CompositeElement, false otherwise
  virtual bool is_composite() const = 0;
  /// @brief Check whether the element is a SingleElement
  /// @return true if SingleElement, false otherwise
  virtual bool is_single() const = 0;
  /// @brief Check whether this element is a StageElement
  /// @return true if StageElement, false otherwise
  virtual bool is_stage() const = 0;
  /// @brief Check whether the element is a VirtualElement
  /// @return true if VirtualElement, false otherwise
  virtual bool is_virtual() const = 0;
  virtual void mark_virtual() const = 0;
  virtual void unmark_virtual() const = 0;

  /// @brief Get the element id, which is assigned when the element is created
  ///        and never changes
  /// @return id of the element (1 or greater)
  virtual element_id get_id() const = 0;

  /// @brief Get the group number this element belongs to
  /// @return Group number
  virtual int32_t get_group() const = 0;

  /**
   * @brief Get the stage number this element belongs to
   * @return Stage number
   */
  virtual int_fast64_t get_stage() = 0;

  /**
   * @brief Get the parent this element belongs to
   * @return parent element ptr
   */
  virtual Element* get_reference_element() const = 0;

  /**
   * @brief Get the element name
   * @return Reference to element name string
   */
  virtual const std::string &get_name() const = 0;

  /**
   * @brief Set the element name
   * @param name New name for the element
   */
  virtual void set_name(const std::string &name) = 0;

  /****************************************************************************
   * NOTE: For all coordinate functions below, the term "reference coordinates"
   * means the coordinate frame immediately above this elements. If Element
   * is a subelement of a CompositeElement the reference coordinates are the
   * CompositeElements even if that CompositeElement is then stored in a stage.
   ***************************************************************************/

  /**
   * @brief Get origin position in reference coordinates
   * @return Origin position vector in reference frame
   */
  virtual glm::dvec3 get_origin_ref() const = 0;

  /**
   * @brief Get origin position in stage coordinates
   * @return Origin position vector in stage frame
   */
  virtual glm::dvec3 get_origin_stage() const = 0;

  /**
   * @brief Get origin position in global coordinates
   * @return Origin position vector in global frame
   */
  virtual glm::dvec3 get_origin_global() const = 0;

  /**
   * @brief Set origin position (always relative to reference coordinates)
   * @param origin New origin position vector
   */
  virtual void set_origin(const glm::dvec3 &) = 0;

  /**
   * @brief Set origin position (always relative to reference coordinates)
   * @param x X coordinate
   * @param y Y coordinate
   * @param z Z coordinate
   */
  virtual void set_origin(double, double, double) = 0;

  // virtual const glm::dvec3 &get_global_origin() const = 0;
  // virtual void set_global_origin(const glm::dvec3 &) = 0;

  /**
   * @brief Get aim vector in reference coordinates
   * @return Aim direction vector in reference frame
   */
  virtual glm::dvec3 get_aim_vector_ref() const = 0;
  virtual glm::dvec3 get_aim_vector_stage() const = 0;
  virtual glm::dvec3 get_aim_vector_global() const = 0;
  // Always the aim vector with respect the reference coordinates
  virtual void set_aim_vector(const glm::dvec3 &) = 0;
  virtual void set_aim_vector(double, double, double) = 0;
  // Always the Euler angles with respect the reference coordinates
  virtual const glm::dvec3 &get_euler_angles() const = 0;
  // Always the ZRot with respect to the reference coordinates
  virtual double get_zrot() const = 0;
  virtual void set_zrot(double) = 0;
  virtual double get_zrot_radians() const = 0;
  virtual void set_zrot_radians(double) = 0;

  virtual glm::dmat3 get_reference_to_local() const = 0;
  virtual glm::dmat3 get_stage_to_local() const = 0;
  virtual glm::dmat3 get_global_to_local() const = 0;
  virtual glm::dmat3 get_local_to_reference() const = 0;
  virtual glm::dmat3 get_local_to_stage() const = 0;
  virtual glm::dmat3 get_local_to_global() const = 0;

  // virtual const glm::dvec3 &get_upper_bounding_box() const = 0;
  // virtual const glm::dvec3 &get_lower_bounding_box() const = 0;

  // Geometry is shared and may only be inspected through const shortcuts.
  virtual GeometryRef get_geometry() const = 0;
  virtual geometry_id get_geometry_id() const = 0;
  virtual const_aperture_ptr get_aperture() const = 0;
  virtual const_surface_ptr get_surface() const = 0;
  virtual void set_geometry(const GeometryRef&) = 0;

  // virtual const OpticalProperties &get_optical_properties() const = 0;
  // virtual void set_optical_properties(const OpticalProperties &) = 0;

  virtual optics_id get_optical_property_set_id() const = 0;
  virtual std::shared_ptr<const OpticalPropertySet> get_optical_property_set() const = 0;
  virtual void set_optical_property_set(const OpticsRef& optics) = 0;

  // Accessors for CompositeElements
  virtual uint_fast64_t get_number_of_elements() const = 0;
  // virtual ElementContainer::iterator get_iterator() = 0;
  // virtual ElementContainer::const_iterator get_const_iterator() = 0;
  // virtual bool is_at_end(ElementContainer::iterator iter) = 0;
  // virtual bool is_at_end(ElementContainer::const_iterator iter) = 0;

  // Coordinate transformation routines
  virtual int set_reference_frame_geometry(const glm::dvec3 &origin,
                                           const glm::dvec3 &aim,
                                           double zrot) = 0;

  /****************************************************************
   * These are point coordinate conversion routines. They convert a point
   * from one coordinate system to another. Assumes that the element
   * hierarchy is set and that `compute_coordinate_rotations` has been
   * called.
   ****************************************************************/

  // Convert `ref` to local coordinates and store the result in `local`
  virtual int convert_reference_to_local(glm::dvec3 &local,
                                         const glm::dvec3 &ref) = 0;
  // Convert `stage` to local coordinates and store the result in `local`
  virtual int convert_stage_to_local(glm::dvec3 &local,
                                     const glm::dvec3 &stage) = 0;
  // Convert `global` to local coordinates and store the result in `local`
  virtual int convert_global_to_local(glm::dvec3 &local,
                                      const glm::dvec3 &global) = 0;
  // Convert `local` to reference coordinates and store the result in `ref`
  virtual int convert_local_to_reference(glm::dvec3 &ref,
                                         const glm::dvec3 &local) = 0;
  // Convert `local` to stage coordinates and store the result in `stage`
  virtual int convert_local_to_stage(glm::dvec3 &stage,
                                     const glm::dvec3 &local) = 0;
  // Convert `local` to global coordinates and store the result in `global`
  virtual int convert_local_to_global(glm::dvec3 &global,
                                      const glm::dvec3 &local) = 0;

  // Convert global coordinates to reference coordinates
  virtual int convert_global_to_reference(glm::dvec3 &ref,
                                          const glm::dvec3 &global) = 0;
  // Convert reference coordinates to global
  virtual int convert_reference_to_global(glm::dvec3 &global,
                                          const glm::dvec3 &ref) = 0;

  /****************************************************************
   * These are vector coordinate conversion routines. They convert a
   * vector (i.e. origin is always the same) from one coordinate
   * system to another. Assumes that the element hierarchy is set
   * and that `compute_coordinate_rotations` has been called.
   ****************************************************************/

  // Convert `ref` to local coordinates and store the result in `local`
  virtual int convert_vector_reference_to_local(glm::dvec3 &local,
                                                const glm::dvec3 &ref) = 0;
  // Convert `stage` to local coordinates and store the result in `local`
  virtual int convert_vector_stage_to_local(glm::dvec3 &local,
                                            const glm::dvec3 &stage) = 0;
  // Convert `global` to local coordinates and store the result in `local`
  virtual int convert_vector_global_to_local(glm::dvec3 &local,
                                             const glm::dvec3 &global) = 0;
  // Convert `local` to reference coordinates and store the result in `ref`
  virtual int convert_vector_local_to_reference(glm::dvec3 &ref,
                                                const glm::dvec3 &local) = 0;
  // Convert `local` to stage coordinates and store the result in `stage`
  virtual int convert_vector_local_to_stage(glm::dvec3 &stage,
                                            const glm::dvec3 &local) = 0;
  // Convert `local` to global coordinates and store the result in `global`
  virtual int convert_vector_local_to_global(glm::dvec3 &global,
                                             const glm::dvec3 &local) = 0;

  // Convert global coordinates to reference coordinates
  virtual int convert_vector_global_to_reference(glm::dvec3 &ref,
                                                 const glm::dvec3 &global) = 0;
  // Convert reference coordinates to global
  virtual int convert_vector_reference_to_global(glm::dvec3 &global,
                                                 const glm::dvec3 &ref) = 0;

  // Other routines
  // Computes necessary coordinate transformation data. Expects
  // that the element hierarchy is set above this element.
  virtual int compute_coordinate_rotations() = 0;

  // WARNING: The below Accessors should be used with EXTREME caution!!!
  // These are used by other classes to set things up correctly and
  // not meant for the casual user. You have been warned!

  virtual void set_reference_element(Element *reference) = 0;
  virtual void set_stage(int_fast64_t stage) = 0;

  // WARNING: The below Accessors should be used with care. They set
  // values that are set automatically -- these are here just in case...
  virtual void set_euler_angles(const glm::dvec3 &) = 0;
  virtual void set_euler_angles(double, double, double) = 0;
  virtual void set_reference_to_local(const glm::dmat3 &) = 0;
  virtual void set_local_to_reference(const glm::dmat3 &) = 0;

  // Check that all required fields have been set
  virtual void enforce_user_fields_set() const = 0;

  // Write element to json node
  virtual void write_json(nlohmann::ordered_json& jnode) const = 0;

  virtual void write_common_json(nlohmann::ordered_json& jnode) const = 0;

  // Check if element has parent elements
  virtual bool is_top_level() = 0;

protected:
  // virtual int set_bounding_box() = 0;

private:
};

class ElementBase : public Element
{
public:
  // Only a ModelContext can make an ElementKey, so an element cannot be built
  // without a model. Use SimulationData::create_element or
  // CompositeElement::create_child.
  explicit ElementBase(ElementKey key);
  ElementBase(ElementKey key, const nlohmann::ordered_json& jnode);
  virtual ~ElementBase();

  // Copying would duplicate the element's ID
  ElementBase(const ElementBase &) = delete;
  ElementBase &operator=(const ElementBase &) = delete;

  virtual inline void disable() const override { this->active = false; }
  virtual inline void enable() const override { this->active = true; }
  virtual bool is_enabled() const override { return this->active; }

  virtual bool is_composite() const override { return false; }
  virtual bool is_single() const override { return false; }
  virtual bool is_stage() const override { return false; }

  virtual bool is_virtual() const override { return this->virtual_flag; }
  virtual void mark_virtual() const override {this->virtual_flag = true;}
  virtual void unmark_virtual() const override {this->virtual_flag = false;}

  // virtual ElementContainer::iterator get_iterator();
  // virtual ElementContainer::const_iterator get_const_iterator();
  // virtual bool is_at_end(ElementContainer::iterator iter) { return true; }
  // virtual bool is_at_end(ElementContainer::const_iterator iter) { return true; }
  virtual void set_reference_element(Element *reference) override
  {
    this->reference_element = reference;
  }
  virtual Element* get_reference_element() const override
  {
      return reference_element;
  }

  virtual uint_fast64_t get_number_of_elements() const override { return 1; }

  virtual element_id get_id() const override { return this->my_id; }

  /// @brief Identity of the model this element was created for
  const ModelToken &get_model_token() const { return this->model_token; }

  virtual int32_t get_group() const override { return -2; }

  virtual int_fast64_t get_stage() override { return this->stage; }
  virtual void set_stage(int_fast64_t stage) override { this->stage = stage; }

  virtual const std::string &get_name() const override
  {
    return this->my_name;
  }
  virtual void set_name(const std::string &name) override
  {
    this->my_name = name;
  }

  virtual glm::dvec3 get_origin_ref() const override { return this->origin; }
  virtual glm::dvec3 get_origin_stage() const override;
  virtual glm::dvec3 get_origin_global() const override;
  virtual void set_origin(const glm::dvec3 &point) override
  {
    this->coordinates_initialized = false;
    this->origin = point;
    return;
  }
  virtual void set_origin(double x, double y, double z) override
  {
    this->coordinates_initialized = false;
    this->origin = {x, y, z};
    return;
  }
  virtual glm::dvec3 get_aim_vector_ref() const override { return this->aim; }
  virtual glm::dvec3 get_aim_vector_stage() const override;
  virtual glm::dvec3 get_aim_vector_global() const override;
  virtual void set_aim_vector(const glm::dvec3 &direction) override
  {
    this->coordinates_initialized = false;
    this->aim = direction;
    return;
  }
  virtual void set_aim_vector(double x, double y, double z) override
  {
    this->coordinates_initialized = false;
    this->aim = {x, y, z};
    return;
  }
  virtual const glm::dvec3 &get_euler_angles() const override
  {
    return this->euler_angles;
  }
  // virtual void set_euler_angles(const glm::dvec3 &angles)
  // {
  //   this->euler_angles = angles;
  //   return;
  // }
  virtual double get_zrot() const override { return this->zrot; }
  virtual void set_zrot(double rot) override
  {
    this->coordinates_initialized = false;
    this->zrot = rot;
    return;
  }

  virtual double get_zrot_radians() const override
  {
    return this->zrot * PI / 180.0;
  }
  virtual void set_zrot_radians(double zrad) override
  {
    this->coordinates_initialized = false;
    this->zrot = zrad * 180.0 / PI;
    return;
  }

  virtual glm::dmat3 get_reference_to_local() const override;
  virtual glm::dmat3 get_stage_to_local() const override;
  virtual glm::dmat3 get_global_to_local() const override;
  virtual glm::dmat3 get_local_to_reference() const override;
  virtual glm::dmat3 get_local_to_stage() const override;
  virtual glm::dmat3 get_local_to_global() const override;

  virtual int compute_coordinate_rotations() override;
  virtual int set_reference_frame_geometry(const glm::dvec3 &origin,
                                           const glm::dvec3 &aim,
                                           double zrot) override;

  // Convert `ref` to local coordinates and store the result in `local`
  virtual int convert_reference_to_local(glm::dvec3 &local,
                                         const glm::dvec3 &ref) override;
  // Convert `stage` to local coordinates and store the result in `local`
  virtual int convert_stage_to_local(glm::dvec3 &local,
                                     const glm::dvec3 &stage) override;
  // Convert `global` to local coordinates and store the result in `local`
  virtual int convert_global_to_local(glm::dvec3 &local,
                                      const glm::dvec3 &global) override;
  // Convert `local` to reference coordinates and store the result in `ref`
  virtual int convert_local_to_reference(glm::dvec3 &ref,
                                         const glm::dvec3 &local) override;
  // Convert `local` to stage coordinates and store the result in `stage`
  virtual int convert_local_to_stage(glm::dvec3 &stage,
                                     const glm::dvec3 &local) override;
  // Convert `local` to global coordinates and store the result in `global`
  virtual int convert_local_to_global(glm::dvec3 &global,
                                      const glm::dvec3 &local) override;

  // Convert global coordinates to reference coordinates
  virtual int convert_global_to_reference(glm::dvec3 &ref,
                                          const glm::dvec3 &global) override;
  // Convert reference coordinates to global
  virtual int convert_reference_to_global(glm::dvec3 &global,
                                          const glm::dvec3 &ref) override;

  // Convert `ref` to local coordinates and store the result in `local`
  virtual int convert_vector_reference_to_local(glm::dvec3 &local,
                                                const glm::dvec3 &ref) override;
  // Convert `stage` to local coordinates and store the result in `local`
  virtual int convert_vector_stage_to_local(glm::dvec3 &local,
                                            const glm::dvec3 &stage) override;
  // Convert `global` to local coordinates and store the result in `local`
  virtual int convert_vector_global_to_local(glm::dvec3 &local,
                                             const glm::dvec3 &global) override;
  // Convert `local` to reference coordinates and store the result in `ref`
  virtual int convert_vector_local_to_reference(glm::dvec3 &ref,
                                                const glm::dvec3 &local) override;
  // Convert `local` to stage coordinates and store the result in `stage`
  virtual int convert_vector_local_to_stage(glm::dvec3 &stage,
                                            const glm::dvec3 &local) override;
  // Convert `local` to global coordinates and store the result in `global`
  virtual int convert_vector_local_to_global(glm::dvec3 &global,
                                             const glm::dvec3 &local) override;

  // Convert global coordinates to reference coordinates
  virtual int convert_vector_global_to_reference(glm::dvec3 &ref,
                                                 const glm::dvec3 &global) override;
  // Convert reference coordinates to global
  virtual int convert_vector_reference_to_global(glm::dvec3 &global,
                                                 const glm::dvec3 &ref) override;

  // WARNING: The below Accessors should be used with care. They set
  // values that are set automatically -- these are here just in case...
  virtual void set_euler_angles(const glm::dvec3 &ea) override
  {
    this->euler_angles = ea;
  }
  virtual void set_euler_angles(double alpha, double beta, double gamma) override
  {
    this->euler_angles = {alpha, beta, gamma};
  }
  virtual void set_reference_to_local(const glm::dmat3 &rtol) override
  {
    this->reference_to_local = rtol;
  }
  virtual void set_local_to_reference(const glm::dmat3 &ltor) override
  {
    this->local_to_reference = ltor;
  }

  virtual void enforce_user_fields_set() const override;

  virtual void write_common_json(nlohmann::ordered_json& jnode) const override;

  virtual bool is_top_level() override
  {
      return this->reference_element == nullptr;
  }

protected:
  std::string make_geometry_name(const std::string &template_type,
                                 const std::string &part) const;
  GeometryRef create_shared_geometry(const std::string &name,
                                     aperture_ptr aperture,
                                     surface_ptr surface) const;

  // TODO: Do these need to be mutable?
  mutable bool active;
  mutable bool virtual_flag;
  const element_id my_id;

  // The model this element was created for, used to create children
  ModelContext model_context;
  ModelToken model_token;

  bool coordinates_initialized;

  int_fast64_t stage;
  std::string my_name;

  // Location of the origin in the reference coordinate system
  glm::dvec3 origin;
  // Aim vector of element--aligns with the local (positive) z-axis
  glm::dvec3 aim;
  // Rotation about the aim vector to set local x and y axes in degrees (ugh!)
  double zrot;

  glm::dvec3 euler_angles;

  glm::dmat3 reference_to_local;
  glm::dmat3 local_to_reference;

  // element_ptr reference_element;
  Element *reference_element; // todo: this is a raw pointer, probably shouldn't be

private:
  // static ElementContainer empty_container;
};

// using element_ptr = typename std::shared_ptr<Element>;
// using ElementContainer = std::map<element_id, element_ptr>;

} // namespace SolTrace::Data

/**
 * @}
 */

#endif
