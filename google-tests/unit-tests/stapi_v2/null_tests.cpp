#include <gtest/gtest.h>

#include "../../../api/stapi_abi.h"
#include "across_builds.hpp"

TEST(NullTests, NoDataSetUp)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        st_context_v2_t pcxt;
        st_return_t code = st_create_context(&pcxt, nullptr);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        EXPECT_NE(pcxt, nullptr);

        // if nothing is set up, returns runner setup error
        code = st_sim_setup(pcxt, t, nullptr);
        ASSERT_EQ(code, st_return_code::ST_RC_RUNNER_SETUP_ERROR);

        // smoke test that context can still run after set up error
        std::string root = load_json();
        code = st_read_input_json(pcxt, root.c_str());
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        
        code = st_sim_setup(pcxt, t, nullptr);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        
        code = st_sim_run_v2(pcxt);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        
        code = st_sim_report(pcxt, st_runner_statistics::ST_RS_GROUPED_COUNTS);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
    });
}

TEST(NullTests, NoSunSetUp)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        st_context_v2_t pcxt;
        st_return_t code = st_create_context(&pcxt, nullptr);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        EXPECT_NE(pcxt, nullptr);
    
        // set up parameters
        st_sim_rays(pcxt, 1000, 10000);
        st_sim_seed(pcxt, 608);
        st_sim_errors(pcxt, false, false);
        
        // skip setting up sun
        // args_sun sun_args = { 0, 0, 0, 1000, 4.65, 'p' };
        // st_add_sun(pcxt, &sun_args, nullptr, nullptr);
        
        // set up absorber
        uint_fast64_t abs_opt_id;
        args_optical_properties_set abs_set = { "absorber", 1.1, 1.1, 2 };
        args_optical_properties_face abs_f = { 0, 0, 0, 0, 'g' };
        args_optical_properties_face abs_b = { 0, 0, 0, 0, 'g' };
    
        st_add_optical_properties_set(pcxt, &abs_set, &abs_f, &abs_b, &abs_opt_id);
    
        uint_fast64_t abs_el_id;
        args_element absorber_el = { 0, 0, 0, 0, 0, -100, 0, true, false };
        args_geometry absorber_geom = { { 2, 2 }, { 1 }, 'r', 't' };
    
        st_add_element(pcxt, &absorber_el, abs_opt_id, &absorber_geom, &abs_el_id);
    
        // set up reflector
        uint_fast64_t refl_opt_id;
        args_optical_properties_set refl_set = { "reflector", 1.1, 1.1, 2 };
        args_optical_properties_face refl_f = { 0, 1, 0, 0, 'g' };
        args_optical_properties_face refl_b = { 0, 1, 0, 0, 'g' };
    
        st_add_optical_properties_set(pcxt, &refl_set, &refl_f, &refl_b, &refl_opt_id);
    
        uint_fast64_t refl_el_id;
        args_element reflector_el = { 10, 0, 0, 0, 0, 10, 0, true, false };
        args_geometry reflector_geom = { { 2, 2 }, {}, 'r', 'f' };
    
        st_add_element(pcxt, &reflector_el, refl_opt_id, &reflector_geom, &refl_el_id);
    
        // if nothing is set up, returns runner setup error
        code = st_sim_setup(pcxt, t, nullptr);
        ASSERT_EQ(code, st_return_code::ST_RC_RUNNER_SETUP_ERROR);
    
        // smoke test that context can still run after set up error
        args_sun sun_args = { 0, 0, 0, 1000, 4.65, 'p' };
        st_add_sun(pcxt, &sun_args, nullptr, nullptr);
        
        code = st_sim_setup(pcxt, t, nullptr);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        
        code = st_sim_run_v2(pcxt);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
        
        code = st_sim_report(pcxt, st_runner_statistics::ST_RS_RAY_RECORDS);
        EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);

    });
}

