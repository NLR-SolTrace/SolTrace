#include "exception_guard.hpp"
#include "stapi_v2.h"
#include "utils.hpp"

////////////////////////////////
// SolTrace Context Functions //
////////////////////////////////

/* functions for SolTrace context management */
STAPI_V2 st_return_t st_create_context(st_context_v2_t* pcxt, p_callback cb) noexcept
{
return st_guard::guarded(nullptr, "st_create_context", [&]() -> st_return_t {
    if (!pcxt || pcxt == nullptr)
        throw st_utils::ContextException(st_return_code::ST_RC_CONTEXT_NOT_FOUND);
        
    st_context* cxt = new st_context();
    cxt->p_data     = new SimulationData();
    cxt->p_cb       = cb;
    cxt->location   = fs::path();

    *pcxt = reinterpret_cast<st_context_v2_t>(cxt);
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_reset_context(st_context_v2_t pcxt) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_reset_context", [&]() -> st_return_t {
	st_context *cxt = st_utils::get_context(pcxt);

    delete cxt->p_data;
    delete cxt->p_runner;
    delete cxt->p_results;

    cxt->p_data       = new SimulationData();
    cxt->runner_type  = st_runner_type_t::ST_RUNNER_COUNT;
    cxt->p_runner     = nullptr;
    cxt->report_level = RunnerStatistics::STATISTICS_COUNT;
    cxt->p_results    = nullptr;
    cxt->location     = fs::path();

	return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_free_context(st_context_v2_t pcxt) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_free_context", [&]() -> st_return_t {
	st_context *cxt = st_utils::get_context(pcxt);

    delete cxt->p_data;
    cxt->p_data    = nullptr;
    delete cxt->p_runner;
    cxt->p_runner  = nullptr;
    delete cxt->p_results;
    cxt->p_results = nullptr;

    delete cxt;
	return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_locate_context(st_context_v2_t pcxt, const char *path) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_locate_context", [&]() -> st_return_t {
	st_context *cxt = st_utils::get_context(pcxt);

    fs::path p(path);
    std::error_code ec;

    if (fs::exists(p, ec))
    {
        cxt->location = p;
        return st_return_code::ST_RC_SUCCESS;
    }
    else if (ec && cxt->p_cb)
    {
        cxt->p_cb("locate context", ec.message().c_str());
    }
    return st_return_code::ST_RC_INVALID_ARGUMENTS;
});
}

STAPI_V2 st_return_t st_set_callback(st_context_v2_t pcxt, p_callback cb) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_set_callback", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);

    cxt->p_cb = cb;

    return st_return_code::ST_RC_SUCCESS;
});
}

////////////////////////////////////////////////
// functions for checking st_return_code enum //
////////////////////////////////////////////////

/* returns st_return_code::ST_RC_SUCCESS if code is st_return_code::ST_RC_SUCCESS and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_success(st_return_t code) noexcept
{
	return code == st_return_code::ST_RC_SUCCESS
		   ? st_return_code::ST_RC_SUCCESS
		   : st_return_code::ST_RC_FAILURE;
}

/* returns st_return_code::ST_RC_SUCCESS if code is an error code and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_error(st_return_t code) noexcept
{
	return code > st_return_code::ST_RC_SUCCESS && code < st_return_code::ST_RC_WARNING_FELLBACK_FROM_EMBREE
		   ? st_return_code::ST_RC_SUCCESS
		   : st_return_code::ST_RC_FAILURE;
}

/* returns st_return_code::ST_RC_SUCCESS if code is a warning code and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_warning(st_return_t code) noexcept
{
    return code >= st_return_code::ST_RC_WARNING_FELLBACK_FROM_EMBREE && code < st_return_code::ST_RC_COUNT
		   ? st_return_code::ST_RC_SUCCESS
		   : st_return_code::ST_RC_FAILURE;
}