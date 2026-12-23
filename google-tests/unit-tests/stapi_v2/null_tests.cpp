#include <gtest/gtest.h>

#include "../../../api/stapi_abi.h"
#include "across_builds.hpp"

TEST(NullTests, CreateContext)
{
    ASSERT_NO_THROW(st_create_context(nullptr, nullptr));
}

TEST(NullTests, ResetContext)
{
    ASSERT_NO_THROW(st_reset_context(nullptr));
}

TEST(NullTests, FreeContext)
{
    ASSERT_NO_THROW(st_free_context(nullptr));
}

TEST(NullTests, LocateContext)
{
    ASSERT_NO_THROW(st_locate_context(nullptr, nullptr));
}

TEST(NullTests, SetCallback)
{
    ASSERT_NO_THROW(st_set_callback(nullptr, nullptr));
}

TEST(NullTests, ReadInputJson)
{
    ASSERT_NO_THROW(st_read_input_json(nullptr, nullptr));
}

TEST(NullTests, ReadInputJsonFile)
{
    ASSERT_NO_THROW(st_read_input_json_file(nullptr, nullptr));
}

TEST(NullTests, SetSimulationParameters)
{
    ASSERT_NO_THROW(st_set_simulation_parameters(nullptr, nullptr));
}

TEST(NullTests, SimRays)
{
    ASSERT_NO_THROW(st_sim_rays(nullptr, 10, 1000));
}

TEST(NullTests, SimErrors)
{
    ASSERT_NO_THROW(st_sim_errors(nullptr, true, true));
}

TEST(NullTests, SimLocation)
{
    ASSERT_NO_THROW(st_sim_location(nullptr, 0, 0));
}

TEST(NullTests, SimTolerance)
{
    ASSERT_NO_THROW(st_sim_tolerance(nullptr, 0));
}

TEST(NullTests, SimSeed)
{
    ASSERT_NO_THROW(st_sim_seed(nullptr, 0));
}

TEST(NullTests, GetSimulationParameters)
{
    ASSERT_NO_THROW(st_get_simulation_parameters(nullptr, nullptr));
}

TEST(NullTests, NumOptics)
{
    ASSERT_NO_THROW(st_num_optics(nullptr, nullptr));
}

