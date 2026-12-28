# ***THIS FILE IS GENERATED ON BUILD FOR THE API DO NOT MODIFY IT DIRECTLY***
# To modify, see the generation script glue_factory.py.

import ctypes, os, pathlib, sys
from enum import IntEnum

class has_defaults(ctypes.Structure):
    def __init__(self, *args, **kwargs):
        if len(self._field_defaults_):
            covered = set([f[0] for f in self._fields_[: len(args)]]) | set(kwargs.keys())
            for (fname, value) in self._field_defaults_:
                if fname not in covered: kwargs[fname] = value
        ctypes.Structure.__init__(self, *args, **kwargs)

class value_mixin:
    @property
    def value(self):
        return { field[0]: _f.value 
                           if hasattr(_f := getattr(self, field[0]), 'value') else 
                           _f 
                 for field in self._fields_ }

#################################################################
# the following definitions and classes are based on stapi_v2.h #
#################################################################

ST_API_VERSION_MAJOR = 0

ST_API_VERSION_MINOR = 1

ST_API_VERSION_PATCH = 0

ST_ABI_VERSION = 1

class st_struct_id(IntEnum):
    ST_ABI_INFO                  = 0
    ARGS_SIMULATION_PARAMETERS   = 1
    ARGS_OPTICAL_PROPERTIES_FACE = 2
    ARGS_OPTICAL_PROPERTIES_SET  = 3
    ARGS_ELEMENT                 = 4
    ARGS_GEOMETRY                = 5
    ARGS_SUN                     = 6
    ARGS_SUN_LOCATION            = 7
    ARGS_SUN_DATETIME            = 8
    ARGS_RUNNER_CONFIGURATION    = 9
    ARGS_RESULTS_DATA            = 10
    ARGS_GROUP_RESULT            = 11
    ST_STRUCT_COUNT              = 12

class st_abi_info_t(ctypes.Structure, value_mixin):
    _fields_ = [
        ("abi_version",   ctypes.c_uint32),
        ("version_major", ctypes.c_uint32),
        ("version_minor", ctypes.c_uint32),
        ("version_patch", ctypes.c_uint32),
        ("pointer_size",  ctypes.c_uint32),
        ("reserved",      ctypes.c_uint32),
    ]

st_uint_t = ctypes.c_uint32

st_return_t = ctypes.c_uint32

class st_return_code(IntEnum):
    SUCCESS                                      = 0
    FAILURE                                      = 1
    CANCEL                                       = 2
    CONTEXT_NOT_FOUND                            = 3
    DATA_NOT_FOUND                               = 4
    RUNNER_NOT_FOUND                             = 5
    RESULT_NOT_FOUND                             = 6
    INVALID_ARGUMENTS                            = 7
    DATA_INSERTION_FAILURE                       = 8
    DATA_VALUE_NOT_FOUND                         = 9
    RUNNER_INILIALIZE_FAILURE                    = 10
    RUNNER_NUMBER_THREADS_SEEDS_MISMATCH_FAILURE = 11
    RUNNER_SETUP_ERROR                           = 12
    RUNNER_SETUP_FAILURE                         = 13
    RUNNER_NOT_READY_TO_RUN                      = 14
    RUNNER_NOT_READY_TO_REPORT                   = 15
    RESULT_NOT_REPORTED                          = 16
    RESULT_CAPACITY_TOO_SMALL                    = 17
    EXCEPTION                                    = 18
    BAD_ALLOCATION                               = 19
    UKNOWN_CPP_EXCEPTION                         = 20
    WARNING_FELLBACK_FROM_EMBREE                 = 21
    WARNING_FELLBACK_FROM_OPTIX                  = 22
    WARNING_ARGUMENT_IGNORED_BY_RUNNER           = 23
    WARNING_MAX_RAYS                             = 24
    WARNING_SUN_SHAPE_IGNORED                    = 25
    WARNING_GROUP_IGNORED                        = 26
    WARNING_NOT_FOUND                            = 27
    WARNING_TOLERANCE_PLACE_HOLDER               = 28
    RETURN_COUNT                                 = 29

class st_runner_type_t(IntEnum):
    NATIVE       = 0
    OPTIX        = 1
    EMBREE       = 2
    RUNNER_COUNT = 3

class st_spcm(IntEnum):
    LEGACY           = 0
    DUFFIE           = 1
    SOLPOS           = 2
    SPA_ORIGINAL     = 3
    SPA              = 4
    CALCULATOR_COUNT = 5

