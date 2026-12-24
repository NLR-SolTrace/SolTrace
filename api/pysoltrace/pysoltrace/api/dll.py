import ctypes, os, pathlib, sys
from pysoltrace import glue, BACKEND, glue_type

# find cpu dll, overritten with gpu dll finder if found 
def find_dll() -> pathlib.Path:
    _path = pathlib.Path(__file__).parent.parent.resolve() / 'bin'
    assert _path.exists(), f"Could not find SolTrace DLL at {_path}"
                
    if sys.platform == "win32":
        _lib_name = "stapi_v2.dll"
    elif sys.platform == "darwin":
        _lib_name = "stapi_v2.dylib"
    else:
        _lib_name = "stapi_v2.so"

    return _path / _lib_name

_find_optix_dll = None
try:
    # search for nvsoltrace binary
    from nvsoltrace import find_dll as _nvfd
    _find_optix_dll = _nvfd
except (ImportError, ModuleNotFoundError, OSError):
    if BACKEND == glue_type.NVSOLTRACE:
        raise ImportError('backend indicates that nvsoltrace was found, however the dll finder could not be imported.')
    
if _find_optix_dll != None:
    try:
        _find_optix_dll()
        find_dll = _find_optix_dll
    except AssertionError: pass

def setup_static_dll(path: str = ''):
    pdll = glue.get_dll(path)

    pdll.st_get_abi_info.restype  = glue.st_return_t
    pdll.st_get_abi_info.argtypes = [ctypes.c_uint32,
                                     ctypes.POINTER(glue.st_abi_info_t)]

    pdll.st_struct_size.restype  = glue.st_return_t
    pdll.st_struct_size.argtypes = [ctypes.c_uint32,
                                    ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_struct_field_offset.restype  = glue.st_return_t
    pdll.st_struct_field_offset.argtypes = [ctypes.c_uint32,
                                            ctypes.c_uint32,
                                            ctypes.POINTER(ctypes.c_uint64)]

    pdll.st_abi_check_version.restype  = glue.st_return_t
    pdll.st_abi_check_version.argtypes = [ctypes.c_uint32,
                                          ctypes.c_uint32,
                                          ctypes.c_uint32,
                                          ctypes.c_uint32]

    pdll.st_is_success.restype  = glue.st_return_t
    pdll.st_is_success.argtypes = [ctypes.c_uint32]

    pdll.st_is_error.restype  = glue.st_return_t
    pdll.st_is_error.argtypes = [ctypes.c_uint32]

    pdll.st_is_warning.restype  = glue.st_return_t
    pdll.st_is_warning.argtypes = [ctypes.c_uint32]

    pdll.st_get_installed_runners.restype  = glue.st_return_t
    pdll.st_get_installed_runners.argtypes = [ctypes.POINTER(ctypes.c_uint8)]

    pdll.st_is_runner_installed.restype  = glue.st_return_t
    pdll.st_is_runner_installed.argtypes = [ctypes.c_uint32,
                                            ctypes.POINTER(ctypes.c_bool)]

    return pdll

STATIC_DLL = setup_static_dll(find_dll())
