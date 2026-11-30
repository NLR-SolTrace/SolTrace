#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <future>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <constants.hpp>
#include <error_distributions.hpp>
#include <mtrand.hpp>
#include <native_runner.hpp>
#include <native_runner_types.hpp>
#include <simulation_data_export.hpp>
#include <simulation_result_export.hpp>
#include <simulation_runner.hpp>
#include <trace_logger.hpp>

#include "common.hpp"
#include "count_absorbed_native.h"

using SolTrace::Runner::RunnerStatus;

using SolTrace::NativeRunner::MTRand;
using SolTrace::NativeRunner::NativeRunner;
using SolTrace::NativeRunner::TRayData;
using SolTrace::NativeRunner::TSystem;

TEST(RandomNumberGenerator, SingleNumberMersenneTwister)
{
    MTRand myrng(1);
    double random_number = myrng.rand();

    EXPECT_NEAR(random_number, 0.13387664401253274, 1e-7);
}

TEST(NativeRunnerTypes, TSun)
{

    SimulationData my_sim;
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    glm::dvec3 spos(1.0, 2.0, 3.0);
    sun->set_position(spos);
    sun->set_shape(SunShape::PILLBOX, -1.0, 1.0, 0.0);
    my_sim.add_ray_source(sun);

    NativeRunner runner;
    runner.setup_sun(&my_sim);
    auto sys = runner.get_system();
    EXPECT_TRUE(is_identical(sys->Sun.Origin, sun->get_position()));
    EXPECT_EQ(sys->Sun.ShapeIndex, SunShape::PILLBOX);
}

// TEST(NativeRunnerTypes, MakeElement)
// {
// }

// TEST(NativeRunnerTypes, MakeStage)
// {
// }

// TEST(NativeRunnerTypes, TElement)
// {
//     // TODO: Implement a test here...

//     // SimulationData my_sim;
//     // // **** Setup Answers **** //
//     // // Origin
//     // glm::dvec3 Origin1(1.0, 2.0, 3.0);
//     // // Corresponding Euler angles in radians
//     // const double a1 = 0.0;
//     // const double b1 = asin(-1.0 / sqrt(3.0));
//     // const double g1 = acos(1.0 / cos(b1) * 1.0 / sqrt(6.0)); // approximately 0.615
//     // // Corresponding aim vector (local z-axis in reference coordinates)
//     // glm::dvec3 aim1(0.0, -1.0 / sqrt(3.0), sqrt(2.0 / 3.0));
//     // vector_add(1.0, Origin1, 1.0, aim1);

//     // // Z-Rotation is the last of the Euler angles but in degrees
//     // const double zrot1 = g1 * 180.0 / PI;

//     // // Origin
//     // glm::dvec3 Origin2(-3.0, 1.0, -5.0);
//     // const double a2 = PI / 4.0;
//     // const double b2 = PI / 6.0;
//     // const double g2 = PI / 3.0;
//     // // Corresponding aim vector (local z-axis in reference coordinates)
//     // glm::dvec3 aim2(sqrt(3.0 / 8.0), 0.5, sqrt(3.0 / 8.0));
//     // vector_add(1.0, Origin2, 1.0, aim2);

//     // // Z-Rotation is the last of the Euler angles but in degrees
//     // const double zrot2 = 60.0;

//     // // **** Setup Elements **** //
//     // auto el = make_element<SingleElement>();
//     // el->set_aperture(make_aperture<Circle>(2.0));
//     // el->set_surface(make_surface<Flat>());
//     // el->set_reference_frame_geometry(Origin1, aim1, zrot1);

//     // auto st = make_stage(0);
//     // st->set_reference_frame_geometry(Origin2, aim2, zrot2);
//     // st->add_element(el);
// }

// TEST(NativeRunnerTypes, TStage)
// {
//     // TODO: Implement test
// }

TEST(TraceLogger, Logging)
{
    SolTrace::NativeRunner::TraceLogger logger;
    logger.error_log("This is a test message to test logging");
    std::stringstream ss;
    logger.print_log(ss);
    EXPECT_GT(ss.str().size(), 0);
}

