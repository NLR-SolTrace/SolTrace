import atexit, os, pathlib, sys, warnings, weakref
from typing import Literal
from pathlib import Path
import orjson
import ctypes
from functools import partial
from colorama import just_fix_windows_console, Fore, Back, Style
just_fix_windows_console()

from pysoltrace import soltrace_constants as _STC, glue
from pysoltrace.api.dll import find_dll as _find_dll, STATIC_DLL as _STATIC_DLL
from pysoltrace.api.utils import check_return_code, st_function, STAPIv2Exception, STAPIv2Warning
from pysoltrace.api.session_context import SessionContext, context
from pysoltrace.api.runner import runner
from pysoltrace.api.data import data
from pysoltrace.api.parameters import parameters
from pysoltrace.api.result import result

@ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p)
def message_cb(loc, msg):
    sys.stdout.write(f"{Fore.MAGENTA}[stapi_v2] - Message callback triggered by ({loc.decode('utf-8')}){Style.RESET_ALL}: {msg.decode('utf-8')}\n")
    return 0

@ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p)
def testing_cb(loc, msg): return 0

#############################################################################
# STAPIv2 Class: wraps stapi_v2.{dll, so, dylib} with more Python-ish calls #
#############################################################################
class STAPIv2:
    __slots__ = ('parameters',
                 'data',
                 'runner',
                 'result',
                 '__session',
                 '__pdll',
                 '__testing',
                 '__benchmarking')
    
    def __init__(self, override_path: str = '', testing: bool = False, benchmarking: bool = False):
        dll_f = pathlib.Path(override_path).resolve() if len(override_path) else _find_dll()
        self.__pdll = glue.setup_dll(dll_f)
        
        self.__session = SessionContext.create(self.__pdll,
                                               message_cb if not testing else testing_cb,
                                               dll_f.parent,
                                               quiet = testing or benchmarking)

        self.parameters = parameters(self.__pdll, self.__session)
        self.data       = data(self.__pdll, self.__session)
        self.runner     = runner(self.__pdll, self.__session)
        self.result     = result(self.__pdll, self.__session)
        
        self.__testing      = testing
        self.__benchmarking = benchmarking

    def __repr__(self):
        rt = f'STAPIv2 Object at ({id(self.__pdll):#x})'
        rt += '\n' + '-' * len(rt) + '\n'

        runners = self.runner.get_installed()
        rt += f'Installed Runners: ' + ', '.join([k for k, v in runners.items() if v]) + '\n'
        max_key_len = max(len(str(k)) for k in self.__pdll.__dict__.keys())
        for k, v in self.__pdll.__dict__.items():
            rt += f'\n{str(k):<{max_key_len}}: {v}'
            if (isinstance(v, ctypes._CFuncPtr)):
                rt += f'\n{" " * max_key_len}: {[_STC.CTYPES_RE.search(str(arg)).group() for arg in v.argtypes]}'
        return rt

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.free()
    
    @property
    def closed(self) -> bool:
        return self.__session.closed

    def free(self):
        """Free the native context. Safe to call more than once."""
        self.__session.close()

    close = free

    def reset(self):
        # raises SessionClosedError if already freed
        self.__session.reset()
        if not self.__benchmarking:
            sys.stdout.write(f'Reset context ({self.__session.pcxt:#x})\n')

    @st_function
    def set_callback(self, cb: ctypes.CFUNCTYPE):
        return self.__pdll.st_set_callback(self.__session.pcxt, cb)

    @staticmethod
    def check_abi_version(abi_version: int, api_major: int, api_minor: int, pointer_size: int) -> bool:
        return _STATIC_DLL.st_abi_check_version(abi_version,
                                                api_major,
                                                api_minor,
                                                pointer_size) == glue.st_return_code.ST_RC_SUCCESS
    
    @staticmethod
    def get_abi_info() -> glue.st_abi_info_t:
        info = glue.st_abi_info_t()
        size = ctypes.sizeof(glue.st_abi_info_t)
        code = _STATIC_DLL.st_get_abi_info(size, info)
        check_return_code(code)
        return info.value

    @staticmethod
    def struct_size(id: int):
        size = ctypes.c_uint64()
        code = _STATIC_DLL.st_struct_size(id, ctypes.byref(size))
        check_return_code(code)
        return size.value
    
    @staticmethod
    def struct_field_offset(id: int, field: int):
        offset = ctypes.c_uint64()
        code = _STATIC_DLL.st_struct_field_offset(id, field, ctypes.byref(offset))
        check_return_code(code)
        return offset.value
    
    @staticmethod
    def is_runner_installed(type: int) -> bool:
        return runner.is_installed(type)

    @staticmethod
    def get_installed_runners() -> dict[str, bool]:
        return runner.get_installed()
    
    def sneak(self):
        # raises SessionClosedError if freed
        return self.__pdll, self.__session.pcxt, check_return_code