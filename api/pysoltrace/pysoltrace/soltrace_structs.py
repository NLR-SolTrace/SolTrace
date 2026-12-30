from __future__ import annotations

import ctypes
from datetime import datetime
from dataclasses import dataclass, field
from pysoltrace import glue

def make_c_double_8(params: list[float]) -> ctypes.Array:
    assert isinstance(params, list), f'Expected a list, got {type(params)}'
    assert len(params) <= 8,         f'Expected at most 8 elements, got {len(params)}'
    return (ctypes.c_double * 8)(*params)

def make_c_uint64(vals: list[int]) -> ctypes.Array:
    assert isinstance(vals, list), f'Expected a list, got {type(vals)}'
    return (ctypes.c_uint64 * len(vals))(*vals)

ensure_bytes = lambda bytes_or_str: bytes_or_str.encode() if not isinstance(bytes_or_str, bytes) else bytes_or_str
"""ensure that a struct value that could be str is converted to bytes"""

# reexport structs in constants so it can be used in type hinting
class base_args:
    @property
    def ctype(self): return NotImplemented

@dataclass
class simulation_parameters(base_args):
    latitude:                 float
    longitude:                float
    seed:                     int   = 123
    number_of_rays:           int   = 10_000
    max_number_of_rays:       int   = 1_000_000
    tolerance:                float = 0.0
    include_sun_shape_errors: bool  = False
    include_optical_errors:   bool  = False

    @property
    def ctype(self):
        return glue.args_simulation_parameters(self.number_of_rays,
                                               self.max_number_of_rays,
                                               self.seed,
                                               self.tolerance,
                                               self.latitude,
                                               self.longitude,
                                               self.include_sun_shape_errors,
                                               self.include_optical_errors)
@dataclass
class optical_properties_face(base_args):
    transmissivity:          float
    reflectivity:            float
    slope_error:             float
    specularity_error:       float
    error_distribution_type: bytes

    @property
    def ctype(self):
        return glue.args_optical_properties_face(self.transmissivity,
                                                 self.reflectivity,
                                                 self.slope_error,
                                                 self.specularity_error,
                                                 ensure_bytes(self.error_distribution_type))

@dataclass
class optical_properties_set(base_args):
    name:                   bytes
    refraction_index_front: float
    refraction_index_back:  float
    type:                   int

    @property
    def ctype(self):
        return glue.args_optical_properties_set(ensure_bytes(self.name),
                                                self.refraction_index_front,
                                                self.refraction_index_back,
                                                self.type)
    
@dataclass
class element(base_args):
    xyz:          list[float]
    aim:          list[float]
    zrot:         float
    enabled_flag: bool
    virtual_flag: bool
    group:        int = -1

    @property
    def ctype(self):
        assert len(self.xyz) == 3, f'Expected length 3, got {len(self.xyz)}'
        assert len(self.aim) == 3, f'Expected length 3, got {len(self.aim)}'
        return glue.args_element(*self.xyz,
                                 *self.aim,
                                 self.zrot,
                                 self.enabled_flag,
                                 self.virtual_flag,
                                 self.group)

@dataclass
class geometry(base_args):
    a_params: list[float] = field(default_factory = lambda: [0 for _ in range(8)])
    s_params: list[float] = field(default_factory = lambda: [0 for _ in range(8)])
    ap:       bytes = b' '
    surf:     bytes = b' '

    @property
    def ctype(self):
        return glue.args_geometry(make_c_double_8(self.a_params),
                                  make_c_double_8(self.s_params),
                                  self.ap,
                                  self.surf)

@dataclass
class sun(base_args):
    x:                   float
    y:                   float
    z:                   float
    sigma_halfwidth_csr: float
    shape:               bytes
    npoints:             int = 0

    @property
    def ctype(self):
        return glue.args_sun(self.npoints,
                             self.x,
                             self.y,
                             self.z,
                             self.sigma_halfwidth_csr,
                             self.shape)

@dataclass
class sun_location(base_args):
    latitude:  float
    longitude: float
    timeZone:  float
    altitude:  float = 0

    @property
    def ctype(self):
        return glue.args_sun_location(self.latitude,
                                      self.longitude,
                                      self.timeZone,
                                      self.altitude)

@dataclass
class sun_datetime(base_args):
    year:   int
    month:  int
    day:    int
    hour:   int = 12
    minute: int = 0
    second: int = 0

    @property
    def ctype(self):
        return glue.args_sun_datetime(self.year,
                                      self.month,
                                      self.day,
                                      self.hour,
                                      self.minute,
                                      self.second)

    def to_datetime(self) -> datetime:
        return datetime(self.year,
                        self.month,
                        self.day,
                        self.hour,
                        self.minute,
                        self.second)

    @staticmethod
    def from_datetime(dt: datetime) -> sun_datetime:
        return sun_datetime(dt.year,
                            dt.month,
                            dt.day,
                            dt.hour,
                            dt.minute,
                            dt.second)

@dataclass
class runner_configuration(base_args):
    num_threads:    int = 8
    max_depth:      int = 5
    as_power_tower: bool = False

    @property
    def ctype(self):
        return glue.args_runner_configuration(self.num_threads,
                                              self.max_depth,
                                              self.as_power_tower)

class group_result(base_args):
    def __init__(self, num_groups):
        self._num_groups             = num_groups
        self.group_id                = 0
        self.absorb_count            = 0
        self.reflect_count           = 0
        self.transmit_count          = 0
        self.virtual_count           = 0
        self.absorb_sun_previous     = 0
        self.reflect_sun_previous    = 0
        self.transmit_sun_previous   = 0
        self.virtual_sun_previous    = 0
        self.absorb_previous_group   = [0] * num_groups
        self.reflect_previous_group  = [0] * num_groups
        self.transmit_previous_group = [0] * num_groups
        self.virtual_previous_group  = [0] * num_groups

    @property
    def ctype(self):
        cast_array_to_ptr = lambda arr: ctypes.cast(make_c_uint64(arr), ctypes.POINTER(ctypes.c_uint64))
        return glue.args_group_result(cast_array_to_ptr(self.absorb_previous_group),
                                      cast_array_to_ptr(self.reflect_previous_group),
                                      cast_array_to_ptr(self.transmit_previous_group),
                                      cast_array_to_ptr(self.virtual_previous_group),
                                      self.absorb_count,
                                      self.reflect_count,
                                      self.transmit_count,
                                      self.virtual_count,
                                      self.absorb_sun_previous,
                                      self.reflect_sun_previous,
                                      self.transmit_sun_previous,
                                      self.virtual_sun_previous,
                                      self.group_id)