TEST(NativeRunner, ErrorOnUnsupportedOptions)
{
    NativeRunner runner;
    SimulationData my_sim;

    SimulationParameters &params = my_sim.get_simulation_parameters();
    params.include_optical_errors = true;
    params.include_sun_shape_errors = true;

    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, -5.0, 0.0);
    my_sim.add_ray_source(sun);

    auto mirror = new_element<SingleElement>(my_sim);
    set_element_shape(my_sim, mirror, make_aperture<Rectangle>(10.0, 10.0), make_surface<Flat>());
    SolTrace::Data::OpticalPropertySet mirror_optics(SolTrace::Data::InteractionType::REFLECTION, "Mirror");
    mirror_optics.set_ideal_one_sided_reflector(SolTrace::Data::OpticalSide::Front);

    // An unknown distribution is not valid data, so it is rejected as soon as
    // the optical properties are configured.
    EXPECT_THROW(mirror_optics.set_errors(SolTrace::Data::OpticalSide::Front,
                                          SolTrace::Data::DistributionType::UNKNOWN,
                                          0.0,
                                          0.0),
                 std::invalid_argument);

    // A valid distribution that this runner does not implement is rejected
    // when the simulation is set up.
    mirror_optics.set_errors(SolTrace::Data::OpticalSide::Front,
                             SolTrace::Data::DistributionType::USER_DEFINED,
                             0.0,
                             0.0);
    auto mirror_optics_ref = my_sim.add_optical_property_set(mirror_optics);
    mirror->set_optical_property_set(mirror_optics_ref);

    RunnerStatus sts;
    sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    EXPECT_THROW(runner.setup_simulation(&my_sim), std::invalid_argument);
}


TEST(NativeRunner, SetupReportsOpticsRemovedAfterCommit)
{
    SimulationData sd;

    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sd.add_ray_source(sun);

    SolTrace::Data::OpticalPropertySet mirror_optics(
        SolTrace::Data::InteractionType::REFLECTION, "Mirror");
    mirror_optics.set_ideal_one_sided_reflector(SolTrace::Data::OpticalSide::Front);
    auto optics = sd.add_optical_property_set(mirror_optics);

    auto stage = sd.create_element<StageElement>(0);
    auto mirror = stage->create_child<SingleElement>();
    set_element_shape(sd,
                      mirror,
                      make_aperture<Rectangle>(10.0, 10.0),
                      make_surface<Flat>());
    mirror->set_optical_property_set(optics);
    stage.commit();

    // Removing optics that a registered element uses is allowed, and is
    // reported when a run is set up
    ASSERT_TRUE(sd.remove_optical_property_set(optics.id()));

    NativeRunner runner;
    ASSERT_EQ(runner.initialize(), RunnerStatus::SUCCESS);
    EXPECT_THROW(runner.setup_simulation(&sd), std::invalid_argument);
}


TEST(NativeRunner, SmokeTest)
{
    const unsigned NRAYS = 10;
    NativeRunner runner;
    SimulationData my_sim;

    SimulationParameters &params = my_sim.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = 10 * NRAYS;
    // my_sim.set_number_of_rays(10);
    // my_sim.set_max_rays_traced(100);

    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, -5.0, 0.0);
    my_sim.add_ray_source(sun);

    auto my_st = new_stage(my_sim, 0);
    const int NUM_ELEMENTS = 4;
    double x[NUM_ELEMENTS] = {1.0, 0.0, -1.0, 0.0};
    double y[NUM_ELEMENTS] = {0.0, 1.0, 0.0, -1.0};
    SolTrace::Data::OpticalPropertySet mirror_optics_set(SolTrace::Data::InteractionType::REFLECTION, "SmokeTestOptics");
    mirror_optics_set.set_ideal_reflection(SolTrace::Data::OpticalSide::Both);
    mirror_optics_set.set_reflectivity(SolTrace::Data::OpticalSide::Front, 1.0);
    mirror_optics_set.set_reflectivity(SolTrace::Data::OpticalSide::Back, 1.0);
    mirror_optics_set.set_errors(SolTrace::Data::OpticalSide::Front, SolTrace::Data::DistributionType::GAUSSIAN, 0.0, 0.0);
    mirror_optics_set.set_errors(SolTrace::Data::OpticalSide::Back, SolTrace::Data::DistributionType::GAUSSIAN, 0.0, 0.0);
    auto optics_ref = my_sim.add_optical_property_set(mirror_optics_set);

    for (int k = 0; k < NUM_ELEMENTS; ++k)
    {
        element_ptr el = make_single(my_sim,
                                     SolTrace::Data::make_aperture<Circle>(2.0),
                                     SolTrace::Data::make_surface<Flat>(),
                                     optics_ref);
        el->set_reference_frame_geometry(glm::dvec3(x[k], y[k], 0.0),
                                         glm::dvec3(-x[k], -y[k], 1.0),
                                         0.0);
        attach_child(my_st, el);
    }

    ASSERT_EQ(my_st->get_number_of_elements(), NUM_ELEMENTS);
    register_stage(my_sim, my_st);
    ASSERT_EQ(my_sim.get_number_of_elements(), NUM_ELEMENTS);

    RunnerStatus sts;
    sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&my_sim);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    const TSystem *sys = runner.get_system();
    // sys->AllRayData.Print();
    // const TRayData *ray_data = &(sys->AllRayData);
    sys->RayData.Print();
    const TRayData *ray_data = &(sys->RayData);
    uint_fast64_t num_absorbed = count_absorbed_native(ray_data);
    uint_fast64_t ncreate = count_event_native(ray_data, RayEvent::CREATE);
    uint_fast64_t nexit = count_event_native(ray_data, RayEvent::EXIT);
    size_t n = ray_data->Count();

    std::cout << "Number Created: " << ncreate << std::endl;
    std::cout << "Number Absorbed: " << num_absorbed << std::endl;
    std::cout << "Number Interactions: " << n << std::endl;
    std::cout << "Number Exit: " << nexit << std::endl;

    EXPECT_EQ(ncreate, NRAYS);
    EXPECT_EQ(num_absorbed + nexit, ncreate);
    EXPECT_EQ(num_absorbed + nexit, NRAYS);

    ray_data->Print();

    EXPECT_TRUE(n >= NRAYS);

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    EXPECT_EQ(result.get_number_of_records(), NRAYS);
    for (int_fast64_t idx = 0; idx < result.get_number_of_records(); ++idx)
    {
        const ray_record_ptr rr = result[idx];
        EXPECT_TRUE(rr->get_number_of_interactions() > 0);
    }

    std::cout << "Number of ray records: "
              << result.get_number_of_records()
              << std::endl;
}

