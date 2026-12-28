// stapi_abi.cpp -- library side of the ABI handshake. BOILERPLATE: field names in the offset
// tables are placeholders; edit them to match the real structs in stapi_v2.h.
#include "stapi_abi.h"
#include "utils.hpp"
#include "exception_guard.hpp"

#include <cstddef>
#include <cstring>
#include <type_traits>

// Boundary structs must be plain C layouts, or offsetof/sizeof mean nothing to other languages.

/*
st_abi_info_t
args_simulation_parameters
args_optical_properties_face
args_optical_properties_set
args_element
args_geometry
args_sun
args_sun_location
args_sun_datetime
args_runner_configuration
args_results_data
args_group_result
*/

#define ST_REQUIRE_PLAIN(T) \
    static_assert(std::is_standard_layout<T>::value && std::is_trivially_copyable<T>::value, \
                  #T " must stay a plain C struct")

ST_REQUIRE_PLAIN(st_abi_info_t);
ST_REQUIRE_PLAIN(args_simulation_parameters);
ST_REQUIRE_PLAIN(args_optical_properties_face);
ST_REQUIRE_PLAIN(args_optical_properties_set);
ST_REQUIRE_PLAIN(args_element);
ST_REQUIRE_PLAIN(args_geometry);
ST_REQUIRE_PLAIN(args_sun);
ST_REQUIRE_PLAIN(args_sun_location);
ST_REQUIRE_PLAIN(args_sun_datetime);
ST_REQUIRE_PLAIN(args_runner_configuration);
ST_REQUIRE_PLAIN(args_results_data);
ST_REQUIRE_PLAIN(args_group_result);

// Pin the layout of the structs that matter. If someone edits a struct and forgets to
// bump ST_ABI_VERSION, this fails the BUILD (update the number here AND the version).
static_assert(sizeof(st_abi_info_t)                == 24,  "st_abi_info_t layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_simulation_parameters)   == 56,  "args_simulation_parameters layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_optical_properties_face) == 40,  "args_optical_properties_face layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_optical_properties_set)  == 32,  "args_optical_properties_set layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_element)                 == 64,  "args_element layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_geometry)                == 136, "args_geometry layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_sun)                     == 48,  "args_sun layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_sun_location)            == 32,  "args_sun_location layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_sun_datetime)            == 24,  "args_sun_datetime layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_runner_configuration)    == 24,  "args_runner_configuration layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_results_data)            == 80,  "args_results_data layout changed: bump ST_ABI_VERSION");
static_assert(sizeof(args_group_result)            == 112, "args_group_result layout changed: bump ST_ABI_VERSION");

#define OFF(T, f) static_cast<uint64_t>(offsetof(T, f))

static const uint64_t k_abi_info_offsets[] = {
    OFF(st_abi_info, abi_version),
    OFF(st_abi_info, version_major),
    OFF(st_abi_info, version_minor),
    OFF(st_abi_info, version_patch),
    OFF(st_abi_info, pointer_size),
    OFF(st_abi_info, reserved),
};

static const uint64_t k_simulation_parameters_offsets[] = {
    OFF(args_simulation_parameters, number_of_rays),
    OFF(args_simulation_parameters, max_number_of_rays),
    OFF(args_simulation_parameters, seed),
    OFF(args_simulation_parameters, tolerance),
    OFF(args_simulation_parameters, latitude),
    OFF(args_simulation_parameters, longitude),
    OFF(args_simulation_parameters, include_sun_shape_errors),
    OFF(args_simulation_parameters, include_optical_errors),
};

static const uint64_t k_optical_properties_face_offsets[] = {
    OFF(args_optical_properties_face, transmissivity),
    OFF(args_optical_properties_face, reflectivity),
    OFF(args_optical_properties_face, slope_error),
    OFF(args_optical_properties_face, specularity_error),
    OFF(args_optical_properties_face, error_distribution_type),
};

