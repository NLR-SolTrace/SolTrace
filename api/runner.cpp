#include "exception_guard.hpp"
#include "utils.hpp"

//////////////////////////////////
// Simlulation Runner Functions //
//////////////////////////////////

// functions for SolTrace runner management
STAPI_V2 st_return_t st_get_installed_runners(uint8_t *installed) noexcept
{
return st_guard::guarded(nullptr, "st_get_installed_runners", [&]() -> st_return_t {
    *installed = 1 << st_runner_type_t::ST_RUNNER_NATIVE;
#ifdef STAPI_V2_EMBREE_SUPPORT
    *installed += 1 << st_runner_type_t::ST_RUNNER_EMBREE;
#endif
#ifdef STAPI_V2_OPTIX_SUPPORT
    *installed += 1 << st_runner_type_t::ST_RUNNER_OPTIX;
#endif
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_is_runner_installed(st_runner_type_t type,
                                            bool             *installed) noexcept
{
return st_guard::guarded(nullptr, "st_is_runner_installed", [&]() -> st_return_t {
    uint8_t runners;
    st_get_installed_runners(&runners);
    *installed = runners & (1 << type);
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_setup(st_context_v2_t           pcxt, 
								  st_runner_type_t          runner_type,
								  args_runner_configuration *config) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_setup", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationData *data = st_utils::get_data(cxt);

    bool use_embree = runner_type == st_runner_type_t::ST_RUNNER_EMBREE;
    bool use_optix = runner_type == st_runner_type_t::ST_RUNNER_OPTIX;

    // extract values from configuration if provided
    uint_fast64_t _num_threads;
    uint_fast64_t _max_depth;
    bool		  _as_power_tower;
    // checking if null pointer
    if (config == nullptr)
    {
        _num_threads    = DEFAULT_NUM_THREADS;  // default number of threads set by API marco
        _max_depth      = 5u;                   // default max depth set by OptixCSP, so just use raw value because ifdef guard seems excessive
        _as_power_tower = false;                // default to false, has no defined variable/marco, so just use raw value
    }
    // core will check if values provided in config are valid
    else
    {
        _num_threads    = config->num_threads;
        _max_depth      = config->max_depth;
        _as_power_tower = config->as_power_tower;
    }

    RunnerStatus sts;
    st_return_t  rt;
    rt = st_return_code::ST_RC_SUCCESS;
    std::unique_ptr<SimulationRunner> runner;

#ifdef STAPI_V2_EMBREE_SUPPORT
    if (use_embree)
    {
        runner = std::make_unique<SolTrace::EmbreeRunner::EmbreeRunner>();
    }
    else
#endif
#ifdef STAPI_V2_OPTIX_SUPPORT
        if (use_optix)
    {
        runner = std::make_unique<OptixRunner>();
    }
    else
#endif
    {
#ifndef STAPI_V2_EMBREE_SUPPORT
        if (use_embree) 
        {
            rt = st_return_code::ST_RC_WARNING_FELLBACK_FROM_EMBREE;
        }
#endif
#ifndef STAPI_V2_OPTIX_SUPPORT
        if (use_optix) 
        {
            rt = st_return_code::ST_RC_WARNING_FELLBACK_FROM_OPTIX;
        }
#endif
        runner_type = st_runner_type_t::ST_RUNNER_NATIVE;
        runner = std::make_unique<NativeRunner>();
    }

    sts = runner->initialize();
    if (sts != RunnerStatus::SUCCESS)
    {
        return st_return_code::ST_RC_RUNNER_INILIALIZE_FAILURE;
    }

    /* optix doesn't use threads the way native/embree does, 
       and check if user requested optix but didn't build it,
       in either case, set the number of threads for the runner */
    if (!use_optix || rt == st_return_code::ST_RC_WARNING_FELLBACK_FROM_OPTIX)
    {
        std::unique_ptr<NativeRunner> temp_native = std::unique_ptr<NativeRunner>(
            dynamic_cast<NativeRunner*>(runner.release()));

        temp_native->set_number_of_threads(_num_threads);
        
        if (use_embree)
        {
            // disable stages by default
            temp_native->disable_stages();
        }
        else
        {
            if (_as_power_tower) temp_native->enable_power_tower();
            else
            {
                // disable stages, unless power tower is specified
                temp_native->disable_stages();
                temp_native->disable_power_tower();
            }
        }

        runner = std::move(temp_native);
    }
    // otherwise using optix runner
#ifdef STAPI_V2_OPTIX_SUPPORT
    else {
        std::unique_ptr<OptixRunner> temp_optix = std::unique_ptr<OptixRunner>(
            dynamic_cast<OptixRunner*>(runner.release()));
        temp_optix->set_max_ray_depth(_max_depth);
        
        // if context is located, add for ptx discovery, include ifdef guard b/c need to access OptixRunner
        if (!cxt->location.empty())
        {
            temp_optix->set_additional_ptx_directory(cxt->location);
        }

        runner = std::move(temp_optix);
    }
#endif

    // auto t_setup_start = std::chrono::steady_clock::now();
    
    try { sts = runner->setup_simulation(data); }
    catch (std::exception &e)
    {
        if (cxt->p_cb) cxt->p_cb("set up runner", e.what());
        return st_return_code::ST_RC_RUNNER_SETUP_ERROR;
    }
    catch (...)
    {
        if (cxt->p_cb) cxt->p_cb("set up runner", "Unknown C++ exception");
        return st_return_code::ST_RC_RUNNER_SETUP_ERROR;
    }
    
    // auto t_setup_end = std::chrono::steady_clock::now();
    if (sts != RunnerStatus::SUCCESS)
    {
        return st_return_code::ST_RC_RUNNER_SETUP_FAILURE;
    }
    else
    {
        delete cxt->p_runner;
        delete cxt->p_results;
        
        cxt->runner_type = runner_type;
        cxt->p_runner = runner.release();
        cxt->p_results = nullptr;

        // manage return code, if a fallback warning has been set, it takes presidence
        if (rt == st_return_code::ST_RC_SUCCESS)
        {
            if (config != nullptr)
            {
                bool ignore_pt = (use_embree || use_optix) && config->as_power_tower;
                bool ignore_depth = !use_optix && config->max_depth > 0;
                if (ignore_pt || ignore_depth)
                    rt = st_return_code::ST_RC_WARNING_ARGUMENT_IGNORED_BY_RUNNER;
            }
            
            if (rt == st_return_code::ST_RC_SUCCESS && data->get_tolerance() > 0)
                rt = st_return_code::ST_RC_WARNING_TOLERANCE_PLACE_HOLDER;
        }

        return rt;
    }
});
}

STAPI_V2 st_return_t st_sim_run_v2(st_context_v2_t pcxt) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_run_v2", [&]() -> st_return_t {
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationRunner *runner = st_utils::get_runner(cxt);

    if (runner->runnable() != RunnerStatus::SUCCESS)
        return st_return_code::ST_RC_RUNNER_NOT_READY_TO_RUN;

    RunnerStatus sts = runner->run_simulation();
    
    if (sts == RunnerStatus::CANCEL) return st_return_code::ST_RC_CANCEL;
    else if (sts == RunnerStatus::MAXRAYS) return st_return_code::ST_RC_WARNING_MAX_RAYS;
    else if (sts != RunnerStatus::SUCCESS) return st_return_code::ST_RC_FAILURE;
    return st_return_code::ST_RC_SUCCESS;
});
}

STAPI_V2 st_return_t st_sim_report(st_context_v2_t pcxt, int level) noexcept
{
return st_guard::guarded(st_utils::get_cb(pcxt), "st_sim_report", [&]() -> st_return_t {
    if (level < RunnerStatistics::RAY_RECORDS ||
        level >= RunnerStatistics::STATISTICS_COUNT)
        return st_return_code::ST_RC_INVALID_ARGUMENTS;
        
    st_context *cxt = st_utils::get_context(pcxt);
    SimulationRunner *runner = st_utils::get_runner(cxt);

    if (!runner->is_ready_to_report()) return st_return_code::ST_RC_RUNNER_NOT_READY_TO_REPORT;

    cxt->report_level = (RunnerStatistics)level;
    delete cxt->p_results;
    cxt->p_results = new SimulationResult();
    RunnerStatus sts = runner->report_simulation(cxt->p_results, level);

    if (sts != RunnerStatus::SUCCESS) return st_return_code::ST_RC_FAILURE;
    return st_return_code::ST_RC_SUCCESS;
});
}
