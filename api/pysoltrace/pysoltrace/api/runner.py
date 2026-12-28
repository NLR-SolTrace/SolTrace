import ctypes
from typing import Literal

from pysoltrace import glue, soltrace_structs as _STS
from pysoltrace.api.utils import st_function
from pysoltrace.api.dll import STATIC_DLL
from pysoltrace.api.session_context import context

############################################
# functions for SolTrace runner management #
############################################
class runner(context):
    @staticmethod
    @st_function
    def get_installed() -> dict[str, bool]:
        installed = ctypes.c_ubyte()
        code = STATIC_DLL.st_get_installed_runners(ctypes.byref(installed))
        return code, {
            glue.st_runner_type_t.ST_RUNNER_NATIVE.name: bool(installed.value & (1 << glue.st_runner_type_t.ST_RUNNER_NATIVE.value)),
            glue.st_runner_type_t.ST_RUNNER_EMBREE.name: bool(installed.value & (1 << glue.st_runner_type_t.ST_RUNNER_EMBREE.value)),
            glue.st_runner_type_t.ST_RUNNER_OPTIX.name:  bool(installed.value & (1 << glue.st_runner_type_t.ST_RUNNER_OPTIX.value)),
        }
    
    @staticmethod
    @st_function
    def is_installed(runner: int) -> bool:
        installed = ctypes.c_bool()
        code = STATIC_DLL.st_is_runner_installed(runner, ctypes.byref(installed))
        return code, installed.value

    @st_function
    def setup(self,
              runner_type: Literal[0, 1, 2],
              config: _STS.runner_configuration | None = None) -> None:
        _config = config if config != None else _STS.runner_configuration()
        return self._pdll.st_sim_setup(self._session.pcxt,
                                      runner_type,
                                      ctypes.byref(_config.ctype))

    @st_function
    def run(self) -> None:
        return self._pdll.st_sim_run_v2(self._session.pcxt)

    @st_function
    def report(self, level: int = 0) -> None:
        return self._pdll.st_sim_report(self._session.pcxt, level)