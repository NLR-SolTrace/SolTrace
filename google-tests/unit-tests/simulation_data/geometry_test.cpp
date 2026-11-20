#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <geometry.hpp>
#include <simulation_data_export.hpp>

namespace
{

class CircleOnlyFlat : public SolTrace::Data::Flat
{
public:
    void validate_with(const SolTrace::Data::Aperture &aperture) const override
    {
        if (dynamic_cast<const SolTrace::Data::Circle *>(&aperture) == nullptr)
        {
            throw std::invalid_argument("CircleOnlyFlat requires a circle");
        }
    }
};

class FlatOnlyCircle : public SolTrace::Data::Circle
{
public:
    using Circle::Circle;

    void validate_with(const SolTrace::Data::Surface &surface) const override
    {
        if (dynamic_cast<const SolTrace::Data::Flat *>(&surface) == nullptr)
        {
            throw std::invalid_argument("FlatOnlyCircle requires a flat surface");
        }
    }
};

} // namespace

TEST(Geometry, ApertureEqualityCoversEveryImplementedSubtype)
{
    using namespace SolTrace::Data;
    const std::vector<aperture_ptr> apertures = {
        make_aperture<Annulus>(1.0, 2.0, 180.0),
        make_aperture<Circle>(2.0),
        make_aperture<EquilateralTriangle>(2.0),
        make_aperture<Hexagon>(2.0),
        make_aperture<Rectangle>(2.0, 3.0, -1.0, -1.5),
        make_aperture<IrregularTriangle>(0.0, 0.0, 2.0, 0.0, 0.0, 2.0),
        make_aperture<IrregularQuadrilateral>(
            0.0, 0.0, 2.0, 0.0, 2.0, 2.0, 0.0, 2.0)};

    for (const auto &aperture : apertures)
    {
        const auto copy = aperture->make_copy();
        EXPECT_TRUE(aperture->equals(*copy));
    }

    EXPECT_FALSE(apertures[0]->equals(*apertures[1]));
    EXPECT_FALSE(apertures[1]->equals(*make_aperture<Circle>(3.0)));
    EXPECT_FALSE(apertures[2]->equals(
        *make_aperture<EquilateralTriangle>(3.0)));
    EXPECT_FALSE(apertures[3]->equals(*make_aperture<Hexagon>(3.0)));
    EXPECT_FALSE(apertures[4]->equals(
        *make_aperture<Rectangle>(2.0, 3.0, -2.0, -1.5)));
    EXPECT_FALSE(apertures[5]->equals(
        *make_aperture<IrregularTriangle>(0.0, 0.0, 3.0, 0.0, 0.0, 2.0)));
    EXPECT_FALSE(apertures[6]->equals(*make_aperture<IrregularQuadrilateral>(
        0.0, 0.0, 3.0, 0.0, 2.0, 2.0, 0.0, 2.0)));
}

TEST(Geometry, SurfaceEqualityCoversEveryImplementedSubtype)
{
    using namespace SolTrace::Data;
    const std::vector<surface_ptr> surfaces = {
        make_surface<Cone>(30.0),
        make_surface<Cylinder>(2.0),
        make_surface<Flat>(),
        make_surface<Parabola>(0.5, 0.25),
        make_surface<Sphere>(0.5)};

    for (const auto &surface : surfaces)
    {
        const auto copy = surface->make_copy();
        EXPECT_TRUE(surface->equals(*copy));
    }

    EXPECT_FALSE(surfaces[0]->equals(*make_surface<Cone>(31.0)));
    EXPECT_FALSE(surfaces[1]->equals(*make_surface<Cylinder>(3.0)));
    EXPECT_FALSE(surfaces[2]->equals(*make_surface<Cone>(30.0)));
    EXPECT_FALSE(surfaces[2]->equals(*make_surface<CircleOnlyFlat>()));
    EXPECT_FALSE(surfaces[3]->equals(*make_surface<Parabola>(0.5, 0.3)));
    EXPECT_FALSE(surfaces[4]->equals(*make_surface<Sphere>(0.6)));
}

TEST(Geometry, CopiesAreDeepAndEqualityIncludesNameAndShape)
{
    using namespace SolTrace::Data;
    auto aperture = make_aperture<Circle>(2.0);
    auto surface = make_surface<Flat>();
    Geometry original("facet", aperture, surface);
    Geometry copy = original;

    aperture->diameter = 4.0;
    EXPECT_EQ(std::dynamic_pointer_cast<const Circle>(original.get_aperture())
                  ->diameter,
              4.0);
    EXPECT_EQ(std::dynamic_pointer_cast<const Circle>(copy.get_aperture())
                  ->diameter,
              2.0);
    EXPECT_FALSE(original == copy);
    const Geometry same("facet", make_aperture<Circle>(2.0),
                        make_surface<Flat>());
    EXPECT_TRUE(copy == same);
    EXPECT_FALSE(copy == Geometry("other", make_aperture<Circle>(2.0),
                                  make_surface<Flat>()));
    EXPECT_FALSE(copy == Geometry("facet", make_aperture<Circle>(3.0),
                                  make_surface<Flat>()));
    EXPECT_FALSE(make_aperture<FlatOnlyCircle>(2.0)->equals(
        *make_aperture<Circle>(2.0)));
}