TEST(NativeRunner, RaysLaunchedEqualsRequestedAfterRun)
{
    const uint_fast64_t NRAYS = 10;
    NativeRunner runner;
    SimulationData my_sim;

    SimulationParameters &params = my_sim.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = 10 * NRAYS;

    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, -5.0, 0.0);
    my_sim.add_ray_source(sun);

    auto my_st = new_stage(my_sim, 0);
    const int NUM_ELEMENTS = 4;
    double x[NUM_ELEMENTS] = {1.0, 0.0, -1.0, 0.0};
    double y[NUM_ELEMENTS] = {0.0, 1.0, 0.0, -1.0};
    SolTrace::Data::OpticalPropertySet mirror_optics_set(SolTrace::Data::InteractionType::REFLECTION, "RaysLaunchedOptics");
    mirror_optics_set.set_ideal_reflection(SolTrace::Data::OpticalSide::Both);
    mirror_optics_set.set_reflectivity(SolTrace::Data::OpticalSide::Front, 1.0);
    mirror_optics_set.set_reflectivity(SolTrace::Data::OpticalSide::Back, 1.0);
    mirror_optics_set.set_errors(SolTrace::Data::OpticalSide::Front, SolTrace::Data::DistributionType::GAUSSIAN, 0.0, 0.0);
    mirror_optics_set.set_errors(SolTrace::Data::OpticalSide::Back, SolTrace::Data::DistributionType::GAUSSIAN, 0.0, 0.0);
    auto optics_ref = my_sim.add_optical_property_set(mirror_optics_set);
    for (int k = 0; k < NUM_ELEMENTS; ++k)
    {
        element_ptr el = make_single(my_sim,
                                     SolTrace::Data::make_aperture<Circle>(2.0),
                                     SolTrace::Data::make_surface<Flat>(),
                                     optics_ref);
        el->set_reference_frame_geometry(glm::dvec3(x[k], y[k], 0.0),
                                         glm::dvec3(-x[k], -y[k], 1.0),
                                         0.0);
        attach_child(my_st, el);
    }
    register_stage(my_sim, my_st);

    RunnerStatus sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&my_sim);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    // Before running, SunRayCount has not been accumulated yet
    EXPECT_EQ(runner.get_number_rays_launched(), static_cast<uint_fast64_t>(0));

    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    EXPECT_GE(runner.get_number_rays_launched(), NRAYS);
    EXPECT_EQ(runner.get_number_rays_traced(), NRAYS);
}

