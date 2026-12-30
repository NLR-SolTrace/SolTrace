import re

# glue_factory.py finds constants defined in stapi_v2.h and exposes
# them as glue. soltrace_constants holds constant information
# for the Python side of SolTrace, i.e. names of enum values
# that aren't from IntEnums, error/warning messages, or types
# defined in stapi_v2.h that are used in type hinting.
from enum import Enum, IntEnum
from pysoltrace import glue

# byte character / int enums for backwards compatibility
class optical_error_dist(Enum):
    GAUSSIAN     = b'g'
    PILLBOX      = b'p'
    DIFFUSE      = b'f'
    USER_DEFINED = b'd'

class sun_shape(Enum):
    GAUSSIAN     = b'g'
    PILLBOX      = b'p'
    BUIE_CSR     = b'b'
    USER_DEFINED = b'd'

class optical_interaction(IntEnum):
    REFRACTION = 1
    REFLECTION = 2

class aperture(Enum):
    CIRCLE                        = b'c'
    HEXAGON                       = b'h'
    EQUILATERAL_TRIANGLE          = b't'
    RECTANGLE                     = b'r'
    ANNULUS                       = b'a'
    SINGLE_AXIS_CURVATURE_SECTION = b'l'
    IRREGULAR_TRIANGLE            = b'i'
    IRREGULAR_QUADRILATERAL       = b'q'

class surface(Enum):
    SPHERE                = b's'
    PARABOLA              = b'p'
    HYPER                 = b'o'
    GENERAL_SPENCER_MURTY = b'g'
    FLAT                  = b'f'
    CONE                  = b'c'
    CYLINDER              = b't'
    TORUS                 = b'd'

######################################
# st_return_code name/message set up #
######################################

ST_RETURN_CODE_NAME = { code.value: code.name for code in glue.st_return_code }

# messages for return codes
ST_RETURN_CODE_ERROR_MSG = {
    glue.st_return_code.ST_RC_FAILURE:                    '',
    glue.st_return_code.ST_RC_CANCEL:                     'Simulation canceled.',
    glue.st_return_code.ST_RC_CONTEXT_NOT_FOUND:          'Context pointer could not be cast as context.',
    glue.st_return_code.ST_RC_DATA_NOT_FOUND:             'SimulationData pointer could not be found in context.',
    glue.st_return_code.ST_RC_RUNNER_NOT_FOUND:           'SimulationRunner pointer could not be found in context.',
    glue.st_return_code.ST_RC_RESULT_NOT_FOUND:           'SimulationResult pointer could not be found in context.',
    glue.st_return_code.ST_RC_INVALID_ARGUMENTS:          'Invalid arguments for stapi_v2 function.',
    glue.st_return_code.ST_RC_DATA_INSERTION_FAILURE:     'Unable to insert data into SimulationData.',
    glue.st_return_code.ST_RC_DATA_VALUE_NOT_FOUND:       'Data required for function was not found in SimulationData',
    glue.st_return_code.ST_RC_RUNNER_INILIALIZE_FAILURE:  'SimulationRunner could not be initialized.',
    glue.st_return_code.ST_RC_RUNNER_SETUP_ERROR:         'A runtime error was thrown when setting up SimulationRunner.',
    glue.st_return_code.ST_RC_RUNNER_SETUP_FAILURE:       'SimulationRunner could not be set up based on SimulationData provided.',
    glue.st_return_code.ST_RC_RUNNER_NOT_READY_TO_RUN:    'SimulationRunner is not ready to run. Set up the SimulationRunner.',
    glue.st_return_code.ST_RC_RUNNER_NOT_READY_TO_REPORT: 'SimulationRunner is not ready to report. Run the simulation.',
    glue.st_return_code.ST_RC_RESULT_NOT_REPORTED:        'Reporting level does not include this information. Change to appropriate level.',
    glue.st_return_code.ST_RC_RESULT_CAPACITY_TOO_SMALL:  'Capacity too small to write all results.',
    glue.st_return_code.ST_RC_EXCEPTION:                  'Exception raised. Check validity of the arguments passed to the '
                                                          'function called or of the JSON against SolTrace schema version used.',
    glue.st_return_code.ST_RC_BAD_ALLOCATION:             'Bad allocation.',
    glue.st_return_code.ST_RC_UKNOWN_CPP_EXCEPTION:       'Unknown C++ exception.',
}
ST_RETURN_CODE_WARNING_MSG = {
    glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_EMBREE:       'Requested EmbreeRunner, but is not installed. Fellback to NativeRunner.',
    glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_OPTIX:        'Requested OptixRunner, but is not installed. Fellback to NativeRunner.',
    glue.st_return_code.ST_RC_WARNING_ARGUMENT_IGNORED_BY_RUNNER: 'Requested a number of threads for OptixRunner. The argument does not apply '
                                                                  'to this runner type and was ignored.',
    glue.st_return_code.ST_RC_WARNING_MAX_RAYS:                   'Maximum number of rays reached.',
    glue.st_return_code.ST_RC_WARNING_SUN_SHAPE_IGNORED:          'Requested invalid sun shape. Default sun created with a Gaussian '
                                                                  'distribution with sigma = 4.65.',
    glue.st_return_code.ST_RC_WARNING_GROUP_IGNORED:              'Requested invalid group number. Setting element to ungrouped.',
    glue.st_return_code.ST_RC_WARNING_NOT_FOUND:                  'Requested an item that was not found.',
    glue.st_return_code.ST_RC_WARNING_TOLERANCE_PLACE_HOLDER:     'Tolerance is currently a place holder for a convergence target, and will not affect the'
                                                                  'simulation. Set to 0 to silence this warning.',
}

# used for extracting ctypes class name from str(ctypes obj)
CTYPES_RE = re.compile(r"(?<=<class 'ctypes\.)[A-Za-z_0-9.<>]+(?='>)")
