/*
STCORE_API: version 2
functions for interacting with new SimulationData/Runner/Results structure through json

(x: done, -: skipped, i: in progress, T: have TODO, blank: not done)

function name			    | stapi_v2.h/cpp | gtested | stapi_v2.py | unittested | h/cpp batch | py batch | unittested | legacy.py | unittested 
-------------------------------------------------------------------------------------------------------------------------------------------------
 st_create_context 					[x]			 [ ]		[x]			   [ ]			[-]			[ ]			[-]			[-]			  [ ]
 st_reset_context 					[x]			 [ ]		[x]			   [ ]			[-]			[ ]			[-]			[-]			  [ ]
 st_free_context 					[x]			 [ ]		[x]			   [ ]			[-]			[ ]			[-]			[-]			  [ ]
 st_read_input_json 				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_set_simulation_parameters 		[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_sim_params 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_sim_errors 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_sim_location 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_sim_tolerance 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_get_simulation_parameters 		[x]			 [x]		[x]			   [x]			[-]			[ ]			[-]			[ ]			  [ ]
 st_num_optics 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_add_optical_properties_set 		[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [x]
 st_get_optical_properties_set 		[x]			 [x]		[x]			   [x]			[-]			[ ]			[-]			[ ]			  [ ]
 st_delete_optic 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_clear_optics 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_num_elements 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_add_element 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [x]
 st_get_element 					[x]			 [x]		[x]			   [x]			[-]			[ ]			[-]			[ ]			  [ ]
 st_delete_element 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_clear_elements 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_enabled 				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_virtual 				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_xyz 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_aim 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_zrot 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_aperture 				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_surface 				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_optic 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_element_group 					[x]			 [x]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_add_sun 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [x]
 st_get_sun 						[T]			 [x]		[x]			   [x]			[-]			[ ]			[-]			[ ]			  [ ]
 st_sun_shape 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_sun_xyz 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_sun_position 					[T]			 [ ]		[x]			   [ ]			[x]			[ ]			[x]			[ ]			  [ ]
 st_sun_userdata 					[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_get_sun_az_zen 					[x]			 [x]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_get_sun_az_el 					[x]			 [x]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_get_sun_vector 					[x]			 [x]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_get_installed_runners 			[x]			 [x]		[x]			   [ ]			[-]			[ ]			[-]			[ ]			  [ ]
 st_is_runner_installed 			[x]			 [x]		[x]			   [ ]			[-]			[ ]			[-]			[ ]			  [ ]
 st_sim_setup 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_sim_run_v2 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_sim_report 						[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_write_results_csv 				[x]			 [x]		[x]			   [ ]			[x]			[ ]			[x]			[ ]			  [ ]
 st_write_group_results_json		[x]			 [x]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_num_intersections				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[ ]			  [ ]
 st_locations 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[-]			  [ ]
 st_cosines 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[-]			  [ ]
 st_elementmap 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[-]			  [ ]
 st_stagemap 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[-]			  [ ]
 st_raynumbers 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[-]			  [ ]
 st_sun_stats 	     				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_get_results_data   				[x]			 [x]		[x]			   [x]			[x]			[ ]			[x]			[x]			  [ ]
 st_calc_zrot_azel   				[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_calc_euler_angles 				[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_transform_to_local 				[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_transform_to_reference 			[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_matrix_vector_mult 				[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_calc_transform_matrices 		[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_matrix_transpose 				[ ]			 [ ]		[ ]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_batch 							[i,T]		 [ ]		[x]			   [ ]			[ ]			[ ]			[ ]			[ ]			  [ ]
-------------------------------------------------------------------------------------------------------------------------------------------------
other items
-------------------------------------------------------------------------------------------------------------------------------------------------
 STAPIv2.__check_return_code  		[-]			 [-]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_return_code error messages		[-]			 [-]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 st_return_code warning messages	[-]			 [-]		[x]			   [x]			[ ]			[ ]			[ ]			[ ]			  [ ]
 STAPIv2.generate_api_call  		[-]			 [-]		[x]			   [i]			[ ]			[ ]			[ ]			[ ]			  [ ]
 legacy.write_soltrace_input_file	[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[x]			  [ ]
 tower demo					  		[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[-]			  [i]
 heliostat template					[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[-]			  [ ]
 linear fresnel template			[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[-]			  [ ]
 parabolic trough template			[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[-]			  [ ]
 parabolic dish template			[-]			 [-]		[-]			   [-]			[-]			[-]			[-]			[-]			  [ ]
 point.__repr__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__bool__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__float__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__int__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__iter__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__get_set_item__ 			[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__len__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__negation__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__abs__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__add__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__radd__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__iadd__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__sub__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__rsub__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__isub__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__mul__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__rmul__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__imul__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__floordiv__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__ifloordiv__				[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__truediv__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__itruediv__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__matmul__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__imatmul__					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__eq__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__neq__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__lt__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__gt__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__lte__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.__gte__						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.reduce						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.radius						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.unitize						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 point.as_list						[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
 Point.from_list					[-]			 [-]		[x]			   [x]			[-]			[-]			[-]			[-]			  [-]
-------------------------------------------------------------------------------------------------------------------------------------------------
 */