TEST(NullTests, CreateContext)
{
    ASSERT_EQ(st_create_context(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ResetContext)
{
    ASSERT_EQ(st_reset_context(nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, FreeContext)
{
    ASSERT_EQ(st_free_context(nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, LocateContext)
{
    ASSERT_EQ(st_locate_context(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SetCallback)
{
    ASSERT_EQ(st_set_callback(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ReadInputJson)
{
    ASSERT_EQ(st_read_input_json(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ReadInputJsonFile)
{
    ASSERT_EQ(st_read_input_json_file(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SetSimulationParameters)
{
    ASSERT_EQ(st_set_simulation_parameters(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimRays)
{
    ASSERT_EQ(st_sim_rays(nullptr, 10, 1000), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimErrors)
{
    ASSERT_EQ(st_sim_errors(nullptr, true, true), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimLocation)
{
    ASSERT_EQ(st_sim_location(nullptr, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimTolerance)
{
    ASSERT_EQ(st_sim_tolerance(nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimSeed)
{
    ASSERT_EQ(st_sim_seed(nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetSimulationParameters)
{
    ASSERT_EQ(st_get_simulation_parameters(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, NumOptics)
{
    ASSERT_EQ(st_num_optics(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, AddOpticalPropertiesSet)
{
    ASSERT_EQ(st_add_optical_properties_set(nullptr, nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetOpticalPropertiesSet)
{
    ASSERT_EQ(st_get_optical_properties_set(nullptr, 0, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, DeleteOptic)
{
    ASSERT_EQ(st_delete_optic(nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ClearOptics)
{
    ASSERT_EQ(st_clear_optics(nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, NumElements)
{
    ASSERT_EQ(st_num_elements(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, AddElement)
{
    ASSERT_EQ(st_add_element(nullptr, nullptr, 0, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetElement)
{
    ASSERT_EQ(st_get_element(nullptr, 0, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetElementArea)
{
    ASSERT_EQ(st_get_element_area(nullptr, 0, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, DeleteElement)
{
    ASSERT_EQ(st_delete_element(nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ClearElements)
{
    ASSERT_EQ(st_clear_elements(nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementEnabled)
{
    ASSERT_EQ(st_element_enabled(nullptr, 0, true), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementVirtual)
{
    ASSERT_EQ(st_element_virtual(nullptr, 0, true), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementXYZ)
{
    ASSERT_EQ(st_element_xyz(nullptr, 0, 0, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementAim)
{
    ASSERT_EQ(st_element_aim(nullptr, 0, 0, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementZRot)
{
    ASSERT_EQ(st_element_zrot(nullptr, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementAperture)
{
    double dummy[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ASSERT_EQ(st_element_aperture(nullptr, 0, 'a', dummy), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementSurface)
{
    double dummy[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ASSERT_EQ(st_element_surface(nullptr, 0, 's', dummy), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementGeometry)
{
    ASSERT_EQ(st_element_geometry(nullptr, 0, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetApertureArea)
{
    ASSERT_EQ(st_get_aperture_area(nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementOptic)
{
    ASSERT_EQ(st_element_optic(nullptr, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementGroup)
{
    ASSERT_EQ(st_element_group(nullptr, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, AddSun)
{
    ASSERT_EQ(st_add_sun(nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetSun)
{
    ASSERT_EQ(st_get_sun(nullptr, nullptr, nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SunShape)
{
    ASSERT_EQ(st_sun_shape(nullptr, 'g', 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SunXYZ)
{
    ASSERT_EQ(st_sun_xyz(nullptr, 0, 0, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SunPosition)
{
    ASSERT_EQ(st_sun_position(nullptr, 0, 0, 0, nullptr, nullptr, nullptr), st_return_code::ST_RC_FAILURE);
}

TEST(NullTests, SunUserdata)
{
    ASSERT_EQ(st_sun_userdata(nullptr, 0, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetSunAzZen)
{
    ASSERT_EQ(st_get_sun_az_zen(nullptr, 0, nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetSunAzEl)
{
    ASSERT_EQ(st_get_sun_az_el(nullptr, 0, nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetSunVector)
{
    ASSERT_EQ(st_get_sun_vector(nullptr, 0, nullptr, nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ExportJSONFile)
{
    ASSERT_EQ(st_export_json_file(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimSetup)
{
    ASSERT_EQ(st_sim_setup(nullptr, st_runner_type_t::ST_RUNNER_NATIVE, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimRunV2)
{
    ASSERT_EQ(st_sim_run_v2(nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SimReport)
{
    ASSERT_EQ(st_sim_report(nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, WriteResultsCSV)
{
    ASSERT_EQ(st_write_results_csv(nullptr, nullptr, 12), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, WriteGroupResultsJSON)
{
    ASSERT_EQ(st_write_group_results_json(nullptr, nullptr, 12, 4), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, NumIntersections)
{
    ASSERT_EQ(st_num_intersections(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, Locations)
{
    ASSERT_EQ(st_locations(nullptr, nullptr, nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, Cosines)
{
    ASSERT_EQ(st_cosines(nullptr, nullptr, nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, ElementMap)
{
    ASSERT_EQ(st_elementmap(nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, StageMap)
{
    ASSERT_EQ(st_stagemap(nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, RayNumbers)
{
    ASSERT_EQ(st_raynumbers(nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, SunStats)
{
    ASSERT_EQ(st_sun_stats(nullptr, nullptr, nullptr, nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetResultsData)
{
    ASSERT_EQ(st_get_results_data(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, NumGroups)
{
    ASSERT_EQ(st_num_groups(nullptr, nullptr), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}

TEST(NullTests, GetGroupedResultsData)
{
    ASSERT_EQ(st_get_grouped_results_data(nullptr, nullptr, 0), st_return_code::ST_RC_CONTEXT_NOT_FOUND);
}
