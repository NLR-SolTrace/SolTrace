#include "geometry.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace SolTrace::Data
{

Geometry::Geometry(std::string name,
                   aperture_ptr aperture,
                   surface_ptr surface)
    : name_(std::move(name)),
      aperture_(std::move(aperture)),
      surface_(std::move(surface))
{
    this->validate();
}

Geometry::Geometry(const nlohmann::ordered_json &jnode)
    : Geometry(jnode.at("my_name").get<std::string>(),
               Aperture::make_aperture_from_json(jnode.at("aperture")),
               make_surface_from_json(jnode.at("surface")))
{
}

Geometry::Geometry(const Geometry &other)
    : name_(other.name_),
      aperture_(other.aperture_ == nullptr ? nullptr
                                           : other.aperture_->make_copy()),
      surface_(other.surface_ == nullptr ? nullptr
                                         : other.surface_->make_copy())
{
}

Geometry &Geometry::operator=(const Geometry &other)
{
    if (this != &other)
    {
        auto aperture = other.aperture_ == nullptr
                            ? nullptr
                            : other.aperture_->make_copy();
        auto surface = other.surface_ == nullptr
                           ? nullptr
                           : other.surface_->make_copy();
        this->name_ = other.name_;
        this->aperture_ = std::move(aperture);
        this->surface_ = std::move(surface);
    }
    return *this;
}

void Geometry::set_name(std::string name)
{
    if (name.empty())
    {
        throw std::invalid_argument("Geometry name must not be empty");
    }
    this->name_ = std::move(name);
}

void Geometry::set_aperture(aperture_ptr aperture)
{
    validate_pair(this->name_, aperture.get(), this->surface_.get());
    this->aperture_ = std::move(aperture);
}

void Geometry::set_surface(surface_ptr surface)
{
    validate_pair(this->name_, this->aperture_.get(), surface.get());
    this->surface_ = std::move(surface);
}

void Geometry::validate() const
{
    validate_pair(this->name_, this->aperture_.get(), this->surface_.get());
}

void Geometry::validate_pair(const std::string &name,
                             const Aperture *aperture,
                             const Surface *surface)
{
    if (name.empty())
    {
        throw std::invalid_argument("Geometry name must not be empty");
    }
    if (aperture == nullptr || surface == nullptr)
    {
        std::stringstream ss;
        ss << "Geometry \"" << name << "\" ("
           << (aperture == nullptr ? "missing" : aperture->get_type_string())
           << " aperture, "
           << (surface == nullptr ? "missing" : surface->get_type_string())
           << " surface) is incomplete.";
        throw std::invalid_argument(ss.str());
    }

    try
    {
        surface->validate_with(*aperture);
        aperture->validate_with(*surface);
    }
    catch (const std::invalid_argument &error)
    {
        std::stringstream ss;
        ss << "Geometry \"" << name << "\" ("
           << aperture->get_type_string() << " aperture, "
           << surface->get_type_string() << " surface): " << error.what();
        throw std::invalid_argument(ss.str());
    }
}

void Geometry::write_json(nlohmann::ordered_json &jnode) const
{
    nlohmann::ordered_json japerture;
    nlohmann::ordered_json jsurface;
    this->aperture_->write_json(japerture);
    this->surface_->write_json(jsurface);
    jnode["my_name"] = this->name_;
    jnode["aperture"] = std::move(japerture);
    jnode["surface"] = std::move(jsurface);
}

bool Geometry::operator==(const Geometry &other) const
{
    return this->name_ == other.name_ &&
           this->aperture_ != nullptr && other.aperture_ != nullptr &&
           this->surface_ != nullptr && other.surface_ != nullptr &&
           this->aperture_->equals(*other.aperture_) &&
           this->surface_->equals(*other.surface_);
}

} // namespace SolTrace::Data