class st_runner_statistics(IntEnum):
    RAY_RECORDS      = 0
    GROUPED_COUNTS   = 1
    ALL              = 2
    STATISTICS_COUNT = 3

st_context_v2_t = ctypes.c_void_p

class args_simulation_parameters(ctypes.Structure, value_mixin):
    _fields_ = [
        ("number_of_rays",           ctypes.c_uint64),
        ("max_number_of_rays",       ctypes.c_uint64),
        ("seed",                     ctypes.c_uint64),
        ("tolerance",                ctypes.c_double),
        ("latitude",                 ctypes.c_double),
        ("longitude",                ctypes.c_double),
        ("include_sun_shape_errors", ctypes.c_bool),
        ("include_optical_errors",   ctypes.c_bool),
    ]

class args_optical_properties_face(ctypes.Structure, value_mixin):
    _fields_ = [
        ("transmissivity",          ctypes.c_double),
        ("reflectivity",            ctypes.c_double),
        ("slope_error",             ctypes.c_double),
        ("specularity_error",       ctypes.c_double),
        ("error_distribution_type", ctypes.c_char),
    ]

class args_optical_properties_set(ctypes.Structure, value_mixin):
    _fields_ = [
        ("name",                   ctypes.c_char_p),
        ("refraction_index_front", ctypes.c_double),
        ("refraction_index_back",  ctypes.c_double),
        ("type",                   ctypes.c_uint32),
    ]

class args_element(has_defaults, value_mixin):
    _fields_ = [
        ("x",            ctypes.c_double),
        ("y",            ctypes.c_double),
        ("z",            ctypes.c_double),
        ("ax",           ctypes.c_double),
        ("ay",           ctypes.c_double),
        ("az",           ctypes.c_double),
        ("zrot",         ctypes.c_double),
        ("enabled_flag", ctypes.c_bool),
        ("virtual_flag", ctypes.c_bool),
        ("group",        ctypes.c_int32),
    ]

    _field_defaults_ = [
        ("group", -1),
    ]

class args_geometry(ctypes.Structure, value_mixin):
    _fields_ = [
        ("a_params", ctypes.c_double * 8),
        ("s_params", ctypes.c_double * 8),
        ("ap",       ctypes.c_char),
        ("surf",     ctypes.c_char),
    ]

class args_sun(ctypes.Structure, value_mixin):
    _fields_ = [
        ("npoints",             ctypes.c_uint32),
        ("x",                   ctypes.c_double),
        ("y",                   ctypes.c_double),
        ("z",                   ctypes.c_double),
        ("sigma_halfwidth_csr", ctypes.c_double),
        ("shape",               ctypes.c_char),
    ]

class args_sun_location(has_defaults, value_mixin):
    _fields_ = [
        ("latitude",  ctypes.c_double),
        ("longitude", ctypes.c_double),
        ("timeZone",  ctypes.c_double),
        ("altitude",  ctypes.c_double),
    ]

    _field_defaults_ = [
        ("altitude", 0.0),
    ]

class args_sun_datetime(has_defaults, value_mixin):
    _fields_ = [
        ("year",   ctypes.c_int),
        ("month",  ctypes.c_int),
        ("day",    ctypes.c_int),
        ("hour",   ctypes.c_int),
        ("minute", ctypes.c_int),
        ("second", ctypes.c_int),
    ]

    _field_defaults_ = [
        ("hour",   12),
        ("minute", 0),
        ("second", 0),
    ]

class args_runner_configuration(ctypes.Structure, value_mixin):
    _fields_ = [
        ("num_threads",    ctypes.c_uint64),
        ("max_depth",      ctypes.c_uint64),
        ("as_power_tower", ctypes.c_bool),
    ]

class args_results_data(ctypes.Structure, value_mixin):
    _fields_ = [
        ("loc_x",       ctypes.POINTER(ctypes.c_double)),
        ("loc_y",       ctypes.POINTER(ctypes.c_double)),
        ("loc_z",       ctypes.POINTER(ctypes.c_double)),
        ("cos_x",       ctypes.POINTER(ctypes.c_double)),
        ("cos_y",       ctypes.POINTER(ctypes.c_double)),
        ("cos_z",       ctypes.POINTER(ctypes.c_double)),
        ("element_map", ctypes.POINTER(ctypes.c_uint64)),
        ("stage_map",   ctypes.POINTER(ctypes.c_uint64)),
        ("ray_numbers", ctypes.POINTER(ctypes.c_uint64)),
        ("capacity",    ctypes.c_uint64),
    ]

