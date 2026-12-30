import ctypes
from typing import Literal

from pysoltrace import glue
from pysoltrace.api.utils import st_function
from pysoltrace.api.session_context import context
from pysoltrace.api.result.csv import csv
from pysoltrace.api.result.json import json
from pysoltrace.api.result.groups import groups

#############################################
# functions for SolTrace results management #
#############################################
class result(context):
    __slots__ = ('csv', 'groups', 'json')
    
    def __init__(self, pdll, session):
        super().__init__(pdll, session)
        self.csv    = csv(pdll, session)
        self.groups = groups(pdll, session)
        self.json   = json(pdll, session)

    @st_function
    def num(self):
        pcount = ctypes.c_uint64()
        code = self._pdll.st_num_intersections(self._session.pcxt, 
                                               ctypes.byref(pcount))
        return code, pcount.value

    def __len__(self):
        if not self._pdll or not self._session.pcxt:
            return 0
        return self.num()

    @st_function    
    def locations(self):
        n = self.num()
        if n == 0: return []

        loc_x, loc_y, loc_z = \
            ((ctypes.c_double * n)() for _ in range(3))
        code = self._pdll.st_locations(self._session.pcxt,
                                       loc_x, loc_y, loc_z, n)
        return code, loc_x[:n], loc_y[:n], loc_z[:n]

    @st_function
    def cosines(self):
        n = self.num()
        if n == 0: return []

        cos_x, cos_y, cos_z = \
            ((ctypes.c_double * n)() for _ in range(3))
        code = self._pdll.st_cosines(self._session.pcxt,
                                     cos_x, cos_y, cos_z, n)
        return code, cos_x[:n], cos_y[:n], cos_z[:n]
    
    @st_function
    def elementmap(self):
        n = self.num()
        if n == 0: return []

        element_map = (ctypes.c_uint64 * n)()
        code = self._pdll.st_elementmap(self._session.pcxt, element_map, n)
        return code, element_map[:n]

    @st_function
    def stagemap(self):
        n = self.num()
        if n == 0: return []

        stage_map = (ctypes.c_uint64 * n)()
        code = self._pdll.st_stagemap(self._session.pcxt, stage_map, n)
        return code, stage_map[:n]

    @st_function
    def raynumbers(self):
        n = self.num()
        if n == 0: return []

        ray_numbers = (ctypes.c_uint64 * n)()
        code = self._pdll.st_raynumbers(self._session.pcxt, ray_numbers, n)
        return code, ray_numbers[:n]

    @st_function
    def sun_stats(self):
        width, height, area = \
            (ctypes.c_double() for _ in range(3)) 
        nsunrays = ctypes.c_uint64()
        code = self._pdll.st_sun_stats(self._session.pcxt,
                                       ctypes.byref(width),
                                       ctypes.byref(height),
                                       ctypes.byref(area),
                                       ctypes.byref(nsunrays))
        return code, width.value, height.value, area.value, nsunrays.value

    @st_function
    def get(self):
        n = self.num()
        if n == 0: return []

        loc_x, loc_y, loc_z, coz_x, coz_y, coz_z = \
            ((ctypes.c_double * n)() for _ in range(6))
        element_map, stage_map, ray_numbers= \
            ((ctypes.c_uint64 * n)() for _ in range(3))
        args = glue.args_results_data(loc_x, loc_y, loc_z,
                                       coz_x, coz_y, coz_z,
                                       element_map,
                                       stage_map,
                                       ray_numbers,
                                       n)
        code = self._pdll.st_get_results_data(self._session.pcxt, ctypes.byref(args))
        return code, { k: v[:n] for k, v in args.value.items() if k != 'capacity' }

__all__ = ['result']