#ifndef __soltraceapi_v2_h
#define __soltraceapi_v2_h

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef _STAPI_V2_DLL_
	#ifdef STAPI_V2_EXPORTS
	#define STAPI_V2 __declspec(dllexport)
	#else
	#define STAPI_V2 __declspec(dllimport)
	#endif
#else
	#define STAPI_V2
#endif

#ifndef STAPI_V2
#define STAPI_V2
#endif

#ifdef __cplusplus
	#define STAPI_NOEXCEPT noexcept
	#define STAPI_ENUM_BASE(t) : t
#else
	#define STAPI_NOEXCEPT
	#define STAPI_ENUM_BASE(t)
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef M_PI
	#define M_PI 3.141592653589793238462643
#endif

typedef uint32_t st_uint_t;

/* changing return code convention from v1
   to be in line with industry convention.
   i.e. 0 for success, non-zero for other. */
typedef st_uint_t st_return_t;

typedef enum st_return_code STAPI_ENUM_BASE(st_return_t) {
	ST_RC_SUCCESS = 0,
	ST_RC_FAILURE,
	ST_RC_CANCEL,
	ST_RC_CONTEXT_NOT_FOUND,
	ST_RC_DATA_NOT_FOUND,
	ST_RC_RUNNER_NOT_FOUND,
	ST_RC_RESULT_NOT_FOUND,
	ST_RC_INVALID_ARGUMENTS,
	ST_RC_DATA_INSERTION_FAILURE,
	ST_RC_DATA_VALUE_NOT_FOUND,
	ST_RC_RUNNER_INILIALIZE_FAILURE,
	ST_RC_RUNNER_SETUP_ERROR,
	ST_RC_RUNNER_SETUP_FAILURE,
	ST_RC_RUNNER_NOT_READY_TO_RUN,
	ST_RC_RUNNER_NOT_READY_TO_REPORT,
	ST_RC_RESULT_NOT_REPORTED,
	ST_RC_RESULT_CAPACITY_TOO_SMALL,
	ST_RC_EXCEPTION,
	ST_RC_BAD_ALLOCATION,
	ST_RC_UKNOWN_CPP_EXCEPTION,

	ST_RC_WARNING_FELLBACK_FROM_EMBREE,
	ST_RC_WARNING_FELLBACK_FROM_OPTIX,
	ST_RC_WARNING_ARGUMENT_IGNORED_BY_RUNNER,
	ST_RC_WARNING_MAX_RAYS,
	ST_RC_WARNING_SUN_SHAPE_IGNORED,
	ST_RC_WARNING_GROUP_IGNORED,
	ST_RC_WARNING_NOT_FOUND,
	ST_RC_WARNING_TOLERANCE_PLACE_HOLDER,

	ST_RC_COUNT /* sentinel (not a valid return type) */
} st_return_code;

