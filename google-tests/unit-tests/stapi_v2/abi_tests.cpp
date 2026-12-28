#include <gtest/gtest.h>

#include "../../../api/stapi_abi.h"
#include "across_builds.hpp"

TEST(ABI, ABICheckVersion)
{
    ASSERT_EQ(st_abi_check_version(ST_ABI_VERSION,
                                   ST_API_VERSION_MAJOR,
                                   ST_API_VERSION_MINOR,
                                   static_cast<uint32_t>(sizeof(void*))),
              st_return_code::ST_RC_SUCCESS);
}

TEST(ABI, GetABIInfo)
{
    st_abi_info_t info;

    ASSERT_EQ(st_get_abi_info((uint32_t)sizeof(info), &info), st_return_code::ST_RC_SUCCESS);

    ASSERT_EQ(info.abi_version, ST_ABI_VERSION);
    ASSERT_EQ(info.version_major, ST_API_VERSION_MAJOR);
    ASSERT_EQ(info.version_minor, ST_API_VERSION_MINOR);
    ASSERT_EQ(info.version_patch, ST_API_VERSION_PATCH);
    ASSERT_EQ(info.pointer_size, static_cast<uint32_t>(sizeof(void*)));

    st_abi_info_t small_info;
    uint32_t init_version_major = small_info.version_major;
    uint32_t init_version_minor = small_info.version_minor;
    uint32_t init_version_patch = small_info.version_patch;
    uint32_t init_pointer_size = small_info.pointer_size;
    ASSERT_EQ(st_get_abi_info(4, &small_info), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(small_info.abi_version, ST_ABI_VERSION);
    ASSERT_EQ(small_info.version_major, init_version_major);
    ASSERT_EQ(small_info.version_minor, init_version_minor);
    ASSERT_EQ(small_info.version_patch, init_version_patch);
    ASSERT_EQ(small_info.pointer_size, init_pointer_size);

    ASSERT_EQ(st_get_abi_info(sizeof(small_info), nullptr), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_get_abi_info(3, &small_info), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, StructSize)
{
    uint64_t size;
    
    ASSERT_EQ(st_struct_size(st_struct_id::ST_ABI_INFO, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(st_abi_info));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_SIMULATION_PARAMETERS, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_simulation_parameters));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_optical_properties_face));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_optical_properties_set));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_ELEMENT, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_element));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_GEOMETRY, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_geometry));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_SUN, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_sun));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_SUN_LOCATION, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_sun_location));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_SUN_DATETIME, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_sun_datetime));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_RUNNER_CONFIGURATION, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_runner_configuration));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_RESULTS_DATA, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_results_data));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ARGS_GROUP_RESULT, &size), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(size, sizeof(args_group_result));
    
    ASSERT_EQ(st_struct_size(st_struct_id::ST_STRUCT_COUNT, &size), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_size(-1, &size), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ABIInfoOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::abi_version));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::version_major));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::version_minor));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::version_patch));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::pointer_size));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&st_abi_info::reserved));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, 6, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ST_ABI_INFO, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsSimulationParametersOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::number_of_rays));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::max_number_of_rays));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::seed));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::tolerance));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::latitude));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::longitude));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 6, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::include_sun_shape_errors));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 7, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_simulation_parameters::include_optical_errors));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, 8, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SIMULATION_PARAMETERS, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsOpticalPropertiesFaceOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_face::transmissivity));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_face::reflectivity));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_face::slope_error));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_face::specularity_error));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_face::error_distribution_type));

    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, 5, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsOpticalPropertiesSetOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_set::name));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_set::refraction_index_front));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_set::refraction_index_back));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_optical_properties_set::type));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, 4, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_OPTICAL_PROPERTIES_SET, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsElementOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::x));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::y));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::z));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::ax));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::ay));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::az));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 6, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::zrot));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 7, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::enabled_flag));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 8, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::virtual_flag));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 9, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_element::group));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, 10, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_ELEMENT, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsGeometryOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_geometry::a_params));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_geometry::s_params));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_geometry::ap));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_geometry::surf));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, 4, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GEOMETRY, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsSunOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::npoints));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::x));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::y));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::z));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::sigma_halfwidth_csr));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun::shape));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, 6, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsSunLocationOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_location::latitude));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_location::longitude));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_location::timeZone));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_location::altitude));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, 4, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_LOCATION, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsSunDatetimeOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::year));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::month));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::day));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::hour));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::minute));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_sun_datetime::second));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, 6, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_SUN_DATETIME, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsRunnerConfigurationOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RUNNER_CONFIGURATION, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_runner_configuration::num_threads));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RUNNER_CONFIGURATION, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_runner_configuration::max_depth));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RUNNER_CONFIGURATION, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_runner_configuration::as_power_tower));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RUNNER_CONFIGURATION, 3, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RUNNER_CONFIGURATION, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsResultsDataOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::loc_x));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::loc_y));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::loc_z));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::cos_x));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::cos_y));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::cos_z));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 6, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::element_map));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 7, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::stage_map));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 8, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::ray_numbers));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 9, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_results_data::capacity));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, 10, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_RESULTS_DATA, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}

TEST(ABI, ArgsGroupResultOffsets)
{
    uint64_t offset;
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 0, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::absorb_previous_group));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 1, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::reflect_previous_group));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 2, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::transmit_previous_group));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 3, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::virtual_previous_group));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 4, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::absorb_count));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 5, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::reflect_count));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 6, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::transmit_count));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 7, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::virtual_count));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 8, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::absorb_sun_previous));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 9, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::reflect_sun_previous));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 10, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::transmit_sun_previous));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 11, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::virtual_sun_previous));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 12, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::previous_group_capacity));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 13, &offset), st_return_code::ST_RC_SUCCESS);
    ASSERT_EQ(offset, api_testing::struct_offset(&args_group_result::group_id));
    
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, 14, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
    ASSERT_EQ(st_struct_field_offset(st_struct_id::ARGS_GROUP_RESULT, -1, &offset), st_return_code::ST_RC_INVALID_ARGUMENTS);
}