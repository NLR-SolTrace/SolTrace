/*
testing coverage across builds
*/

#ifndef STAPI_V2_ACROSS_BUILDS_H
#define STAPI_V2_ACROSS_BUILDS_H

#include <filesystem>
#include "../../../api/stapi_v2.h"
namespace fs = std::filesystem;

#define SETUP_TEST_CXT()                                  \
    st_context_v2_t pcxt;                                 \
    st_return_t code = st_create_context(&pcxt, nullptr); \
    EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);             \
    EXPECT_NE(pcxt, nullptr);

#define CLEANUP_TEST_CXT()                   \
    code = st_free_context(pcxt);            \
    EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);

#define LOAD_TEST_JSON()                           \
    std::string root = load_json();                \
    code = st_read_input_json(pcxt, root.c_str()); \
    EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);

///////////////////////
// Utility Functions //
///////////////////////

std::string load_json();

////////////////////////////////
// Simlulation Data Functions //
////////////////////////////////

// functions for simulation data management thru json strings
void call_stapi_v2_read_input_json(st_context_v2_t pcxt);
void call_stapi_v2_read_input_json_file(st_context_v2_t pcxt);

// functions for simulation data management directly
void call_stapi_v2_set_simulation_parameters(st_context_v2_t pcxt);
void call_stapi_v2_sim_rays(st_context_v2_t pcxt);
void call_stapi_v2_sim_errors(st_context_v2_t pcxt);
void call_stapi_v2_sim_location(st_context_v2_t pcxt);
void call_stapi_v2_sim_tolerance(st_context_v2_t pcxt);
void call_stapi_v2_sim_seed(st_context_v2_t pcxt);
void call_stapi_v2_get_simulation_parameters(st_context_v2_t pcxt);

// function for optical properties
void call_stapi_v2_add_optics(st_context_v2_t pcxt);
void call_stapi_v2_get_optic(st_context_v2_t pcxt);
void call_stapi_v2_remove_optics(st_context_v2_t pcxt);

// functions for elements
void call_stapi_v2_add_elements(st_context_v2_t pcxt);
void call_stapi_v2_get_element(st_context_v2_t pcxt);
void call_stapi_v2_remove_elements(st_context_v2_t pcxt);
void call_stapi_v2_toggle_element(st_context_v2_t pcxt);
void call_stapi_v2_element_xyz(st_context_v2_t pcxt);
void call_stapi_v2_element_aim(st_context_v2_t pcxt);
void call_stapi_v2_element_zrot(st_context_v2_t pcxt);
void call_stapi_v2_element_aperture(st_context_v2_t pcxt);
void call_stapi_v2_element_surface(st_context_v2_t pcxt);
void call_stapi_v2_element_geometry(st_context_v2_t pcxt);
void call_stapi_v2_element_optic(st_context_v2_t pcxt);
void call_stapi_v2_element_group(st_context_v2_t pcxt);

// sun functions
void call_stapi_v2_add_sun(st_context_v2_t pcxt);
void call_stapi_v2_get_sun(st_context_v2_t pcxt);
void call_stapi_v2_sun_shape(st_context_v2_t pcxt);
void call_stapi_v2_sun_xyz(st_context_v2_t pcxt);
void call_stapi_v2_sun_userdata(st_context_v2_t pcxt);
void call_stapi_v2_solar_calculator(st_context_v2_t pcxt);

//////////////////////////////////
// Simlulation Runner Functions //
//////////////////////////////////

void call_stapi_v2_sim_run_v2(st_context_v2_t  pcxt,
                              st_runner_type_t runner_type);
void call_stapi_v2_sim_report(st_context_v2_t  pcxt, 
                              st_runner_type_t runner_type);
void test_move_element(st_context_v2_t pcxt,
                       st_runner_type_t runner_type);

///////////////////////////////////
// Simlulation Results Functions //
///////////////////////////////////

void call_stapi_v2_write_results_csv(st_context_v2_t  pcxt, 
                                     st_runner_type_t runner_type, 
                                     const char       *filename);
void call_stapi_v2_write_group_results_json(st_context_v2_t  pcxt, 
                                            st_runner_type_t runner_type, 
                                            const char       *filename);
// functions to get results directly
void call_stapi_v2_locations(st_context_v2_t  pcxt,
                             st_runner_type_t runner_type);
void call_stapi_v2_cosines(st_context_v2_t  pcxt,
                           st_runner_type_t runner_type);
void call_stapi_v2_elementmap(st_context_v2_t  pcxt,
                              st_runner_type_t runner_type);
void call_stapi_v2_stagemap(st_context_v2_t  pcxt,
                            st_runner_type_t runner_type);
void call_stapi_v2_raynumbers(st_context_v2_t  pcxt,
                             st_runner_type_t runner_type);
void call_stapi_v2_sun_stats(st_context_v2_t  pcxt,
                             st_runner_type_t runner_type);
void call_stapi_v2_get_results_data(st_context_v2_t  pcxt,
                                    st_runner_type_t runner_type);
// functions to get grouped results directly
void call_stapi_v2_get_grouped_results_data(st_context_v2_t  pcxt,
                                            st_runner_type_t runner_type);

namespace api_testing 
{
    template <class F>
    void over_runners(F&& body)
    {
        bool installed;

        for (uint32_t t = st_runner_type_t::ST_RUNNER_NATIVE; t < st_runner_type_t::ST_RUNNER_COUNT; ++t)
        {
            st_is_runner_installed((st_runner_type_t)t, &installed);
            if (installed)
                body((st_runner_type_t)t);
            else
                std::cout << "Skipping runner " << t << ", not installed." << std::endl;
        }
    }

    template <class P>
    struct member_class;

    template <class T, class M>
    struct member_class<M T::*> { using type = T; };

    inline constexpr auto struct_offset = [](auto field) -> std::uint64_t {
        using T = typename member_class<decltype(field)>::type;

        alignas(T) unsigned char buf[sizeof(T)];
        T* obj = reinterpret_cast<T*>(buf);   // no T is actually constructed
        auto* addr = reinterpret_cast<unsigned char*>(std::addressof(obj->*field));
        return static_cast<std::uint64_t>(addr - buf);
    };
}
                                            
#endif