/* returns st_return_code::ST_RC_SUCCESS if code is st_return_code::ST_RC_SUCCESS and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_success(st_return_t code) STAPI_NOEXCEPT;

/* returns st_return_code::ST_RC_SUCCESS if code is an error code and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_error(st_return_t code) STAPI_NOEXCEPT;

/* returns st_return_code::ST_RC_SUCCESS if code is a warning code and st_return_code::ST_RC_FAILURE otherwise */
STAPI_V2 st_return_t st_is_warning(st_return_t code) STAPI_NOEXCEPT;

#ifndef DEFAULT_NUM_THREADS
#define DEFAULT_NUM_THREADS 8
#endif

typedef enum st_runner_type_t STAPI_ENUM_BASE(st_uint_t) {
	ST_RUNNER_NATIVE = 0,   /* 0 */
	ST_RUNNER_OPTIX,        /* 1 */
	ST_RUNNER_EMBREE,		/* 2 */
	ST_RUNNER_COUNT         /* sentinel (not a valid runner) */
} st_runner_type_t;

// TODO: need better solution than this
// spcm -> Solar Position Calculator Method
typedef enum st_spcm STAPI_ENUM_BASE(st_uint_t) {
    ST_SPCM_LEGACY = 0,
    ST_SPCM_DUFFIE,
    ST_SPCM_SOLPOS,
    ST_SPCM_SPA_ORIGINAL,
    ST_SPCM_SPA,
    ST_SPCM_COUNT /* sentinel */
} st_spcm;

typedef enum st_runner_statistics STAPI_ENUM_BASE(st_uint_t) {
	ST_RS_RAY_RECORDS = 0, // current default behavior is level = 0, and it reports all ray records
	ST_RS_GROUPED_COUNTS,  // only available if the runner has been set up with groups
	ST_RS_ALL,             // same constraint as above
	ST_RS_COUNT // sentinel
} st_runner_statistics;

typedef int (*p_callback)(const char* loc, const char* msg);

typedef void* st_context_v2_t;

////////////////////////////////
// SolTrace Context Functions //
////////////////////////////////

// functions for SolTrace context management
STAPI_V2 st_return_t st_create_context(st_context_v2_t* pcxt, p_callback cb) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_reset_context(st_context_v2_t pcxt) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_free_context(st_context_v2_t pcxt) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_locate_context(st_context_v2_t pcxt, const char *path) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_set_callback(st_context_v2_t pcxt, p_callback cb) STAPI_NOEXCEPT;

////////////////////////////////
// Simlulation Data Functions //
////////////////////////////////

// functions for SolTrace data management
// functions for simulation data management thru json strings
STAPI_V2 st_return_t st_read_input_json(st_context_v2_t pcxt, const char *json) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_read_input_json_file(st_context_v2_t pcxt, const char *filename) STAPI_NOEXCEPT;

// functions for simulation data management directly
typedef struct args_simulation_parameters {
	uint64_t number_of_rays;
	uint64_t max_number_of_rays;
	uint64_t seed;
	double 	 tolerance;
	double 	 latitude;
	double 	 longitude;
	bool 	 include_sun_shape_errors;
	bool 	 include_optical_errors;
} args_simulation_parameters;
STAPI_V2 st_return_t st_set_simulation_parameters(st_context_v2_t pcxt, args_simulation_parameters *params) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_rays(st_context_v2_t pcxt,
								 uint64_t   	 raycount,
								 uint64_t   	 maxcount) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_errors(st_context_v2_t pcxt,
								   bool			   include_sun_shape,
								   bool			   include_optics) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_location(st_context_v2_t pcxt,
								     double		     latitude,
								     double		     longitude) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_tolerance(st_context_v2_t pcxt, double tolerance) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_seed(st_context_v2_t pcxt, uint64_t seed) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_simulation_parameters(st_context_v2_t pcxt, args_simulation_parameters *params) STAPI_NOEXCEPT;