TEST(NativeRunner, PowerTowerSmokeTest)
{
    SimulationData sd;

    // Sun
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sd.add_ray_source(sun);

    // Absorber -- Flat
    auto absorber = new_element<SingleElement>(sd);
    absorber->set_origin(0.0, 0.0, 10.0);
    absorber->set_aim_vector(0.0, 0.0, 5.0);
    absorber->set_zrot(0.0);
    absorber->compute_coordinate_rotations();
    set_element_shape(sd, absorber, SolTrace::Data::make_aperture<Rectangle>(2.0, 2.0), SolTrace::Data::make_surface<Flat>()); // surface(nullptr)
    SolTrace::Data::OpticalPropertySet absorber_optics(SolTrace::Data::InteractionType::REFLECTION, "Absorber");
    absorber_optics.set_ideal_absorption(SolTrace::Data::OpticalSide::Both);
    auto absorber_optics_ref = sd.add_optical_property_set(absorber_optics);
    absorber->set_optical_property_set(absorber_optics_ref);

    // Make stage 1 -- second stage -- these can be added to SimulationData
    // in any order but should be numbered in the desired order
    auto st1 = new_stage(sd, 1);
    // Origin is initialized to zero but set it explicitly
    st1->set_origin(0.0, 0.0, 0.0);
    // Set aim vector so stage and global coordinates are identical
    st1->set_aim_vector(0.0, 0.0, 1.0);
    // Set z rotation so stage and global coordinates are identical
    st1->set_zrot(0.0);
    // Compute coordinate rotations
    st1->compute_coordinate_rotations();
    attach_child(st1, absorber);
    // Optional -- to help the user identify things

    // Make stage 0 -- this will be the first stage if the runner uses stages
    auto st0 = new_stage(sd, 0);
    st0->set_origin(0.0, 0.0, 0.0);
    st0->set_aim_vector(0.0, 0.0, 1.0);

    glm::dvec3 rvec, svec, avec;
    glm::dvec3 aim, pos;

    const int NUM_ELEMENTS = 10;
    for (int k = 0; k < NUM_ELEMENTS; ++k)
    {
        auto el = new_element<SingleElement>(sd);
        SolTrace::Data::OpticalPropertySet mirror_optics(SolTrace::Data::InteractionType::REFLECTION, "Mirror");
        mirror_optics.set_ideal_one_sided_reflector(SolTrace::Data::OpticalSide::Front);
        mirror_optics.set_ideal_absorption(SolTrace::Data::OpticalSide::Back);
        auto mirror_optics_ref = sd.add_optical_property_set(mirror_optics);
        el->set_optical_property_set(mirror_optics_ref);

        pos = {5 * sin(k * PI * 2.0 / NUM_ELEMENTS), 5 * cos(k * PI * 2.0 / NUM_ELEMENTS), 0.0};
        rvec = glm::normalize(absorber->get_origin_global() - pos);
        svec = glm::normalize(sun->get_position());

        avec = 0.5 * rvec + 0.5 * svec;
        aim = pos + 100.0 * avec;

        el->set_reference_frame_geometry(pos, aim, 0.0);

        set_element_shape(sd, el, SolTrace::Data::make_aperture<Circle>(2.0), SolTrace::Data::make_surface<Flat>());

        attach_child(st0, el);
    }
    EXPECT_EQ(st0->get_number_of_elements(), NUM_ELEMENTS);
    register_stage(sd, st0);
    EXPECT_EQ(sd.get_number_of_elements(), NUM_ELEMENTS);
    register_stage(sd, st1);
    EXPECT_EQ(sd.get_number_of_elements(), NUM_ELEMENTS + 1);

    // Set parameters
    const uint_fast64_t NRAYS = 10000;
    SimulationParameters &params = sd.get_simulation_parameters();
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = params.number_of_rays * 100;
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    params.seed = 12345;

    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    const TSystem *sys = runner.get_system();
    // sys->RayData.Print();
    const TRayData *ray_data = &(sys->RayData);
    uint_fast64_t num_absorbed = count_absorbed_native(ray_data);
    uint_fast64_t ncreate = count_event_native(ray_data, RayEvent::CREATE);
    uint_fast64_t nexit = count_event_native(ray_data, RayEvent::EXIT);
    size_t n = ray_data->Count();

    std::cout << "Number Created: " << ncreate << std::endl;
    std::cout << "Number Absorbed: " << num_absorbed << std::endl;
    std::cout << "Number Interactions: " << n << std::endl;
    std::cout << "Number Exit: " << nexit << std::endl;

    scan_events_native(ray_data);

    EXPECT_EQ(ncreate, NRAYS);
    EXPECT_EQ(num_absorbed + nexit, ncreate);
    EXPECT_EQ(num_absorbed + nexit, NRAYS);

    // ray_data->Print();

    EXPECT_TRUE(n >= NRAYS);
    EXPECT_TRUE(num_absorbed > 0);

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    EXPECT_EQ(result.get_number_of_records(), NRAYS);
    for (int_fast64_t idx = 0; idx < result.get_number_of_records(); ++idx)
    {
        const ray_record_ptr rr = result[idx];
        EXPECT_TRUE(rr->get_number_of_interactions() > 0);
    }

    std::cout << "Number of ray records: "
              << result.get_number_of_records()
              << std::endl;
}

