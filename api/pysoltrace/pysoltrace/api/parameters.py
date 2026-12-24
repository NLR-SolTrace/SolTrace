import ctypes
from typing import Literal

from pysoltrace import glue, soltrace_structs as _STS
from pysoltrace.api.utils import st_function
from pysoltrace.api.session_context import context

##################################################
# functions for simulation parameters management #
##################################################
class parameters(context):
    @st_function
    def set(self, params: _STS.simulation_parameters) -> None:
        return self._pdll.st_set_simulation_parameters(self._session.pcxt,
                                                       ctypes.byref(params.ctype))

    @st_function
    def rays(self, raycount: int, maxcount: int) -> None:
        return self._pdll.st_sim_rays(self._session.pcxt, raycount, maxcount)

    @st_function
    def errors(self, sun_shape: bool, optical: bool) -> None:
        return self._pdll.st_sim_errors(self._session.pcxt, sun_shape, optical)

    @st_function
    def location(self, latitude: float, longitude: float) -> None:
        return self._pdll.st_sim_location(self._session.pcxt, latitude, longitude)

    @st_function
    def tolerance(self, tolerance: float) -> None:
        return self._pdll.st_sim_tolerance(self._session.pcxt, tolerance)

    @st_function
    def seed(self, seed: int) -> None:
        return self._pdll.st_sim_seed(self._session.pcxt, seed)

    @st_function
    def get(self) -> _STS.simulation_parameters:
        params = glue.args_simulation_parameters()
        code = self._pdll.st_get_simulation_parameters(self._session.pcxt,
                                                        ctypes.byref(params))
        return code, params.value
