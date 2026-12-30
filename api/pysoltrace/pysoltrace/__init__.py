__version__ = "0.0.1"

import ctypes, os, sys
from enum import IntEnum
from pathlib import Path

# Development tree, if present, wins over the installed production copy.
# for pylance in development tree add the following to .vscode/settings.json 
# "python.analysis.extraPaths": ["**/api/pysoltrace", "**/api/nvsoltrace"]
_dev = Path(__file__).resolve().parents[2] / "nvsoltrace"
if _dev.is_dir():
    sys.path.insert(0, str(_dev))

class glue_type(IntEnum):
    PYSOLTRACE = 0
    NVSOLTRACE = 1

try:
    from nvsoltrace import glue
    BACKEND = glue_type.NVSOLTRACE
except (ImportError, ModuleNotFoundError, OSError):
    from pysoltrace import glue
    BACKEND = glue_type.PYSOLTRACE

# no outside of pysoltrace dependencies
from pysoltrace.point import Point
from pysoltrace import soltrace_json
# depend on other pysoltrace modules
from pysoltrace import math_utils # Point
from pysoltrace import soltrace_constants # glue
from pysoltrace import soltrace_structs # glue
from pysoltrace.api import api, STAPIv2Exception, STAPIv2Warning, SessionClosedError # soltrace_constants, soltrace_structs

def ensure_abi():
    abi_info = api.get_abi_info()

    # check abi version, api version, and pointer size
    if abi_info['abi_version'] != glue.ST_ABI_VERSION:
        raise ImportError('Binary ABI version is not the same as the Python glue.')
    if abi_info['version_major'] != glue.ST_API_VERSION_MAJOR \
       or abi_info['version_minor'] != glue.ST_API_VERSION_MINOR \
       or abi_info['version_patch'] != glue.ST_API_VERSION_PATCH:
        raise ImportError('Binary API version is not the same as the Python glue.')
    if abi_info['pointer_size'] != ctypes.sizeof(ctypes.c_void_p):
        raise ImportError('Expected pointer size of binary is not the same as current system.')

    # check struct sizes and offsets
    for struct_id in glue.st_struct_id:
        # if at end, stop
        if struct_id.value == glue.st_struct_id.ST_STRUCT_COUNT.value:
            break

        # get struct class
        struct_class_name = struct_id.name.lower()
        try:
            struct = getattr(glue, struct_class_name)
        except AttributeError:
            struct = getattr(glue, f'{struct_class_name}_t')

        # check struct size
        struct_size = api.struct_size(struct_id.value)
        c_sizeof = ctypes.sizeof(struct)
        if c_sizeof != struct_size:
            raise ImportError(f'Binary expects {struct_class_name} to be size {struct_size}, but it is {c_sizeof}')

        # check struct offsets
        for i in range(len(struct._fields_)):
            field_offset = api.struct_field_offset(struct_id.value, i)
            field = getattr(struct, struct._fields_[i][0])

            if field.offset != field_offset:
                raise ImportError(f'Binary expects {struct_class_name}.{struct._fields_[i][0]} to be offset by {field_offset}, but it is {field.offset}')

ensure_abi()

from pysoltrace.legacy import legacy as PySolTrace # api, soltrace_json, math_utils, Point

# from pysoltrace import cst_templates as cst # PySolTrace

__all__ = [
    'BACKEND',
    'glue',
    'glue_type',
    'math_utils',
    'Point',
    'PySolTrace',
    'soltrace_constants',
    'soltrace_json',
    'soltrace_structs',
    'api',
    'STAPIv2Exception',
    'STAPIv2Warning',
    'SessionClosedError',
    # 'cst'
]

"""
Create context handle for API                      -> st_create_context
Reset data at handle                               -> st_reset_context
Free handle                                        -> st_free_context
Import SolTrace data from string                   -> st_read_input_json
Import SolTrace data from json file                -> st_read_input_json_file
Set all simulation parameters                      -> st_set_simulation_parameters
Set ray counts and power tower parameters (legacy) -> st_sim_params
Set ray counts parameters                          -> st_sim_rays
Set power tower parameter                          -> st_sim_power_tower
Set sun and optical error parameters               -> st_sim_errors
Set latitude and longitude parameters              -> st_sim_location
Set convergence tolerence parameter                -> st_sim_tolerance
Get current parameters                             -> st_get_simulation_parameters
Get number of optical property sets                -> st_num_optics
Add optical property set                           -> st_add_optical_properties_set
Get optical property set                           -> st_get_optical_properties_set
Delete optical property set                        -> st_delete_optic
Delete all optical property sets                   -> st_clear_optics
Get number of elements                             -> st_num_elements
Add element                                        -> st_add_element
Get element                                        -> st_get_element
Delete element                                     -> st_delete_element
Delete all elements                                -> st_clear_elements
Set if element is enabled                          -> st_element_enabled
Set if element is virtual                          -> st_element_virtual
Set element origin/position                        -> st_element_xyz
Set element aim point                              -> st_element_aim
Set element z rotation                             -> st_element_zrot
Set element aperture                               -> st_element_aperture
Set element surface                                -> st_element_surface
Set element optical property set                   -> st_element_optic
Set element group                                  -> st_element_group
Add sun                                            -> st_add_sun
Get sun                                            -> st_get_sun
Set sun shape                                      -> st_sun_shape
Set sun position                                   -> st_sun_xyz
Get sun position (legacy)                          -> st_sun_position
Set user-defined sun                               -> st_sun_userdata
Get sun azimuth/zenith angles                      -> st_get_sun_az_zen
Get sun azimuth/elevation angles                   -> st_get_sun_az_el
Get sun position                                   -> st_get_sun_vector
Write SolTrace JSON file                           -> st_export_json_file
Get which runners are installed (contextless)      -> st_get_installed_runners
Get if a runner is installed (contextless)         -> st_is_runner_installed
Set up SolTrace runner                             -> st_sim_setup
Run SolTrace simulation                            -> st_sim_run_v2
Report SolTrace simulation                         -> st_sim_report
Write ray record result to CSV                     -> st_write_results_csv
Write group results to JSON                        -> st_write_group_results_json
Get number of intersections in simulation          -> st_num_intersections
Get ray intersection locations                     -> st_locations
Get ray intersection directions                    -> st_cosines
Get elements intersected                           -> st_elementmap
Get stages intersected (legacy)                    -> st_stagemap
Get ray ids                                        -> st_raynumbers
Get sun plane size and number of generated rays    -> st_sun_stats
Get struct of results                              -> st_get_results_data
"""