class args_group_result(ctypes.Structure, value_mixin):
    _fields_ = [
        ("absorb_previous_group",   ctypes.POINTER(ctypes.c_uint64)),
        ("reflect_previous_group",  ctypes.POINTER(ctypes.c_uint64)),
        ("transmit_previous_group", ctypes.POINTER(ctypes.c_uint64)),
        ("virtual_previous_group",  ctypes.POINTER(ctypes.c_uint64)),
        ("absorb_count",            ctypes.c_uint64),
        ("reflect_count",           ctypes.c_uint64),
        ("transmit_count",          ctypes.c_uint64),
        ("virtual_count",           ctypes.c_uint64),
        ("absorb_sun_previous",     ctypes.c_uint64),
        ("reflect_sun_previous",    ctypes.c_uint64),
        ("transmit_sun_previous",   ctypes.c_uint64),
        ("virtual_sun_previous",    ctypes.c_uint64),
        ("group_id",                ctypes.c_int32),
    ]

class empty_args(ctypes.Structure, value_mixin):
    _fields_ = [
        ("c_cpp_compatible", ctypes.c_char),
    ]

###################################################################################################
# the following two functions are used to setup the ctypes function pointers for the SolTrace API #
###################################################################################################

def get_dll(path: str = '') -> ctypes.CDLL:
    if not os.path.exists(path):
        raise FileNotFoundError(f'Could not find DLL at {path}')

    if sys.platform == "win32":
        if isinstance(path, pathlib.Path):
            path = str(path.resolve())
        os.add_dll_directory(path.rsplit(os.sep, maxsplit=1)[0])
        return ctypes.WinDLL(path)
    else: return ctypes.CDLL(path)