// functions to add/remove/set optical properties
STAPI_V2 st_return_t st_num_optics(st_context_v2_t pcxt, uint64_t *num_optics) STAPI_NOEXCEPT;
typedef struct args_optical_properties_face {
	double transmissivity;
	double reflectivity;
	double slope_error;
	double specularity_error;
	char   error_distribution_type;
} args_optical_properties_face;
typedef struct args_optical_properties_set {
	const char *name;
	double 	   refraction_index_front;
	double 	   refraction_index_back;
	st_uint_t  type; // 1 = refraction, otherwise reflection
} args_optical_properties_set;
STAPI_V2 st_return_t st_add_optical_properties_set(st_context_v2_t 				pcxt, 
												   args_optical_properties_set 	*opt_set,
												   args_optical_properties_face *front, 
												   args_optical_properties_face *back, 
												   uint64_t 				    *optic_id) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_optical_properties_set(st_context_v2_t 				pcxt, 
												   uint64_t 					optic_id,
												   args_optical_properties_set 	*opt_set,
												   args_optical_properties_face *front, 
												   args_optical_properties_face *back) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_delete_optic(st_context_v2_t pcxt, st_uint_t idx) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_clear_optics(st_context_v2_t pcxt) STAPI_NOEXCEPT;

// functions to add/remove elements
STAPI_V2 st_return_t st_num_elements(st_context_v2_t pcxt, uint64_t *num_elements) STAPI_NOEXCEPT;
typedef struct args_element {
	double  x;
	double  y;
	double  z;
	double  ax;
	double  ay;
	double  az;
	double  zrot;
	bool    enabled_flag;
	bool    virtual_flag;
	int32_t group;
} args_element;
typedef struct args_geometry {
	double a_params[8];
	double s_params[8];
	char   ap;
	char   surf;
} args_geometry;
STAPI_V2 st_return_t st_add_element(st_context_v2_t pcxt,
									args_element    *args,
									int64_t    		opt_id,
									args_geometry	*geom,
									uint64_t   		*element_id) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_element(st_context_v2_t pcxt,
									uint64_t   		element_id,
									args_element    *args,
									int64_t    		*opt_id,
									args_geometry	*geom) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_element_area(st_context_v2_t pcxt,
                                         uint64_t 		 idx,
                                         double 		 *area) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_delete_element(st_context_v2_t pcxt, st_uint_t idx) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_clear_elements(st_context_v2_t pcxt) STAPI_NOEXCEPT;
// functions to modify elements
STAPI_V2 st_return_t st_element_enabled(st_context_v2_t pcxt,
										st_uint_t 		idx,
										bool 			enabled_flag) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_virtual(st_context_v2_t pcxt,
										st_uint_t 		idx,
										bool 			virtual_flag) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_xyz(st_context_v2_t pcxt, 
									st_uint_t 		idx,
									double 	  		x,
									double 	  		y,
									double 	  		z) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_aim(st_context_v2_t pcxt, 
									st_uint_t 		idx,
									double 	  		ax,
									double 	  		ay,
									double 	  		az) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_zrot(st_context_v2_t pcxt,
									 st_uint_t 		 idx,
									 double 		 zrot) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_aperture(st_context_v2_t pcxt,
                                         st_uint_t 	     idx,
                                         char      	     ap,
                                         double    	     params[8]) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_surface(st_context_v2_t pcxt,
                                        st_uint_t 	    idx,
                                        char      	    surf,
                                        double    	    params[8]) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_geometry(st_context_v2_t pcxt,
                                         st_uint_t 	     idx,
                                         args_geometry	 *geom) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_aperture_area(st_context_v2_t pcxt,
                                          args_geometry   *geom,
                                          double          *area) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_optic(st_context_v2_t pcxt,
									  st_uint_t 	  idx,
									  int64_t 	  	  opt_id) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_element_group(st_context_v2_t pcxt,
									  st_uint_t 	  idx,
									  int32_t   	  group) STAPI_NOEXCEPT;