TEST(Geometry, ValidationRejectsCylinderWithNonRectangle)
{
    using namespace SolTrace::Data;
    try
    {
        Geometry invalid("receiver", make_aperture<Circle>(2.0),
                         make_surface<Cylinder>(1.0));
        FAIL() << "expected invalid cylinder geometry";
    }
    catch (const std::invalid_argument &error)
    {
        const std::string message = error.what();
        EXPECT_NE(message.find("receiver"), std::string::npos);
        EXPECT_NE(message.find("Circle"), std::string::npos);
        EXPECT_NE(message.find("Cylinder"), std::string::npos);
    }

    Geometry valid("trough", make_aperture<Rectangle>(2.0, 4.0),
                   make_surface<Cylinder>(1.0));
    EXPECT_NO_THROW(valid.validate());

    EXPECT_THROW(valid.set_aperture(make_aperture<Circle>(2.0)),
                 std::invalid_argument);
    EXPECT_TRUE(valid.get_surface()->my_type == SurfaceType::CYLINDER);
    EXPECT_TRUE(valid.get_aperture()->my_type == ApertureType::RECTANGLE);
}

TEST(Geometry, ValidationRunsBothExtensionHooks)
{
    using namespace SolTrace::Data;
    EXPECT_NO_THROW(Geometry("circle", make_aperture<Circle>(2.0),
                             make_surface<CircleOnlyFlat>()));

    try
    {
        Geometry invalid("rectangle", make_aperture<Rectangle>(2.0, 3.0),
                         make_surface<CircleOnlyFlat>());
        FAIL() << "expected custom pairing validation";
    }
    catch (const std::invalid_argument &error)
    {
        const std::string message = error.what();
        EXPECT_NE(message.find("rectangle"), std::string::npos);
        EXPECT_NE(message.find("Rectangle"), std::string::npos);
        EXPECT_NE(message.find("Flat"), std::string::npos);
        EXPECT_NE(message.find("CircleOnlyFlat requires a circle"),
                  std::string::npos);
    }

    EXPECT_THROW(Geometry("flat", make_aperture<FlatOnlyCircle>(2.0),
                          make_surface<Cone>(30.0)),
                 std::invalid_argument);
}

TEST(Geometry, RegistryOwnsCopiesAndExpiresRemovedReferences)
{
    using namespace SolTrace::Data;
    SimulationData sd;
    Geometry geometry("facet", make_aperture<Circle>(2.0),
                      make_surface<Flat>());

    auto first = sd.add_geometry(geometry);
    auto equal = sd.find_or_add_geometry(geometry);
    auto second = sd.add_geometry(geometry);
    EXPECT_EQ(first.id(), 0);
    EXPECT_EQ(equal.id(), first.id());
    EXPECT_EQ(second.id(), 1);
    EXPECT_EQ(sd.get_number_of_geometries(), 2);

    const auto held = first.get();
    ASSERT_NE(held, nullptr);
    auto caller_aperture =
        std::dynamic_pointer_cast<Circle>(geometry.get_mutable_aperture());
    ASSERT_NE(caller_aperture, nullptr);
    caller_aperture->diameter = 4.0;
    EXPECT_EQ(std::dynamic_pointer_cast<const Circle>(first.get()->get_aperture())
                  ->diameter,
              2.0);
    ASSERT_TRUE(sd.remove_geometry(first.id()));
    EXPECT_FALSE(first.valid());
    EXPECT_FALSE(sd.get_geometry(first.id()).valid());
    EXPECT_EQ(sd.get_number_of_geometries(), 1);

    auto replacement = sd.find_or_add_geometry(geometry);
    EXPECT_EQ(replacement.id(), 2);
    EXPECT_FALSE(first.valid());
}

TEST(Geometry, MutableAccessAndClearFollowResourceRegistryRules)
{
    using namespace SolTrace::Data;
    SimulationData sd;
    auto geometry = sd.add_geometry(
        Geometry("facet", make_aperture<Circle>(2.0),
                 make_surface<Flat>()));

    auto *mutable_geometry = sd.get_mutable_geometry(geometry.id());
    ASSERT_NE(mutable_geometry, nullptr);
    mutable_geometry->set_name("changed");
    EXPECT_EQ(geometry.get()->get_name(), "changed");
    EXPECT_EQ(sd.get_mutable_geometry(99), nullptr);

    sd.clear_geometries();
    EXPECT_FALSE(geometry.valid());
    EXPECT_EQ(sd.add_geometry(Geometry("next", make_aperture<Circle>(1.0),
                                       make_surface<Flat>()))
                  .id(),
              1);

    sd.clear();
    EXPECT_EQ(sd.add_geometry(Geometry("fresh", make_aperture<Circle>(1.0),
                                       make_surface<Flat>()))
                  .id(),
              0);
}

TEST(Geometry, JsonRoundTripPreservesNameAndShape)
{
    using namespace SolTrace::Data;
    Geometry source("facet", make_aperture<Rectangle>(2.0, 3.0, -1.0, -1.5),
                    make_surface<Parabola>(0.5, 0.25));
    nlohmann::ordered_json json;
    source.write_json(json);

    Geometry loaded(json);
    EXPECT_TRUE(source == loaded);
}