TEST(NullTests, AddOpticalPropertiesSet)
{
    ASSERT_NO_THROW(st_add_optical_properties_set(nullptr, nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetOpticalPropertiesSet)
{
    ASSERT_NO_THROW(st_get_optical_properties_set(nullptr, 0, nullptr, nullptr, nullptr));
}

TEST(NullTests, DeleteOptic)
{
    ASSERT_NO_THROW(st_delete_optic(nullptr, 0));
}

TEST(NullTests, ClearOptics)
{
    ASSERT_NO_THROW(st_clear_optics(nullptr));
}

TEST(NullTests, NumElements)
{
    ASSERT_NO_THROW(st_num_elements(nullptr, nullptr));
}

TEST(NullTests, AddElement)
{
    ASSERT_NO_THROW(st_add_element(nullptr, nullptr, 0, nullptr, nullptr));
}

TEST(NullTests, GetElement)
{
    ASSERT_NO_THROW(st_get_element(nullptr, 0, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetElementArea)
{
    ASSERT_NO_THROW(st_get_element_area(nullptr, 0, nullptr));
}

TEST(NullTests, DeleteElement)
{
    ASSERT_NO_THROW(st_delete_element(nullptr, 0));
}

TEST(NullTests, ClearElements)
{
    ASSERT_NO_THROW(st_clear_elements(nullptr));
}

TEST(NullTests, ElementEnabled)
{
    ASSERT_NO_THROW(st_element_enabled(nullptr, 0, true));
}

TEST(NullTests, ElementVirtual)
{
    ASSERT_NO_THROW(st_element_virtual(nullptr, 0, true));
}

TEST(NullTests, ElementXYZ)
{
    ASSERT_NO_THROW(st_element_xyz(nullptr, 0, 0, 0, 0));
}

TEST(NullTests, ElementAim)
{
    ASSERT_NO_THROW(st_element_aim(nullptr, 0, 0, 0, 0));
}

TEST(NullTests, ElementZRot)
{
    ASSERT_NO_THROW(st_element_zrot(nullptr, 0, 0));
}

TEST(NullTests, ElementAperture)
{
    double dummy[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ASSERT_NO_THROW(st_element_aperture(nullptr, 0, 'a', dummy));
}

TEST(NullTests, ElementSurface)
{
    double dummy[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ASSERT_NO_THROW(st_element_surface(nullptr, 0, 's', dummy));
}

TEST(NullTests, ElementGeometry)
{
    ASSERT_NO_THROW(st_element_geometry(nullptr, 0, nullptr));
}

TEST(NullTests, GetApertureArea)
{
    ASSERT_NO_THROW(st_get_aperture_area(nullptr, nullptr, nullptr));
}

TEST(NullTests, ElementOptic)
{
    ASSERT_NO_THROW(st_element_optic(nullptr, 0, 0));
}

TEST(NullTests, ElementGroup)
{
    ASSERT_NO_THROW(st_element_group(nullptr, 0, 0));
}

TEST(NullTests, AddSun)
{
    ASSERT_NO_THROW(st_add_sun(nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetSun)
{
    ASSERT_NO_THROW(st_get_sun(nullptr, nullptr, nullptr, nullptr, 0));
}

TEST(NullTests, SunShape)
{
    ASSERT_NO_THROW(st_sun_shape(nullptr, 'g', 0));
}

TEST(NullTests, SunXYZ)
{
    ASSERT_NO_THROW(st_sun_xyz(nullptr, 0, 0, 0));
}

TEST(NullTests, SunPosition)
{
    ASSERT_NO_THROW(st_sun_position(nullptr, 0, 0, 0, nullptr, nullptr, nullptr));
}

TEST(NullTests, SunUserdata)
{
    ASSERT_NO_THROW(st_sun_userdata(nullptr, 0, nullptr, nullptr));
}

TEST(NullTests, GetSunAzZen)
{
    ASSERT_NO_THROW(st_get_sun_az_zen(nullptr, 0, nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetSunAzEl)
{
    ASSERT_NO_THROW(st_get_sun_az_el(nullptr, 0, nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetSunVector)
{
    ASSERT_NO_THROW(st_get_sun_vector(nullptr, 0, nullptr, nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, ExportJSONFile)
{
    ASSERT_NO_THROW(st_export_json_file(nullptr, nullptr));
}

TEST(NullTests, SimSetup)
{
    ASSERT_NO_THROW(st_sim_setup(nullptr, st_runner_type_t::NATIVE, nullptr));
}

TEST(NullTests, SimRunV2)
{
    ASSERT_NO_THROW(st_sim_run_v2(nullptr));
}

TEST(NullTests, SimReport)
{
    ASSERT_NO_THROW(st_sim_report(nullptr, 0));
}

TEST(NullTests, WriteResultsCSV)
{
    ASSERT_NO_THROW(st_write_results_csv(nullptr, nullptr, 12));
}

TEST(NullTests, WriteGroupResultsJSON)
{
    ASSERT_NO_THROW(st_write_group_results_json(nullptr, nullptr, 12, 4));
}

TEST(NullTests, NumIntersections)
{
    ASSERT_NO_THROW(st_num_intersections(nullptr, nullptr));
}

TEST(NullTests, Locations)
{
    ASSERT_NO_THROW(st_locations(nullptr, nullptr, nullptr, nullptr, 0));
}

TEST(NullTests, Cosines)
{
    ASSERT_NO_THROW(st_cosines(nullptr, nullptr, nullptr, nullptr, 0));
}

TEST(NullTests, ElementMap)
{
    ASSERT_NO_THROW(st_elementmap(nullptr, nullptr, 0));
}

TEST(NullTests, StageMap)
{
    ASSERT_NO_THROW(st_stagemap(nullptr, nullptr, 0));
}

TEST(NullTests, RayNumbers)
{
    ASSERT_NO_THROW(st_raynumbers(nullptr, nullptr, 0));
}

TEST(NullTests, SunStats)
{
    ASSERT_NO_THROW(st_sun_stats(nullptr, nullptr, nullptr, nullptr, nullptr));
}

TEST(NullTests, GetResultsData)
{
    ASSERT_NO_THROW(st_get_results_data(nullptr, nullptr));
}

TEST(NullTests, NumGroups)
{
    ASSERT_NO_THROW(st_num_groups(nullptr, nullptr));
}

TEST(NullTests, GetGroupedResultsData)
{
    ASSERT_NO_THROW(st_get_grouped_results_data(nullptr, nullptr, 0));
}