TEST(NativeRunner, SingleRayValidationTest)
{
    const double TOL = 1e-8;

    constexpr double c = 0.09;
    constexpr double R = 1.0 / c;
    constexpr double x = -3.0621423346154577;
    constexpr double y = 5.9286205128611948;
    constexpr double z0 = 15.0;

    double zref = R - sqrt(R * R - (x * x + y * y));
    double z = z0 - zref;

    glm::dvec3 u(0.0, 0.0, -1.0);
    glm::dvec3 v(2.0 * x, 2.0 * y, -2.0 * (z0 - z - R));
    SolTrace::Data::normalize_inplace(v);

    double alpha = glm::dot(u, v);
    glm::dvec3 w = u + (-2.0 * alpha * v);

    SimulationData sd;

    // Set parameters
    const uint_fast64_t NRAYS = 1;
    SimulationParameters &params = sd.get_simulation_parameters();
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = params.number_of_rays * 100;
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    params.seed = 1;

    // Sun
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SolTrace::Data::SunShape::PILLBOX, -1.0, 1.0, 0.0);
    sd.add_ray_source(sun);

    auto sph = new_element<SingleElement>(sd);
    glm::dvec3 origin(0.0, 0.0, z0);
    glm::dvec3 aim(0.0, 0.0, -1.0);
    double zrot = 0.0;
    sph->set_reference_frame_geometry(origin, aim, zrot);
    set_element_shape(sd, sph, SolTrace::Data::make_aperture<Hexagon>(20.0), SolTrace::Data::make_surface<Sphere>(c));
    SolTrace::Data::OpticalPropertySet sphere_optics(SolTrace::Data::InteractionType::REFLECTION, "Sphere");
    sphere_optics.set_ideal_reflection(SolTrace::Data::OpticalSide::Both);
    sphere_optics.set_errors(SolTrace::Data::OpticalSide::Both, SolTrace::Data::DistributionType::NONE, 0.0, 0.0);
    auto sphere_optics_ref = sd.add_optical_property_set(sphere_optics);
    sph->set_optical_property_set(sphere_optics_ref);
    sph->set_name("Sphere");
    register_element(sd, sph);

    auto para = new_element<SingleElement>(sd);
    origin = {0.0, 0.0, -1.0};
    aim = {};
    zrot = 0.0;
    para->set_reference_frame_geometry(origin, aim, zrot);
    set_element_shape(sd, para,
                      SolTrace::Data::make_aperture<Rectangle>(31.0, 31.0),
                      SolTrace::Data::make_surface<Parabola>(0.03, 0.03));
    SolTrace::Data::OpticalPropertySet parabola_optics(SolTrace::Data::InteractionType::REFLECTION, "Parabola");
    parabola_optics.set_ideal_absorption(SolTrace::Data::OpticalSide::Both);
    parabola_optics.set_errors(SolTrace::Data::OpticalSide::Both, SolTrace::Data::DistributionType::NONE, 0.0, 0.0);
    auto parabola_optics_ref = sd.add_optical_property_set(parabola_optics);
    para->set_optical_property_set(parabola_optics_ref);
    para->set_name("Parabola");
    register_element(sd, para);

    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    const TSystem *sys = runner.get_system();
    sys->RayData.Print();
    const TRayData *ray_data = &(sys->RayData);
    size_t n = ray_data->Count();

    // sys->RayData.Print();

    EXPECT_EQ(n, 3);

    glm::dvec3 ipoint, idir;
    int element, stage;
    uint_fast64_t raynum;
    SolTrace::Result::RayEvent rev;
    sys->RayData.Query(0, ipoint, idir, &element, &stage, &raynum, &rev);

    EXPECT_EQ(raynum, 1);
    EXPECT_EQ(rev, SolTrace::Result::RayEvent::CREATE);

    EXPECT_NEAR(ipoint[0], x, TOL);
    EXPECT_NEAR(ipoint[1], y, TOL);
    EXPECT_NEAR(ipoint[2], 10000.0, TOL);

    EXPECT_NEAR(idir[0], u[0], TOL);
    EXPECT_NEAR(idir[1], u[1], TOL);
    EXPECT_NEAR(idir[2], u[2], TOL);

    sys->RayData.Query(1, ipoint, idir, &element, &stage, &raynum, &rev);

    EXPECT_EQ(raynum, 1);
    EXPECT_EQ(rev, SolTrace::Result::RayEvent::REFLECT);

    EXPECT_NEAR(ipoint[0], x, TOL);
    EXPECT_NEAR(ipoint[1], y, TOL);
    EXPECT_NEAR(ipoint[2], z, TOL);

    EXPECT_NEAR(idir[0], w[0], TOL);
    EXPECT_NEAR(idir[1], w[1], TOL);
    EXPECT_NEAR(idir[2], w[2], TOL);
}

