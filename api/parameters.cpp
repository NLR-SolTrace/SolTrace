#include "exception_guard.hpp"
#include "utils.hpp"

///////////////////////////////////////////////////
// functions for simulation parameter management //
///////////////////////////////////////////////////

STAPI_V2 st_return_t st_set_simulation_parameters(st_context_v2_t pcxt, args_simulation_parameters *params) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_set_simulation_parameters", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);
    
    data->set_number_of_rays(params->number_of_rays);
    data->set_max_rays_traced(params->max_number_of_rays);

    data->set_seed(params->seed);

    data->set_tolerance(params->tolerance);
    
    data->set_latitude(params->latitude);
    data->set_longitude(params->longitude);

    data->set_include_sun_shape_errors(params->include_sun_shape_errors);
    data->set_include_optical_errors(params->include_optical_errors);

    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_rays(st_context_v2_t pcxt,
								 uint_fast64_t   raycount,
								 uint_fast64_t   maxcount) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_rays", [&]() -> st_return_t {
	st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);
    
    data->set_number_of_rays(raycount);
    data->set_max_rays_traced(maxcount);
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_errors(st_context_v2_t pcxt,
								   bool			   include_sun_shape,
								   bool			   include_optics) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_errors", [&]() -> st_return_t {
	st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);
    
    data->set_include_sun_shape_errors((bool)include_sun_shape);
    data->set_include_optical_errors((bool)include_optics);
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_location(st_context_v2_t pcxt,
								     double		     latitude,
								     double		     longitude) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_location", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);

    data->set_latitude(latitude);
    data->set_longitude(longitude);

    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_tolerance(st_context_v2_t pcxt, double tolerance) noexcept
{
    // a reserved convergence target with 0 meaning off
    // this value is currently not used by a runner, but is reserved for future use
    // NOTE: this tolerance is not to be confused with the tolerance used in NewtonCalculator::intersect
    //       this value is named tolerance to be consistant with the naming in SimulationParameters
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_tolerance", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);

    data->set_tolerance(tolerance);

    return tolerance > 0 ? st_return_code::ST_RC_WARNING_TOLERANCE_PLACE_HOLDER : st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_seed(st_context_v2_t pcxt, uint_fast64_t seed) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_seed", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);

    data->set_seed(seed);

    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_get_simulation_parameters(st_context_v2_t pcxt, args_simulation_parameters *params) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_get_simulation_parameters", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);

    params->number_of_rays = data->get_number_of_rays();
    params->max_number_of_rays = data->get_max_number_rays_traced();

    params->seed = data->get_seed();

    params->tolerance = data->get_tolerance();
    
    params->latitude = data->get_latitude();
    params->longitude = data->get_longitude();

    params->include_sun_shape_errors = data->get_include_sun_shape_errors();
    params->include_optical_errors = data->get_include_optical_errors();

    return st_return_code::ST_RC_SUCCESS;
});
}