def setup_dll(path: str = '') -> ctypes.CDLL:
    pdll = get_dll(path)

    pdll.st_get_abi_info.restype  = st_return_t
    pdll.st_get_abi_info.argtypes = [ctypes.c_uint32,
                                     ctypes.POINTER(st_abi_info_t)]

    pdll.st_struct_size.restype  = st_return_t
    pdll.st_struct_size.argtypes = [ctypes.c_uint32,
                                    ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_struct_field_offset.restype  = st_return_t
    pdll.st_struct_field_offset.argtypes = [ctypes.c_uint32,
                                            ctypes.c_uint32,
                                            ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_abi_check_version.restype  = st_return_t
    pdll.st_abi_check_version.argtypes = [ctypes.c_uint32,
                                          ctypes.c_uint32,
                                          ctypes.c_uint32,
                                          ctypes.c_uint32]

    pdll.st_is_success.restype  = st_return_t
    pdll.st_is_success.argtypes = [ctypes.c_uint32]

    pdll.st_is_error.restype  = st_return_t
    pdll.st_is_error.argtypes = [ctypes.c_uint32]

    pdll.st_is_warning.restype  = st_return_t
    pdll.st_is_warning.argtypes = [ctypes.c_uint32]

    pdll.st_create_context.restype  = st_return_t
    pdll.st_create_context.argtypes = [ctypes.POINTER(st_context_v2_t),
                                       ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p)]

    pdll.st_reset_context.restype  = st_return_t
    pdll.st_reset_context.argtypes = [ctypes.c_void_p]

    pdll.st_free_context.restype  = st_return_t
    pdll.st_free_context.argtypes = [ctypes.c_void_p]

    pdll.st_locate_context.restype  = st_return_t
    pdll.st_locate_context.argtypes = [ctypes.c_void_p,
                                       ctypes.c_char_p]

    pdll.st_set_callback.restype  = st_return_t
    pdll.st_set_callback.argtypes = [ctypes.c_void_p,
                                     ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p)]

    pdll.st_read_input_json.restype  = st_return_t
    pdll.st_read_input_json.argtypes = [ctypes.c_void_p,
                                        ctypes.c_char_p]

    pdll.st_read_input_json_file.restype  = st_return_t
    pdll.st_read_input_json_file.argtypes = [ctypes.c_void_p,
                                             ctypes.c_char_p]

    pdll.st_set_simulation_parameters.restype  = st_return_t
    pdll.st_set_simulation_parameters.argtypes = [ctypes.c_void_p,
                                                  ctypes.POINTER(args_simulation_parameters)]

    pdll.st_sim_rays.restype  = st_return_t
    pdll.st_sim_rays.argtypes = [ctypes.c_void_p,
                                 ctypes.c_uint64,
                                 ctypes.c_uint64]

    pdll.st_sim_errors.restype  = st_return_t
    pdll.st_sim_errors.argtypes = [ctypes.c_void_p,
                                   ctypes.c_bool,
                                   ctypes.c_bool]

    pdll.st_sim_location.restype  = st_return_t
    pdll.st_sim_location.argtypes = [ctypes.c_void_p,
                                     ctypes.c_double,
                                     ctypes.c_double]

    pdll.st_sim_tolerance.restype  = st_return_t
    pdll.st_sim_tolerance.argtypes = [ctypes.c_void_p,
                                      ctypes.c_double]

    pdll.st_sim_seed.restype  = st_return_t
    pdll.st_sim_seed.argtypes = [ctypes.c_void_p,
                                 ctypes.c_uint64]

    pdll.st_get_simulation_parameters.restype  = st_return_t
    pdll.st_get_simulation_parameters.argtypes = [ctypes.c_void_p,
                                                  ctypes.POINTER(args_simulation_parameters)]

    pdll.st_num_optics.restype  = st_return_t
    pdll.st_num_optics.argtypes = [ctypes.c_void_p,
                                   ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_add_optical_properties_set.restype  = st_return_t
    pdll.st_add_optical_properties_set.argtypes = [ctypes.c_void_p,
                                                   ctypes.POINTER(args_optical_properties_set),
                                                   ctypes.POINTER(args_optical_properties_face),
                                                   ctypes.POINTER(args_optical_properties_face),
                                                   ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_get_optical_properties_set.restype  = st_return_t
    pdll.st_get_optical_properties_set.argtypes = [ctypes.c_void_p,
                                                   ctypes.c_uint64,
                                                   ctypes.POINTER(args_optical_properties_set),
                                                   ctypes.POINTER(args_optical_properties_face),
                                                   ctypes.POINTER(args_optical_properties_face)]

    pdll.st_delete_optic.restype  = st_return_t
    pdll.st_delete_optic.argtypes = [ctypes.c_void_p,
                                     ctypes.c_uint32]

    pdll.st_clear_optics.restype  = st_return_t
    pdll.st_clear_optics.argtypes = [ctypes.c_void_p]

    pdll.st_num_elements.restype  = st_return_t
    pdll.st_num_elements.argtypes = [ctypes.c_void_p,
                                     ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_add_element.restype  = st_return_t
    pdll.st_add_element.argtypes = [ctypes.c_void_p,
                                    ctypes.POINTER(args_element),
                                    ctypes.c_int64,
                                    ctypes.POINTER(args_geometry),
                                    ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_get_element.restype  = st_return_t
    pdll.st_get_element.argtypes = [ctypes.c_void_p,
                                    ctypes.c_uint64,
                                    ctypes.POINTER(args_element),
                                    ctypes.POINTER(ctypes.c_int64),
                                    ctypes.POINTER(args_geometry)]

    pdll.st_get_element_area.restype  = st_return_t
    pdll.st_get_element_area.argtypes = [ctypes.c_void_p,
                                         ctypes.c_uint64,
                                         ctypes.POINTER(ctypes.c_double)]

    pdll.st_delete_element.restype  = st_return_t
    pdll.st_delete_element.argtypes = [ctypes.c_void_p,
                                       ctypes.c_uint32]

    pdll.st_clear_elements.restype  = st_return_t
    pdll.st_clear_elements.argtypes = [ctypes.c_void_p]

    pdll.st_element_enabled.restype  = st_return_t
    pdll.st_element_enabled.argtypes = [ctypes.c_void_p,
                                        ctypes.c_uint32,
                                        ctypes.c_bool]

    pdll.st_element_virtual.restype  = st_return_t
    pdll.st_element_virtual.argtypes = [ctypes.c_void_p,
                                        ctypes.c_uint32,
                                        ctypes.c_bool]

    pdll.st_element_xyz.restype  = st_return_t
    pdll.st_element_xyz.argtypes = [ctypes.c_void_p,
                                    ctypes.c_uint32,
                                    ctypes.c_double,
                                    ctypes.c_double,
                                    ctypes.c_double]

    pdll.st_element_aim.restype  = st_return_t
    pdll.st_element_aim.argtypes = [ctypes.c_void_p,
                                    ctypes.c_uint32,
                                    ctypes.c_double,
                                    ctypes.c_double,
                                    ctypes.c_double]

    pdll.st_element_zrot.restype  = st_return_t
    pdll.st_element_zrot.argtypes = [ctypes.c_void_p,
                                     ctypes.c_uint32,
                                     ctypes.c_double]

    pdll.st_element_aperture.restype  = st_return_t
    pdll.st_element_aperture.argtypes = [ctypes.c_void_p,
                                         ctypes.c_uint32,
                                         ctypes.c_char,
                                         ctypes.c_double * 8]

    pdll.st_element_surface.restype  = st_return_t
    pdll.st_element_surface.argtypes = [ctypes.c_void_p,
                                        ctypes.c_uint32,
                                        ctypes.c_char,
                                        ctypes.c_double * 8]

    pdll.st_element_geometry.restype  = st_return_t
    pdll.st_element_geometry.argtypes = [ctypes.c_void_p,
                                         ctypes.c_uint32,
                                         ctypes.POINTER(args_geometry)]

    pdll.st_get_aperture_area.restype  = st_return_t
    pdll.st_get_aperture_area.argtypes = [ctypes.c_void_p,
                                          ctypes.POINTER(args_geometry),
                                          ctypes.POINTER(ctypes.c_double)]

    pdll.st_element_optic.restype  = st_return_t
    pdll.st_element_optic.argtypes = [ctypes.c_void_p,
                                      ctypes.c_uint32,
                                      ctypes.c_int64]

    pdll.st_element_group.restype  = st_return_t
    pdll.st_element_group.argtypes = [ctypes.c_void_p,
                                      ctypes.c_uint32,
                                      ctypes.c_int32]

    pdll.st_add_sun.restype  = st_return_t
    pdll.st_add_sun.argtypes = [ctypes.c_void_p,
                                ctypes.POINTER(args_sun),
                                ctypes.POINTER(ctypes.c_double),
                                ctypes.POINTER(ctypes.c_double)]

    pdll.st_get_sun.restype  = st_return_t
    pdll.st_get_sun.argtypes = [ctypes.c_void_p,
                                ctypes.POINTER(args_sun),
                                ctypes.POINTER(ctypes.POINTER(ctypes.c_double)),
                                ctypes.POINTER(ctypes.POINTER(ctypes.c_double)),
                                ctypes.c_uint32]

    pdll.st_sun_shape.restype  = st_return_t
    pdll.st_sun_shape.argtypes = [ctypes.c_void_p,
                                  ctypes.c_char,
                                  ctypes.c_double]

    pdll.st_sun_xyz.restype  = st_return_t
    pdll.st_sun_xyz.argtypes = [ctypes.c_void_p,
                                ctypes.c_double,
                                ctypes.c_double,
                                ctypes.c_double]

    pdll.st_sun_position.restype  = st_return_t
    pdll.st_sun_position.argtypes = [ctypes.c_void_p,
                                     ctypes.c_double,
                                     ctypes.c_double,
                                     ctypes.c_double,
                                     ctypes.POINTER(ctypes.c_double),
                                     ctypes.POINTER(ctypes.c_double),
                                     ctypes.POINTER(ctypes.c_double)]

    pdll.st_sun_userdata.restype  = st_return_t
    pdll.st_sun_userdata.argtypes = [ctypes.c_void_p,
                                     ctypes.c_uint32,
                                     ctypes.POINTER(ctypes.c_double),
                                     ctypes.POINTER(ctypes.c_double)]

    pdll.st_get_sun_az_zen.restype  = st_return_t
    pdll.st_get_sun_az_zen.argtypes = [ctypes.c_void_p,
                                       ctypes.c_int,
                                       ctypes.POINTER(args_sun_location),
                                       ctypes.POINTER(args_sun_datetime),
                                       ctypes.POINTER(ctypes.c_double),
                                       ctypes.POINTER(ctypes.c_double)]

    pdll.st_get_sun_az_el.restype  = st_return_t
    pdll.st_get_sun_az_el.argtypes = [ctypes.c_void_p,
                                      ctypes.c_int,
                                      ctypes.POINTER(args_sun_location),
                                      ctypes.POINTER(args_sun_datetime),
                                      ctypes.POINTER(ctypes.c_double),
                                      ctypes.POINTER(ctypes.c_double)]

    pdll.st_get_sun_vector.restype  = st_return_t
    pdll.st_get_sun_vector.argtypes = [ctypes.c_void_p,
                                       ctypes.c_int,
                                       ctypes.POINTER(args_sun_location),
                                       ctypes.POINTER(args_sun_datetime),
                                       ctypes.POINTER(ctypes.c_double),
                                       ctypes.POINTER(ctypes.c_double),
                                       ctypes.POINTER(ctypes.c_double)]

    pdll.st_export_json_file.restype  = st_return_t
    pdll.st_export_json_file.argtypes = [ctypes.c_void_p,
                                         ctypes.c_char_p]

    pdll.st_get_installed_runners.restype  = st_return_t
    pdll.st_get_installed_runners.argtypes = [ctypes.POINTER(ctypes.c_uint8)]

    pdll.st_is_runner_installed.restype  = st_return_t
    pdll.st_is_runner_installed.argtypes = [ctypes.c_uint32,
                                            ctypes.POINTER(ctypes.c_bool)]

    pdll.st_sim_setup.restype  = st_return_t
    pdll.st_sim_setup.argtypes = [ctypes.c_void_p,
                                  ctypes.c_uint32,
                                  ctypes.POINTER(args_runner_configuration)]

    pdll.st_sim_run_v2.restype  = st_return_t
    pdll.st_sim_run_v2.argtypes = [ctypes.c_void_p]

    pdll.st_sim_report.restype  = st_return_t
    pdll.st_sim_report.argtypes = [ctypes.c_void_p,
                                   ctypes.c_int]

    pdll.st_write_results_csv.restype  = st_return_t
    pdll.st_write_results_csv.argtypes = [ctypes.c_void_p,
                                          ctypes.c_char_p,
                                          ctypes.c_int]

    pdll.st_write_group_results_json.restype  = st_return_t
    pdll.st_write_group_results_json.argtypes = [ctypes.c_void_p,
                                                 ctypes.c_char_p,
                                                 ctypes.c_int,
                                                 ctypes.c_int]

    pdll.st_num_intersections.restype  = st_return_t
    pdll.st_num_intersections.argtypes = [ctypes.c_void_p,
                                          ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_locations.restype  = st_return_t
    pdll.st_locations.argtypes = [ctypes.c_void_p,
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.c_uint64]

    pdll.st_cosines.restype  = st_return_t
    pdll.st_cosines.argtypes = [ctypes.c_void_p,
                                ctypes.POINTER(ctypes.c_double),
                                ctypes.POINTER(ctypes.c_double),
                                ctypes.POINTER(ctypes.c_double),
                                ctypes.c_uint64]

    pdll.st_elementmap.restype  = st_return_t
    pdll.st_elementmap.argtypes = [ctypes.c_void_p,
                                   ctypes.POINTER(ctypes.c_uint64),
                                   ctypes.c_uint64]

    pdll.st_stagemap.restype  = st_return_t
    pdll.st_stagemap.argtypes = [ctypes.c_void_p,
                                 ctypes.POINTER(ctypes.c_uint64),
                                 ctypes.c_uint64]

    pdll.st_raynumbers.restype  = st_return_t
    pdll.st_raynumbers.argtypes = [ctypes.c_void_p,
                                   ctypes.POINTER(ctypes.c_uint64),
                                   ctypes.c_uint64]

    pdll.st_sun_stats.restype  = st_return_t
    pdll.st_sun_stats.argtypes = [ctypes.c_void_p,
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.POINTER(ctypes.c_double),
                                  ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_get_results_data.restype  = st_return_t
    pdll.st_get_results_data.argtypes = [ctypes.c_void_p,
                                         ctypes.POINTER(args_results_data)]

    pdll.st_num_groups.restype  = st_return_t
    pdll.st_num_groups.argtypes = [ctypes.c_void_p,
                                   ctypes.POINTER(ctypes.c_size_t)]

    pdll.st_get_grouped_results_data.restype  = st_return_t
    pdll.st_get_grouped_results_data.argtypes = [ctypes.c_void_p,
                                                 ctypes.POINTER(args_group_result),
                                                 ctypes.c_size_t]

    return pdll