TEST(NativeRunner, LegacyFileLoadTest)
{
    std::string project_path = std::string(PROJECT_DIR);
    std::string sample_path = project_path +
                              std::string("/simple_test_case.stinput");

    // Load simulation data from file
    SimulationData sd;
    bool success = sd.import_from_file(sample_path);
    EXPECT_TRUE(success);

    EXPECT_EQ(sd.get_number_of_ray_sources(), 1);
    EXPECT_EQ(sd.get_number_of_elements(), 2);

    // Create and run the native runner
    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
}

TEST(NativeRunner, StatusAndCancelSingleThread)
{
    std::string sample_path = std::string(PROJECT_DIR) +
                              std::string("/Power-tower-surround_singlefacet.stinput");

    SimulationData sd;
    EXPECT_TRUE(sd.import_from_file(sample_path));
    sd.set_number_of_rays(100000);

    NativeRunner runner;
    runner.disable_point_focus();
    runner.disable_power_tower();
    runner.set_number_of_threads(1);
    RunnerStatus sts;
    sts = runner.setup_simulation(&sd);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    auto t0 = std::chrono::high_resolution_clock::now();

    auto fsts = std::async(&NativeRunner::run_simulation, &runner);

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    sts = runner.status_simulation();
    EXPECT_EQ(sts, RunnerStatus::RUNNING);

    double prog;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    sts = runner.status_simulation(&prog);
    EXPECT_EQ(sts, RunnerStatus::RUNNING);
    EXPECT_LE(prog, 1.0);
    EXPECT_GE(prog, 0.0);

    runner.cancel_simulation();
    fsts.wait();

    auto t1 = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> dur = t1 - t0;

    EXPECT_EQ(fsts.get(), RunnerStatus::CANCEL);

    // succeeds in release, fails in some coverage tests
#ifndef NDEBUG
    EXPECT_LT(dur.count(), 10000.0);
#else
    EXPECT_LT(dur.count(), 2000.0);
#endif

    std::cout << "Time for run: " << dur.count() << std::endl;
    std::cout << "Progress before cancel: " << prog << std::endl;
}

TEST(NativeRunner, PowerTowerTest)
{
    // Pulling in path variable from CMake and creating path to .stinput sample file
    std::string sample_path = std::string(PROJECT_DIR) + std::string("/Power-tower-surround_singlefacet.stinput");

    // Create Simuluation Data
    SimulationData sd;

    // Constants
    const uint_fast64_t NRAYS = 10000;
    const double TOL = 1e-4;

    // Read Input File
    bool success = sd.import_from_file(sample_path);
    EXPECT_TRUE(success);
    EXPECT_TRUE(sd.get_number_of_elements() > 0);
    EXPECT_TRUE(sd.get_number_of_ray_sources() > 0);

    std::cout << "Num Elements: " << sd.get_number_of_elements() << std::endl;

    // Parameters
    SimulationParameters &params = sd.get_simulation_parameters();
    params.include_optical_errors = true;
    params.include_sun_shape_errors = true;
    params.max_number_of_rays = NRAYS * 100;
    params.number_of_rays = NRAYS;
    params.seed = 1;

    // Run Ray Trace
    NativeRunner runner;
    runner.enable_point_focus();
    runner.enable_power_tower();
    RunnerStatus sts;
    sts = runner.initialize();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    auto t0 = std::chrono::high_resolution_clock::now();
    sts = runner.run_simulation();
    auto t1 = std::chrono::high_resolution_clock::now();
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);

    std::chrono::duration<double, std::milli> dur = t1 - t0;

    std::cout << "Time: " << dur.count() << " ms" << std::endl;

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    EXPECT_EQ(sts, RunnerStatus::SUCCESS);
    EXPECT_EQ(result.get_number_of_records(), NRAYS);

    element_id absorber_id = 6285;
    int_fast64_t nabsorbed = count_element_event(result, absorber_id, RayEvent::ABSORB);
    int_fast64_t nreflect = count_element_event(result, absorber_id, RayEvent::REFLECT);
    int_fast64_t nevents = nabsorbed + nreflect;

    std::cout << "Total: " << nevents
              << "\nAbsorb: " << nabsorbed << " ("
              << static_cast<double>(nabsorbed) / nevents << ")"
              << "\nReflect: " << nreflect << " ("
              << static_cast<double>(nreflect) / nevents << ")"
              << std::endl;
}