static const uint64_t k_optical_properties_set_offsets[] = {
    OFF(args_optical_properties_set, name),
    OFF(args_optical_properties_set, refraction_index_front),
    OFF(args_optical_properties_set, refraction_index_back),
    OFF(args_optical_properties_set, type),
};

static const uint64_t k_element_offsets[] = {
    OFF(args_element, x),
    OFF(args_element, y),
    OFF(args_element, z),
    OFF(args_element, ax),
    OFF(args_element, ay),
    OFF(args_element, az),
    OFF(args_element, zrot),
    OFF(args_element, enabled_flag),
    OFF(args_element, virtual_flag),
    OFF(args_element, group),
};

static const uint64_t k_geometry_offsets[] = {
    OFF(args_geometry, a_params),
    OFF(args_geometry, s_params),
    OFF(args_geometry, ap),
    OFF(args_geometry, surf),
};

static const uint64_t k_sun_offsets[] = {
    OFF(args_sun, npoints),
    OFF(args_sun, x),
    OFF(args_sun, y),
    OFF(args_sun, z),
    OFF(args_sun, sigma_halfwidth_csr),
    OFF(args_sun, shape),
};

static const uint64_t k_sun_location_offsets[] = {
    OFF(args_sun_location, latitude),
    OFF(args_sun_location, longitude),
    OFF(args_sun_location, timeZone),
    OFF(args_sun_location, altitude),
};

static const uint64_t k_sun_datetime_offsets[] = {
    OFF(args_sun_datetime, year),
    OFF(args_sun_datetime, month),
    OFF(args_sun_datetime, day),
    OFF(args_sun_datetime, hour),
    OFF(args_sun_datetime, minute),
    OFF(args_sun_datetime, second),
};

static const uint64_t k_runner_configuration_offsets[] = {
    OFF(args_runner_configuration, num_threads),
    OFF(args_runner_configuration, max_depth),
    OFF(args_runner_configuration, as_power_tower),
};

static const uint64_t k_results_data_offsets[] = {
    OFF(args_results_data, loc_x),
    OFF(args_results_data, loc_y),
    OFF(args_results_data, loc_z),
    OFF(args_results_data, cos_x),
    OFF(args_results_data, cos_y),
    OFF(args_results_data, cos_z),
    OFF(args_results_data, element_map),
    OFF(args_results_data, stage_map),
    OFF(args_results_data, ray_numbers),
    OFF(args_results_data, capacity),
};

static const uint64_t k_group_result_offsets[] = {
    OFF(args_group_result, absorb_previous_group),
    OFF(args_group_result, reflect_previous_group),
    OFF(args_group_result, transmit_previous_group),
    OFF(args_group_result, virtual_previous_group),
    OFF(args_group_result, absorb_count),
    OFF(args_group_result, reflect_count),
    OFF(args_group_result, transmit_count),
    OFF(args_group_result, virtual_count),
    OFF(args_group_result, absorb_sun_previous),
    OFF(args_group_result, reflect_sun_previous),
    OFF(args_group_result, transmit_sun_previous),
    OFF(args_group_result, virtual_sun_previous),
    OFF(args_group_result, previous_group_capacity),
    OFF(args_group_result, group_id),
};

#undef OFF