// sun functions
typedef struct args_sun {
	st_uint_t npoints;
	double 	  x;
	double 	  y;
	double 	  z;
	double 	  sigma_halfwidth_csr;
	char   	  shape;
} args_sun;
STAPI_V2 st_return_t st_add_sun(st_context_v2_t pcxt,
								args_sun 		*args,
								double 		 	*angle,
								double 		 	*intensity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_sun(st_context_v2_t pcxt,
								args_sun 		*args,
								double 		 	**angle,
								double 		 	**intensity,
								st_uint_t 		npoints) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sun_shape(st_context_v2_t pcxt,
								  char   		  shape, 
								  double 		  sigma_halfwidth_csr) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sun_xyz(st_context_v2_t pcxt,
								double 			x,
								double 			y,
								double 			z) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sun_position(st_context_v2_t pcxt,
									 double  		 lat,
									 double  		 day,
									 double  		 hour,
									 double			 *x,
									 double			 *y,
									 double			 *z) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sun_userdata(st_context_v2_t pcxt,
									 st_uint_t 		 npoints,
									 double 		 *angle,
									 double 		 *intensity) STAPI_NOEXCEPT;
typedef struct args_sun_location {
	double latitude;
	double longitude;
	double timeZone;
	double altitude;
} args_sun_location;
typedef struct args_sun_datetime {
	int year;
	int month;
	int day;
	int hour;
	int minute;
	int second;
} args_sun_datetime;
STAPI_V2 st_return_t st_get_sun_az_zen(st_context_v2_t   pcxt,
									   int				 calc,
									   args_sun_location *loc,
									   args_sun_datetime *dt,
									   double 			 *azimuth,
									   double 			 *zenith) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_sun_az_el(st_context_v2_t   pcxt,
									  int				calc,
									  args_sun_location *loc,
									  args_sun_datetime *dt,
									  double 			*azimuth,
									  double 			*elevation) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_get_sun_vector(st_context_v2_t   pcxt,
									   int				 calc,
									   args_sun_location *loc,
									   args_sun_datetime *dt,
									   double 			 *sun_x,
									   double 			 *sun_y,
									   double 			 *sun_z) STAPI_NOEXCEPT;

// functions for writing input files for SolTrace
STAPI_V2 st_return_t st_export_json_file(st_context_v2_t pcxt, const char *filename) STAPI_NOEXCEPT;

//////////////////////////////////
// Simlulation Runner Functions //
//////////////////////////////////

// functions for SolTrace runner management
// NOTE: following two functions are static ie don't require pcxt
STAPI_V2 st_return_t st_get_installed_runners(uint8_t *installed) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_is_runner_installed(st_runner_type_t type,
                                            bool             *installed) STAPI_NOEXCEPT;
typedef struct args_runner_configuration {
	uint64_t num_threads;
	uint64_t max_depth;
	bool	 as_power_tower;
} args_runner_configuration;
STAPI_V2 st_return_t st_sim_setup(st_context_v2_t  			pcxt, 
								  st_runner_type_t 			runner_type,
								  args_runner_configuration *config) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_run_v2(st_context_v2_t pcxt) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sim_report(st_context_v2_t pcxt, int level) STAPI_NOEXCEPT;

///////////////////////////////////
// Simlulation Results Functions //
///////////////////////////////////

// functions for dumping results to file
// suggested precision = 12, indent = 4
STAPI_V2 st_return_t st_write_results_csv(st_context_v2_t pcxt, 
										  const char 	  *filename, 
										  int 			  precision) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_write_group_results_json(st_context_v2_t pcxt, 
										         const char 	 *filename, 
										         int 			 precision,
                                                 int             indent) STAPI_NOEXCEPT;

// functions to get results directly
STAPI_V2 st_return_t st_num_intersections(st_context_v2_t pcxt, uint64_t *num_intersections) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_locations(st_context_v2_t pcxt,
								  double 		  *loc_x,
								  double 		  *loc_y,
								  double 		  *loc_z, 
								  uint64_t 		  capacity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_cosines(st_context_v2_t pcxt,
							 	double 		    *cos_x,
							 	double 		    *cos_y,
							 	double 		    *cos_z, 
								uint64_t 		capacity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_elementmap(st_context_v2_t pcxt,
								   uint64_t 	   *element_map, 
								   uint64_t 	   capacity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_stagemap(st_context_v2_t pcxt,
								 uint64_t 		 *stage_map, 
								 uint64_t 		 capacity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_raynumbers(st_context_v2_t pcxt,
								   uint64_t 	   *ray_numbers, 
								   uint64_t 	   capacity) STAPI_NOEXCEPT;
STAPI_V2 st_return_t st_sun_stats(st_context_v2_t pcxt,
								  double 		  *width,
								  double 		  *height,
								  double 		  *area,
								  uint64_t	  	  *nsunrays) STAPI_NOEXCEPT;
typedef struct args_results_data {
	double 	 *loc_x;
	double 	 *loc_y;
	double 	 *loc_z;
	double 	 *cos_x;
	double 	 *cos_y;
	double 	 *cos_z;
	uint64_t *element_map;
	uint64_t *stage_map;
	uint64_t *ray_numbers;
	uint64_t capacity;
} args_results_data;
STAPI_V2 st_return_t st_get_results_data(st_context_v2_t pcxt, args_results_data *data) STAPI_NOEXCEPT;

// functions to get grouped results directly
STAPI_V2 st_return_t st_num_groups(st_context_v2_t pcxt, size_t *num_groups) STAPI_NOEXCEPT;
typedef struct args_group_result {
	uint64_t *absorb_previous_group;
	uint64_t *reflect_previous_group;
	uint64_t *transmit_previous_group;
	uint64_t *virtual_previous_group;
	uint64_t absorb_count, reflect_count, transmit_count, virtual_count;
	uint64_t absorb_sun_previous, reflect_sun_previous, transmit_sun_previous, virtual_sun_previous;
	size_t   previous_group_capacity;
	int32_t  group_id;
} args_group_result;
STAPI_V2 st_return_t st_get_grouped_results_data(st_context_v2_t   pcxt,
												 args_group_result *data,
												 size_t 		   capacity) STAPI_NOEXCEPT;

typedef struct empty_args { char c_cpp_compatible; } empty_args;

/*
create simualtion information -> st_context_v2_t st_create_context_v2();
free simualtion information   -> int st_free_context_v2(st_context_v2_t pcxt):

- simulation parameter setup
	set threads 			  -> int st_num_threads(st_context_v2_t pcxt, int n);
	set verbose 			  -> int st_verbose(st_context_v2_t pcxt, bool v);

- simlulation data set up
	read json 			      -> int st_read_input_json(st_context_v2_t pcxt, const char *json);

  - ray sources set up
	  add sun 			  	  -> int st_sun_v2(st_context_v2_t pcxt, const char *json);

  - optical property sets
	  add optical set  		  -> int st_add_optical_set(st_context_v2_t pcxt, const char *json);
	  add optical face 		  -> int st_add_optical_face(st_context_v2_t pcxt, const char *json);
  
  - no longer continuing support for stages
  
  - elements
	  add element  			  -> int st_add_element_v2(st_context_v2_t pcxt, const char *json);
	  add elements 			  -> int st_add_elements_v2(st_context_v2_t pcxt, const char *json);

- simulation runner
	setup  					  -> int st_sim_setup(st_context_v2_t pcxt, st_runner_type_t runner_type);
	run    					  -> int st_sim_run_v2(st_context_v2_t pcxt, st_uint_t seed, int (*callback)(...), void *data);
	report 					  -> int st_sim_report(st_context_v2_t pcxt, int level);

- simulation results
	write csv  				  -> int st_write_results_csv(st_context_v2_t pcxt, const char *filename);
	write json 				  -> int st_write_results_json(st_context_v2_t pcxt, const char *filename);*/

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