namespace
{
    // Builds a scene with a sun directly overhead (collimated rays along -z
    // once sun-shape errors are disabled) and a single flat mirror tilted by
    // incidence_angle_rad from normal incidence. Since the mirror is flat and
    // every ray travels in the same direction, every ray sees exactly the
    // same, analytically-known incidence angle. Returns the mirror's id.
    element_id build_tilted_mirror_scene(SimulationData &sd,
                                         double incidence_angle_rad,
                                         const std::vector<AngularTablePoint> &reflectivity_table)
    {
        auto sun = SolTrace::Data::make_ray_source<Sun>();
        sun->set_position(0.0, 0.0, 100.0);
        sun->set_shape(SolTrace::Data::SunShape::PILLBOX, -1.0, 1.0, 0.0);
        sd.add_ray_source(sun);

        OpticalPropertySet mirror_optics(InteractionType::REFLECTION, "AngularTableEndToEndOptics");
        mirror_optics.set_errors(OpticalSide::Both, DistributionType::NONE, 0.0, 0.0);
        mirror_optics.set_reflectivity_table(OpticalSide::Front, reflectivity_table);
        auto optics_ref = sd.add_optical_property_set(mirror_optics);

        auto mirror = make_single(sd,
            SolTrace::Data::make_aperture<Circle>(5.0),
            SolTrace::Data::make_surface<Flat>(),
            optics_ref);
        mirror->set_reference_frame_geometry(
            glm::dvec3(0.0, 0.0, 0.0),
            glm::dvec3(std::sin(incidence_angle_rad), 0.0, std::cos(incidence_angle_rad)),
            0.0);

        return register_element(sd, mirror);
    }
} // namespace

TEST(NativeRunner, AngularTableDeterministicallyAbsorbsAtZeroReflectivity)
{
    SimulationData sd;
    SimulationParameters &params = sd.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    const uint_fast64_t NRAYS = 200;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = NRAYS * 10;
    params.seed = 1;

    constexpr double incidence_angle_mrad = 300.0;
    constexpr double incidence_angle_rad = incidence_angle_mrad * 1.0e-3;
    const std::vector<AngularTablePoint> table = {
        {0.0, 1.0}, {incidence_angle_mrad, 0.0}, {1500.0, 1.0}};

    element_id mirror_id = build_tilted_mirror_scene(sd, incidence_angle_rad, table);

    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    ASSERT_EQ(result.get_number_of_records(), NRAYS);

    int_fast64_t nabsorbed = count_element_event(result, mirror_id, RayEvent::ABSORB);
    int_fast64_t nreflect = count_element_event(result, mirror_id, RayEvent::REFLECT);

    EXPECT_EQ(nabsorbed, static_cast<int_fast64_t>(NRAYS));
    EXPECT_EQ(nreflect, 0);
}

TEST(NativeRunner, AngularTableDeterministicallyReflectsAtFullReflectivity)
{
    SimulationData sd;
    SimulationParameters &params = sd.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    const uint_fast64_t NRAYS = 200;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = NRAYS * 10;
    params.seed = 1;

    constexpr double incidence_angle_mrad = 300.0;
    constexpr double incidence_angle_rad = incidence_angle_mrad * 1.0e-3;
    const std::vector<AngularTablePoint> table = {
        {0.0, 0.0}, {incidence_angle_mrad, 1.0}, {1500.0, 0.0}};

    element_id mirror_id = build_tilted_mirror_scene(sd, incidence_angle_rad, table);

    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    ASSERT_EQ(result.get_number_of_records(), NRAYS);

    int_fast64_t nabsorbed = count_element_event(result, mirror_id, RayEvent::ABSORB);
    int_fast64_t nreflect = count_element_event(result, mirror_id, RayEvent::REFLECT);

    EXPECT_EQ(nreflect, static_cast<int_fast64_t>(NRAYS));
    EXPECT_EQ(nabsorbed, 0);
}