namespace {
struct Table { uint64_t size; const uint64_t* offsets; uint32_t n; };

template <size_t N>
Table make(uint64_t size, const uint64_t (&o)[N]) { return {size, o, static_cast<uint32_t>(N)}; }

bool lookup(uint32_t id, Table& t)
{
    switch (id) {

    case st_struct_id::ST_ABI_INFO:
    {
        t = make(sizeof(st_abi_info_t), k_abi_info_offsets);
        return true;
    }
    case st_struct_id::ARGS_SIMULATION_PARAMETERS:
    {
        t = make(sizeof(args_simulation_parameters), k_simulation_parameters_offsets);
        return true;
    }
    case st_struct_id::ARGS_OPTICAL_PROPERTIES_FACE:
    {
        t = make(sizeof(args_optical_properties_face), k_optical_properties_face_offsets);
        return true;
    }
    case st_struct_id::ARGS_OPTICAL_PROPERTIES_SET:
    {
        t = make(sizeof(args_optical_properties_set), k_optical_properties_set_offsets);
        return true;
    }
    case st_struct_id::ARGS_ELEMENT:
    {
        t = make(sizeof(args_element), k_element_offsets);
        return true;
    }
    case st_struct_id::ARGS_GEOMETRY:
    {
        t = make(sizeof(args_geometry), k_geometry_offsets);
        return true;
    }
    case st_struct_id::ARGS_SUN:
    {
        t = make(sizeof(args_sun), k_sun_offsets);
        return true;
    }
    case st_struct_id::ARGS_SUN_LOCATION:
    {
        t = make(sizeof(args_sun_location), k_sun_location_offsets);
        return true;
    }
    case st_struct_id::ARGS_SUN_DATETIME:
    {
        t = make(sizeof(args_sun_datetime), k_sun_datetime_offsets);
        return true;
    }
    case st_struct_id::ARGS_RUNNER_CONFIGURATION:
    {
        t = make(sizeof(args_runner_configuration), k_runner_configuration_offsets);
        return true;
    }
    case st_struct_id::ARGS_RESULTS_DATA:
    {
        t = make(sizeof(args_results_data), k_results_data_offsets);
        return true;
    }
    case st_struct_id::ARGS_GROUP_RESULT:
    {
        t = make(sizeof(args_group_result), k_group_result_offsets);
        return true;
    }
    default: return false;
    }
}
} // namespace

extern "C" {

STAPI_V2 st_return_t st_get_abi_info(uint32_t struct_size, st_abi_info_t* out) noexcept
{
return st_guard::guarded(nullptr, "st_get_abi_info", [&]() -> st_return_t {
    // need at least abi_version
    if (!out || struct_size < 4)
        return st_return_code::ST_RC_INVALID_ARGUMENTS;
    
    st_abi_info_t full{};
    full.abi_version   = ST_ABI_VERSION;
    full.version_major = ST_API_VERSION_MAJOR;
    full.version_minor = ST_API_VERSION_MINOR;
    full.version_patch = ST_API_VERSION_PATCH;
    full.pointer_size  = static_cast<uint32_t>(sizeof(void*));
    const size_t n = struct_size < sizeof full ? struct_size : sizeof full;
    
    // never write past what the caller has
    std::memcpy(out, &full, n);
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_struct_size(uint32_t id, uint64_t *size) noexcept
{
return st_guard::guarded(nullptr, "st_struct_size", [&]() -> st_return_t {
    Table t;
    bool found = lookup(id, t);
    
    if (!found) return st_return_code::ST_RC_INVALID_ARGUMENTS;
    
    *size = t.size;
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_struct_field_offset(uint32_t id, uint32_t index, uint64_t *offset) noexcept
{
return st_guard::guarded(nullptr, "st_struct_field_offset", [&]() -> st_return_t {
    Table t;
    bool found = lookup(id, t);

    if (!found || index >= t.n || index < 0)
        return st_return_code::ST_RC_INVALID_ARGUMENTS;
    
    *offset = t.offsets[index];
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_abi_check_version(uint32_t abi_version,
                                          uint32_t api_major,
                                          uint32_t api_minor,
                                          uint32_t pointer_size) noexcept
{
return st_guard::guarded(nullptr, "st_abi_check_version", [&]() -> st_return_t {
    st_abi_info_t info;
    if (st_get_abi_info((uint32_t)sizeof(info), &info) != 0)
        return st_return_code::ST_RC_FAILURE;
    bool check = info.abi_version == abi_version
                 && info.version_major == api_major
                 && info.version_minor == api_minor
                 && info.pointer_size == pointer_size;
    return check ? st_return_code::ST_RC_SUCCESS : st_return_code::ST_RC_FAILURE;
});
}

} // extern "C"