TEST(NativeRunner, AngularTableStatisticallyMatchesInteriorReflectivityValue)
{
    SimulationData sd;
    SimulationParameters &params = sd.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    const uint_fast64_t NRAYS = 20000;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = NRAYS * 10;
    params.seed = 1;

    constexpr double incidence_angle_mrad = 300.0;
    constexpr double incidence_angle_rad = incidence_angle_mrad * 1.0e-3;
    constexpr double expected_reflectivity = 0.5;
    const std::vector<AngularTablePoint> table = {
        {0.0, 1.0}, {incidence_angle_mrad, expected_reflectivity}, {1500.0, 1.0}};

    element_id mirror_id = build_tilted_mirror_scene(sd, incidence_angle_rad, table);

    NativeRunner runner;
    RunnerStatus sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&sd);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    SimulationResult result;
    sts = runner.report_simulation(&result, 0);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    ASSERT_EQ(result.get_number_of_records(), NRAYS);

    int_fast64_t nabsorbed = count_element_event(result, mirror_id, RayEvent::ABSORB);
    int_fast64_t nreflect = count_element_event(result, mirror_id, RayEvent::REFLECT);
    int_fast64_t nevents = nabsorbed + nreflect;
    ASSERT_EQ(nevents, static_cast<int_fast64_t>(NRAYS));

    const double reflected_fraction = static_cast<double>(nreflect) / static_cast<double>(nevents);

    // Binomial standard error for N draws of a Bernoulli(expected_reflectivity);
    // a 5-sigma tolerance keeps this from flaking while still being a
    // meaningful check that the table value drives the outcome fraction.
    const double standard_error =
        std::sqrt(expected_reflectivity * (1.0 - expected_reflectivity) / NRAYS);
    const double tolerance = 5.0 * standard_error;

    EXPECT_NEAR(reflected_fraction, expected_reflectivity, tolerance);
}

TEST(NativeRunner, MaxRaysReturnsPartialResults)
{
    // Max generated rays equals the requested hit count. Because some sun
    // rays miss the mirrors, the target cannot be reached before the cap,
    // so the trace should stop early, keep partial results, and report MAXRAYS.
    const uint_fast64_t NRAYS = 1000;
    const uint_fast64_t MAX_RAYS = NRAYS;

    NativeRunner runner;
    runner.set_number_of_threads(1);
    SimulationData my_sim;

    SimulationParameters &params = my_sim.get_simulation_parameters();
    params.include_optical_errors = false;
    params.include_sun_shape_errors = false;
    params.number_of_rays = NRAYS;
    params.max_number_of_rays = MAX_RAYS;
    params.seed = 123;

    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, -5.0, 0.0);
    my_sim.add_ray_source(sun);

    // Four circular mirrors: the sun plane spans their bounding box, but the
    // circles leave gaps, so a fraction of generated rays miss.
    auto my_st = my_sim.create_element<StageElement>(0);
    const int NUM_ELEMENTS = 4;
    double x[NUM_ELEMENTS] = {1.0, 0.0, -1.0, 0.0};
    double y[NUM_ELEMENTS] = {0.0, 1.0, 0.0, -1.0};
    SolTrace::Data::OpticalPropertySet mirror_optics_set(SolTrace::Data::InteractionType::REFLECTION, "MaxRaysOptics");
    mirror_optics_set.set_ideal_reflection(SolTrace::Data::OpticalSide::Both);
    mirror_optics_set.set_errors(SolTrace::Data::OpticalSide::Both, SolTrace::Data::DistributionType::GAUSSIAN, 0.0, 0.0);
    auto optics_ref = my_sim.add_optical_property_set(mirror_optics_set);
    for (int k = 0; k < NUM_ELEMENTS; ++k)
    {
        auto el = my_st->create_child<SingleElement>();
        set_element_shape(my_sim,
                          el,
                          SolTrace::Data::make_aperture<Circle>(2.0),
                          SolTrace::Data::make_surface<Flat>());
        el->set_reference_frame_geometry(glm::dvec3(x[k], y[k], 0.0),
                                         glm::dvec3(-x[k], -y[k], 1.0),
                                         0.0);
        el->set_optical_property_set(optics_ref);
    }
    my_st.commit();

    RunnerStatus sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);
    sts = runner.setup_simulation(&my_sim);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS);

    // Hitting the cap is not an error
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::MAXRAYS);

    // Generation stopped exactly at the cap (1 thread => MAX_RAYS / 1 + 1 budget)
    const uint_fast64_t nlaunched = runner.get_number_rays_launched();
    EXPECT_GE(nlaunched, MAX_RAYS);
    EXPECT_LE(nlaunched, MAX_RAYS + 1);

    // Partial results: some rays hit, but fewer than requested
    const TRayData *ray_data = &(runner.get_system()->RayData);
    const uint_fast64_t ncreate = count_event_native(ray_data, RayEvent::CREATE);
    const uint_fast64_t nabsorbed = count_absorbed_native(ray_data);
    const uint_fast64_t nexit = count_event_native(ray_data, RayEvent::EXIT);

    EXPECT_GT(ncreate, 0u);
    EXPECT_LT(ncreate, NRAYS);
    EXPECT_EQ(runner.get_number_rays_traced(), ncreate);

    // Every created ray was closed out exactly once (no phantom/missing records)
    EXPECT_EQ(nabsorbed + nexit, ncreate);
}

