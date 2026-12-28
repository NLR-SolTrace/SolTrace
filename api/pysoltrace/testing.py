import ctypes, unittest, os, sys
from pathlib import Path
from datetime import datetime
from math import sin, cos, pi, sqrt
import orjson
import numpy as np
from colorama import just_fix_windows_console, Fore, Back, Style
just_fix_windows_console()

# TODO: make a script to blow up the build dir, run the wheel build, make the build dir, make .venv and pip install wheel, run this file

from pysoltrace import api, \
                       PySolTrace, \
                       Point, \
                       STAPIv2Exception, \
                       soltrace_constants as _STC, \
                       soltrace_structs as _STS, \
                       glue, SessionClosedError

locate = lambda rel: (Path(__file__).parent / rel).resolve()

class PointTests(unittest.TestCase):
    def setUp(self):
        self.a = Point(6, 0, 8)
        self.b = Point(3, 0, 3)
        self.d = Point(3.2, 5.0, 2.4)
        self.e = Point(6, 0, 8)
        self.zeros = Point()
        return super().setUp()
    
    def test_repr(self):
        self.assertEqual(f'{self.a}', '[6.00, 0.00, 8.00]')
        self.assertEqual(f'{self.a:.4e}', '[6.0000e+00, 0.0000e+00, 8.0000e+00]')

    def test_bool(self):
        self.assertEqual(bool(self.a), True)
        self.assertEqual(bool(self.zeros), False)

    def test_float(self):
        self.assertEqual(float(self.a), 10.0)

    def test_int(self):
        self.assertEqual(int(self.a), 10)

    def test_iter(self):
        sum = 0
        for v in self.a: sum += v
        self.assertEqual(sum, 14)

    def test_get_set_item(self):
        self.assertEqual(self.a[1], 0)
        self.a[1] = -17
        self.assertEqual(self.a[1], -17)

    def test_len(self):
        self.assertEqual(len(self.a), 3)

    def test_negation(self):
        self.assertEqual(-self.a, Point(-6, 0, -8))

    def test_abs(self):
        self.a[1] = -17
        self.assertEqual(abs(self.a), 19.72308292331602)

    def test_add(self):
        self.assertEqual(self.a + self.b,              Point(9, 0, 11))
        self.assertEqual(self.a + 1,                   Point(7, 1, 9))
        self.assertEqual(self.a + 2.1,                 Point(8.1, 2.1, 10.1))
        self.assertEqual(self.a + [3, 0, 3],           Point(9, 0, 11))
        self.assertEqual(self.a + np.array([3, 0, 3]), Point(9, 0, 11))
        # self.assertEqual(self.a + 'not implemented',   NotImplemented)

    def test_radd(self):
        self.assertEqual(1 + self.b,                   Point(4, 1, 4))
        self.assertEqual(2.1 + self.b,                 Point(5.1, 2.1, 5.1))
        self.assertEqual([6, 0, 8] + self.b,           Point(9, 0, 11))
        # right add with np.array returns np.array
        temp = np.array([6, 0, 8]) + self.b
        self.assertAlmostEqual(Point(9, 0, 11) - temp, 0)

    def test_iadd(self):
        c = Point()
        c += self.a + self.b
        self.assertEqual(c, Point(9, 0, 11))
        c += 1
        self.assertEqual(c, Point(10, 1, 12))
        c += 2.1
        self.assertEqual(c, Point(12.1, 3.1, 14.1))
        c += [2, 2, 2]
        self.assertEqual(c, Point(14.1, 5.1, 16.1))
        c += np.array([-2, -2, -2])
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(c - Point(12.1, 3.1, 14.1), 0)

    def test_sub(self):
        self.assertEqual(self.a - self.b,              Point(3, 0, 5))
        self.assertEqual(self.a - 1,                   Point(5, -1, 7))
        self.assertEqual(self.a - 2.1,                 Point(3.9, -2.1, 5.9))
        self.assertEqual(self.a - [3, 0, 3],           Point(3, 0, 5))
        self.assertEqual(self.a - np.array([3, 0, 3]), Point(3, 0, 5))

    def test_rsub(self):
        self.assertEqual(1 - self.b, Point(-2, 1, -2))
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(2.1 - self.b - Point(-.9, 2.1, -.9), 0)
        self.assertEqual([6, 0, 8] - self.b,           Point(3, 0, 5))
        # right subtraction with np.array returns np.array
        temp = np.array([6, 0, 8]) - self.b
        self.assertAlmostEqual(Point(3, 0, 5) - temp, 0)

    def test_isub(self):
        c = Point()
        c -= self.a + self.b
        self.assertEqual(c, Point(-9, 0, -11))
        c -= 1
        self.assertEqual(c, Point(-10, -1, -12))
        c -= 2.1
        self.assertEqual(c, Point(-12.1, -3.1, -14.1))
        c -= [2, 2, 2]
        self.assertEqual(c, Point(-14.1, -5.1, -16.1))
        c -= np.array([-2, -2, -2])
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(c - Point(-12.1, -3.1, -14.1), 0)

    def test_mul(self):
        self.assertEqual(self.a * self.b, Point(18, 0, 24))
        self.assertEqual(self.a * 4,      Point(24, 0, 32))
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(self.a * 2.1 - Point(12.6, 0, 16.8), 0)
        self.assertEqual(self.a * [3, 0, 3],           Point(18, 0, 24))
        self.assertEqual(self.a * np.array([3, 0, 3]), Point(18, 0, 24))

    def test_rmul(self):
        self.assertEqual(4 * self.b, Point(12, 0, 12))
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(2.1 * self.b - Point(6.3, 0, 6.3), 0)
        self.assertEqual([6, 0, 8] * self.b,           Point(18, 0, 24))
        # right subtraction with np.array returns np.array
        temp = np.array([6, 0, 8]) * self.b
        self.assertAlmostEqual(Point(18, 0, 24) - temp, 0)

    def test_imul(self):
        c = self.a.copy()
        c *= self.b
        self.assertEqual(c, Point(18, 0, 24))
        c *= 4
        self.assertEqual(c, Point(72, 0, 96))
        c *= 2.1
        # floating point error makes assertEqual fail
        self.assertAlmostEqual(c - Point(151.2, 0, 201.6), 0)
        c *= [2, 2, 2]
        self.assertAlmostEqual(c - Point(302.4, 0, 403.2), 0)
        c *= np.array([2, 2, 2])
        self.assertAlmostEqual(c - Point(604.8, 0, 806.4), 0)

    def test_floordiv(self):
        self.assertEqual(self.a // self.d,              Point(1, 0, 3))
        self.assertEqual(self.a // 4,                   Point(1, 0, 2))
        self.assertEqual(self.a // 2.1,                 Point(2, 0, 3))
        self.assertEqual(self.a // [3, 1, 3],           Point(2, 0, 2))
        self.assertEqual(self.a // np.array([3, 1, 3]), Point(2, 0, 2))

    def test_ifloordiv(self):
        c = self.a.copy()
        c //= self.d
        self.assertEqual(c, Point(1, 0, 3))
        c = self.a.copy()
        c //= 4
        self.assertEqual(c, Point(1, 0, 2))
        c = self.a.copy()
        c //= 2.1
        self.assertEqual(c, Point(2, 0, 3))
        c = self.a.copy()
        c //= [3, 1, 3]
        self.assertEqual(c, Point(2, 0, 2))
        c = self.a.copy()
        c //= np.array([3, 1, 3])
        self.assertEqual(c, Point(2, 0, 2))

    def test_truediv(self):
        self.assertEqual(self.a / self.d,              Point(6 / 3.2, 0, 8 / 2.4))
        self.assertEqual(self.a / 4,                   Point(3 / 2, 0, 2))
        self.assertEqual(self.a / 2.1,                 Point(6 / 2.1, 0, 8 / 2.1))
        self.assertEqual(self.a / [3, 1, 3],           Point(2, 0, 8 / 3))
        self.assertEqual(self.a / np.array([3, 1, 3]), Point(2, 0, 8 / 3))

    def test_itruediv(self):
        c = self.a.copy()
        c /= self.d
        self.assertEqual(c, Point(6 / 3.2, 0, 8 / 2.4))
        c = self.a.copy()
        c /= 4
        self.assertEqual(c, Point(3 / 2, 0, 2))
        c = self.a.copy()
        c /= 2.1
        self.assertEqual(c, Point(6 / 2.1, 0, 8 / 2.1))
        c = self.a.copy()
        c /= [3, 1, 3]
        self.assertEqual(c, Point(2, 0, 8 / 3))
        c = self.a.copy()
        c /= np.array([3, 1, 3])
        self.assertEqual(c, Point(2, 0, 8 / 3))

    def test_cross(self):
        self.a[1] = -17
        self.assertEqual(self.a @ self.b,               Point(-51, 6, 51))
        self.assertEqual(self.a.dot(self.a @ self.b),   0)
        self.assertEqual(self.a @ [3, 10, 3],           Point(-131, 6, 111))
        self.assertEqual(self.a @ np.array([3, 10, 3]), Point(-131, 6, 111))

    def test_icross(self):
        self.a[1] = -17
        c = self.a.copy()
        c @= self.b
        self.assertEqual(c, Point(-51, 6, 51))
        c = self.a.copy()
        c @= [3, 10, 3]
        self.assertEqual(c, Point(-131, 6, 111))
        c = self.a.copy()
        c @= np.array([3, 10, 3])
        self.assertEqual(c, Point(-131, 6, 111))

    def test_eq(self):
        self.assertEqual(self.a,    self.e)
        self.assertNotEqual(self.a, self.e + 1)
        self.assertEqual(self.a,    [6, 0, 8])
        self.assertNotEqual(self.a, [6, 1, 8])
        self.assertEqual(self.a,    np.array([6, 0, 8]))
        self.assertNotEqual(self.a, np.array([6, 1, 8]))

    def test_neq(self):
        self.assertEqual(self.a != self.e,              False)
        self.assertEqual(self.a != self.e + 1,          True)
        self.assertEqual(self.a != [6, 0, 8],           False)
        self.assertEqual(self.a != [6, 1, 8],           True)
        self.assertEqual(self.a != np.array([6, 0, 8]), False)
        self.assertEqual(self.a != np.array([6, 1, 8]), True)

    def test_lt(self):
        self.assertEqual(self.a < self.e,               False)
        self.assertEqual(self.a < self.e + 1,           True)
        self.assertEqual(self.a < self.e - 1,           False)
        self.assertEqual(self.a < [6, 0, 8],            False)
        self.assertEqual(self.a < [6, 1, 8],            True)
        self.assertEqual(self.a < [6, -1, 8],           True)
        self.assertEqual(self.a < [5, -1, 7],           False)
        self.assertEqual(self.a < np.array([6, 0, 8]),  False)
        self.assertEqual(self.a < np.array([6, 1, 8]),  True)
        self.assertEqual(self.a < np.array([6, -1, 8]), True)
        self.assertEqual(self.a < np.array([5, -1, 7]), False)

    def test_gt(self):
        self.assertEqual(self.a > self.e,               False)
        self.assertEqual(self.a > self.e + 1,           False)
        self.assertEqual(self.a > self.e - 1,           True)
        self.assertEqual(self.a > [6, 0, 8],            False)
        self.assertEqual(self.a > [6, 1, 8],            False)
        self.assertEqual(self.a > [6, -1, 8],           False)
        self.assertEqual(self.a > [5, -1, 7],           True)
        self.assertEqual(self.a > np.array([6, 0, 8]),  False)
        self.assertEqual(self.a > np.array([6, 1, 8]),  False)
        self.assertEqual(self.a > np.array([6, -1, 8]), False)
        self.assertEqual(self.a > np.array([5, -1, 7]), True)

    def test_lte(self):
        self.assertEqual(self.a <= self.e,               True)
        self.assertEqual(self.a <= self.e + 1,           True)
        self.assertEqual(self.a <= self.e - 1,           False)
        self.assertEqual(self.a <= [6, 0, 8],            True)
        self.assertEqual(self.a <= [6, 1, 8],            True)
        self.assertEqual(self.a <= [6, -1, 8],           True)
        self.assertEqual(self.a <= [5, -1, 7],           False)
        self.assertEqual(self.a <= np.array([6, 0, 8]),  True)
        self.assertEqual(self.a <= np.array([6, 1, 8]),  True)
        self.assertEqual(self.a <= np.array([6, -1, 8]), True)
        self.assertEqual(self.a <= np.array([5, -1, 7]), False)

    def test_gte(self):
        self.assertEqual(self.a >= self.e,               True)
        self.assertEqual(self.a >= self.e + 1,           False)
        self.assertEqual(self.a >= self.e - 1,           True)
        self.assertEqual(self.a >= [6, 0, 8],            True)
        self.assertEqual(self.a >= [6, 1, 8],            False)
        self.assertEqual(self.a >= [6, -1, 8],           False)
        self.assertEqual(self.a >= [5, -1, 7],           True)
        self.assertEqual(self.a >= np.array([6, 0, 8]),  True)
        self.assertEqual(self.a >= np.array([6, 1, 8]),  False)
        self.assertEqual(self.a >= np.array([6, -1, 8]), False)
        self.assertEqual(self.a >= np.array([5, -1, 7]), True)

    def test_reduce(self):
        self.assertEqual(self.a.reduce(),     14)
        self.assertEqual(self.b.reduce(),     6)
        self.assertEqual(self.d.reduce(),     10.6)
        self.assertEqual(self.e.reduce(),     14)
        self.assertEqual(self.zeros.reduce(), 0)

    def test_radius(self):
        self.assertEqual(self.a.radius(),     10)
        self.assertEqual(self.b.radius(),     4.242640687119285)
        self.assertEqual(self.d.radius(),     6.4031242374328485)
        self.assertEqual(self.e.radius(),     10)
        self.assertEqual(self.zeros.radius(), 0)

    def test_unitize(self):
        self.assertEqual(self.a.unitize(),     Point(.6, 0, .8))
        self.assertEqual(self.b.unitize(),     Point(3 / sqrt(18), 0, 3 / sqrt(18)))
        self.assertEqual(self.d.unitize(),     Point(self.d.x / self.d.radius(),
                                                     self.d.y / self.d.radius(),
                                                     self.d.z / self.d.radius()))
        self.assertEqual(self.e.unitize(),     Point(.6, 0, .8))
        self.assertEqual(self.zeros.unitize(), Point())

    def test_as_list(self):
        self.assertEqual(self.a.as_list(),     [6, 0, 8])
        self.assertEqual(self.b.as_list(),     [3, 0, 3])
        self.assertEqual(self.d.as_list(),     [3.2, 5, 2.4])
        self.assertEqual(self.e.as_list(),     [6, 0, 8])
        self.assertEqual(self.zeros.as_list(), [0, 0, 0])

    def test_from_list(self):
        self.assertEqual(Point.from_list([6, 0, 8]),     Point(6, 0, 8))
        self.assertEqual(Point.from_list([3, 0, 3]),     Point(3, 0, 3))
        self.assertEqual(Point.from_list([3.2, 5, 2.4]), Point(3.2, 5, 2.4))
        self.assertEqual(Point.from_list(np.array([6, 0, 8])),     Point(6, 0, 8))
        self.assertEqual(Point.from_list(np.array([3, 0, 3])),     Point(3, 0, 3))
        self.assertEqual(Point.from_list(np.array([3.2, 5, 2.4])), Point(3.2, 5, 2.4))

class STAPIv2TestCase(unittest.TestCase):
    def setUp(self):
        self.stapi = api(testing=True)
        return super().setUp()

    def tearDown(self):
        self.stapi.free()
        return super().tearDown()

    def assertStructEqual(self, value, check):
        for field in value._fields_:
            self.assertEqual(getattr(value, field[0]),
                             getattr(check, field[0]))

class UseAfterFreeTests(unittest.TestCase):
    def test_use_after_free(self):
        stapi = api(testing=True)
        stapi.free()

        with self.assertRaises(SessionClosedError) as ex:
            stapi.data.element.num()

class ABITests(STAPIv2TestCase):
    def test_abi_check_version(self):
        self.assertTrue(api.check_abi_version(glue.ST_ABI_VERSION,
                                              glue.ST_API_VERSION_MAJOR,
                                              glue.ST_API_VERSION_MINOR,
                                              ctypes.sizeof(ctypes.c_void_p)))

    def test_get_abi_info(self):
        info = api.get_abi_info()
        self.assertEqual(info['abi_version'], glue.ST_ABI_VERSION)
        self.assertEqual(info['version_major'], glue.ST_API_VERSION_MAJOR)
        self.assertEqual(info['version_minor'], glue.ST_API_VERSION_MINOR)
        self.assertEqual(info['version_patch'], glue.ST_API_VERSION_PATCH)
        self.assertEqual(info['pointer_size'], ctypes.sizeof(ctypes.c_void_p))

    def size_offset(self, struct, struct_id):
        struct_size = api.struct_size(struct_id.value)
        
        self.assertEqual(struct_size, ctypes.sizeof(struct))

        # check struct offsets
        for i in range(len(struct._fields_)):
            field_offset = api.struct_field_offset(struct_id.value, i)
            field = getattr(struct, struct._fields_[i][0])

            self.assertEqual(field_offset, field.offset)

    def test_size_offset_abi_info(self):
        self.size_offset(glue.st_abi_info_t, glue.st_struct_id.ST_ABI_INFO)

    def test_size_offset_simulation_parameters(self):
        self.size_offset(glue.args_simulation_parameters, glue.st_struct_id.ARGS_SIMULATION_PARAMETERS)
        
    def test_size_offset_optical_properties_face(self):
        self.size_offset(glue.args_optical_properties_face, glue.st_struct_id.ARGS_OPTICAL_PROPERTIES_FACE)
        
    def test_size_offset_optical_properties_set(self):
        self.size_offset(glue.args_optical_properties_set, glue.st_struct_id.ARGS_OPTICAL_PROPERTIES_SET)
        
    def test_size_offset_element(self):
        self.size_offset(glue.args_element, glue.st_struct_id.ARGS_ELEMENT)
        
    def test_size_offset_geometry(self):
        self.size_offset(glue.args_geometry, glue.st_struct_id.ARGS_GEOMETRY)
        
    def test_size_offset_sun(self):
        self.size_offset(glue.args_sun, glue.st_struct_id.ARGS_SUN)
        
    def test_size_offset_sun_location(self):
        self.size_offset(glue.args_sun_location, glue.st_struct_id.ARGS_SUN_LOCATION)
        
    def test_size_offset_sun_datetime(self):
        self.size_offset(glue.args_sun_datetime, glue.st_struct_id.ARGS_SUN_DATETIME)
        
    def test_size_offset_runner_configuration(self):
        self.size_offset(glue.args_runner_configuration, glue.st_struct_id.ARGS_RUNNER_CONFIGURATION)
        
    def test_size_offset_results_data(self):
        self.size_offset(glue.args_results_data, glue.st_struct_id.ARGS_RESULTS_DATA)
        
    def test_size_offset_group_result(self):
        self.size_offset(glue.args_group_result, glue.st_struct_id.ARGS_GROUP_RESULT)
        
class ConstantsTests(STAPIv2TestCase):
    def test_error_code_msg(self):
        self.assertIn(glue.st_return_code.ST_RC_FAILURE, _STC.ST_RETURN_CODE_ERROR_MSG)
        self.assertEqual(len(_STC.ST_RETURN_CODE_ERROR_MSG[glue.st_return_code.ST_RC_FAILURE]), 0)

        for i in range(glue.st_return_code.ST_RC_CANCEL, 
                       glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_EMBREE):
            self.assertIn(i, _STC.ST_RETURN_CODE_ERROR_MSG)
            self.assertGreater(len(_STC.ST_RETURN_CODE_ERROR_MSG[i]), 0)

        _, _, check_return_code = self.stapi.sneak()
        for i in range(glue.st_return_code.ST_RC_CANCEL, 
                       glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_EMBREE):
            with self.assertRaises(STAPIv2Exception) as ex:
                check_return_code(i)
            self.assertEqual(ex.exception.code, i)

        for i in range(glue.st_return_code.ST_RC_COUNT, 
                       glue.st_return_code.ST_RC_COUNT + 2):
            with self.assertRaises(STAPIv2Exception) as ex:
                check_return_code(i)
            self.assertEqual(ex.exception.code, i)

    def test_warning_code_msg(self):
        for i in range(glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_EMBREE, 
                       glue.st_return_code.ST_RC_COUNT):
            self.assertIn(i, _STC.ST_RETURN_CODE_WARNING_MSG)
            self.assertGreater(len(_STC.ST_RETURN_CODE_WARNING_MSG[i]), 0)

        _, _, check_return_code = self.stapi.sneak()
        for i in range(glue.st_return_code.ST_RC_WARNING_FELLBACK_FROM_EMBREE, 
                       glue.st_return_code.ST_RC_COUNT):
            with self.assertWarns(UserWarning):
                check_return_code(i)

    def test_args_simulation_parameters(self):
        params = _STS.simulation_parameters(35.962278, -106.5122622, 608, 1, 100, .1, True, True)
        c_params = glue.args_simulation_parameters(1, 100, 608, .1, 35.962278, -106.5122622, True, True)
        self.assertStructEqual(params.ctype, c_params)

    def test_args_optical_properties_face(self):
        args = (.5, .5, 5, 5, b'g')
        face = _STS.optical_properties_face(*args)
        c_face = glue.args_optical_properties_face(*args)
        self.assertStructEqual(face.ctype, c_face)

    def test_args_optical_properties_set(self):
        args = (b'test', 1.1, 1.1, 2)
        opt_set = _STS.optical_properties_set(*args)
        c_opt_set = glue.args_optical_properties_set(*args)
        self.assertStructEqual(opt_set.ctype, c_opt_set)

    def test_args_element(self):
        args_list = ([2, 2, 2], [2, 2, 2], 2, False, True, -1)
        args_no_list = (2, 2, 2, 2, 2, 2, 2, False, True, -1)
        el = _STS.element(*args_list)
        c_el = glue.args_element(*args_no_list)
        self.assertStructEqual(el.ctype, c_el)

    def test_args_geometry(self):
        args_no_array = ([2], [2, 2], b'c', b'p')
        args_array = (_STS.make_c_double_8([2]), _STS.make_c_double_8([2, 2]), b'c', b'p')
        geom_fields = _STS.geometry(*args_no_array).ctype._fields_
        c_geom_fields = glue.args_geometry(*args_array)._fields_
        # check individually be point to different array locations
        # aperture params
        self.assertEqual(geom_fields[0][1][0], c_geom_fields[0][1][0])
        # surface params
        self.assertEqual(geom_fields[1][1][0], c_geom_fields[1][1][0])
        self.assertEqual(geom_fields[1][1][1], c_geom_fields[1][1][1])
        # aperture
        self.assertEqual(geom_fields[2][1], c_geom_fields[2][1])
        # surf
        self.assertEqual(geom_fields[3][1], c_geom_fields[3][1])

    def test_args_sun(self):
        args = (2, 2, 2, .5, b'b') #0, 
        sun = _STS.sun(*args)
        c_sun = glue.args_sun(0, *args)
        self.assertStructEqual(sun.ctype, c_sun)

    def test_args_sun_location(self):
        args = (40.0, -105.0, -7.0)
        loc = _STS.sun_location(*args)
        c_loc = glue.args_sun_location(*args)
        self.assertStructEqual(loc.ctype, c_loc)

    def test_args_sun_datetime(self):
        args = (2025, 6, 20, 12, 0, 0)
        dt = _STS.sun_datetime(*args)
        c_dt = glue.args_sun_datetime(*args)
        self.assertStructEqual(dt.ctype, c_dt)

    def test_sun_conversion(self):
        dummy_dt = datetime(2026, 10, 28, 10, 30, 47)
        dummy_st_dt = _STS.sun_datetime(2026, 10, 28, 10, 30, 47)

        self.assertEqual(dummy_st_dt, _STS.sun_datetime.from_datetime(dummy_dt))
        self.assertEqual(dummy_dt, dummy_st_dt.to_datetime())

    def test_runner_configuration(self):
        args = (10, 10, True)
        config = _STS.runner_configuration(*args)
        c_config = glue.args_runner_configuration(*args)
        self.assertStructEqual(config.ctype, c_config)

class ParametersTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()
        self.params = _STS.simulation_parameters(35.962278, -106.5122622, 608, 1, 100, .1, True, True)

    def test_set_parameters(self):
        self.stapi.parameters.set(self.params)

    def test_get_parameters(self):
        self.stapi.parameters.set(self.params)

        rt_params = self.stapi.parameters.get()
        self.assertDictEqual(rt_params, self.params.ctype.value)

    def test_set_ray_parameters(self):
        self.stapi.parameters.rays(10, 10000)

        rt_params = self.stapi.parameters.get()
        self.assertEqual(rt_params['number_of_rays'], 10)
        self.assertEqual(rt_params['max_number_of_rays'], 10000)

    def test_set_error_parameters(self):
        self.stapi.parameters.errors(True, True)

        rt_params = self.stapi.parameters.get()
        self.assertEqual(rt_params['include_sun_shape_errors'], True)
        self.assertEqual(rt_params['include_optical_errors'], True)

    def test_set_location_parameters(self):
        self.stapi.parameters.location(35.962278, -106.5122622)

        rt_params = self.stapi.parameters.get()
        self.assertEqual(rt_params['latitude'], 35.962278)
        self.assertEqual(rt_params['longitude'], -106.5122622)

    def test_set_tolerance_parameter(self):
        with self.assertWarns(UserWarning):
            self.stapi.parameters.tolerance(.1)

        rt_params = self.stapi.parameters.get()
        self.assertEqual(rt_params['tolerance'], .1)

    def test_set_tolerance_parameter(self):
        self.stapi.parameters.seed(608)

        rt_params = self.stapi.parameters.get()
        self.assertEqual(rt_params['seed'], 608)

class DataJSONTests(STAPIv2TestCase):
    def test_load_json_str(self):
        f = open(locate('sample.json'), mode='rb')
        _json = f.read()
        f.close()
        self.stapi.data.json.load(_json)
        self.assertEqual(self.stapi.data.element.num(), 126)

        with self.assertRaises(STAPIv2Exception) as ex:
            f = open(locate('errors.json'), mode='rb')
            _bad_json = f.read()
            f.close()
            self.stapi.data.json.load(_bad_json)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_EXCEPTION)

    def test_load_json_dict(self):
        f = open(locate('sample.json'), mode='rb')
        _json = orjson.loads(f.read())
        f.close()
        self.stapi.data.json.load(_json)
        self.assertEqual(self.stapi.data.element.num(), 126)

        with self.assertRaises(STAPIv2Exception) as ex:
            f = open(locate('errors.json'), mode='rb')
            _json = orjson.loads(f.read())
            f.close()
            self.stapi.data.json.load(_json)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_EXCEPTION)

    def test_load_json_file(self):
        good_path = locate('sample.json')
        self.stapi.data.json.load(good_path)
        self.assertEqual(self.stapi.data.element.num(), 126)

        bad_path = locate('errors.json')
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.json.load(bad_path)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_EXCEPTION)

class OpticalPropertiesTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()
        self.opt_set = _STS.optical_properties_set(b'test', 1.1, 1.1, 2)
        self.front   = _STS.optical_properties_face(.5, .5, 5, 5, b'g')
        self.back    = _STS.optical_properties_face(.25, .25, 2, 2, b'g')

    def test_add_optic(self):
        optical_id = self.stapi.data.optic.add(self.opt_set, self.front, self.back)
        self.assertEqual(optical_id, 0)

        with self.assertRaises(STAPIv2Exception) as ex:
            bad_front = _STS.optical_properties_face(.5, .5, 5, 5, b'z')
            self.stapi.data.optic.add(self.opt_set, bad_front, self.back)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        with self.assertRaises(STAPIv2Exception) as ex:
            bad_back = _STS.optical_properties_face(.25, .25, 2, 2, b'z')
            self.stapi.data.optic.add(self.opt_set, self.front, bad_back)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

    def test_get_optic(self):
        optical_id = self.stapi.data.optic.add(self.opt_set, self.front, self.back)
        self.assertEqual(optical_id, 0)

        _opt_set, _front, _back = self.stapi.data.optic.get(optical_id)

        self.assertDictEqual(_opt_set, self.opt_set.ctype.value)
        self.assertDictEqual(_front, self.front.ctype.value)
        self.assertDictEqual(_back, self.back.ctype.value)

        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.optic.get(optical_id + 1)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_DATA_VALUE_NOT_FOUND)

    def test_delete_optic(self):
        self.stapi.data.optic.add(self.opt_set, self.front, self.back)
        self.stapi.data.optic.add(self.opt_set, self.front, self.back)

        self.assertEqual(self.stapi.data.optic.num(), 2)

        with self.assertWarns(UserWarning):
            self.stapi.data.optic.delete(2)

        self.stapi.data.optic.delete(0)
        self.assertEqual(self.stapi.data.optic.num(), 1)

        self.stapi.data.optic.delete(1)
        self.assertEqual(self.stapi.data.optic.num(), 0)

    def test_clear_optics(self):
        self.stapi.data.optic.add(self.opt_set, self.front, self.back)
        self.stapi.data.optic.add(self.opt_set, self.front, self.back)
        self.assertEqual(self.stapi.data.optic.num(), 2)

        self.stapi.data.optic.clear()
        self.assertEqual(self.stapi.data.optic.num(), 0)

class ElementTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()
        # set up dummy optical set
        opt_set = _STS.optical_properties_set(b'dummy', 1.1, 1.1, 0)
        front   = _STS.optical_properties_face(.5, .5, 5, 5, b'g')
        back    = _STS.optical_properties_face(.25, .25, 2, 2, b'g')
        
        self.stapi.data.optic.add(opt_set, front, back)
        self.el_args = _STS.element([2, 2, 2], [2, 2, 2], 2, False, True)
        self.opt_id = 0
        self.geom_args = _STS.geometry([2], [2, 2], b'c', b'p')

    def test_add_element(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # optical property not set
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.add(self.el_args, self.opt_id + 1, self.geom_args)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_DATA_VALUE_NOT_FOUND)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # bad aperture char
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_ap = _STS.geometry([2], [2, 2], b'z', b'p')
            # self.el_args.ap = b'z'
            self.stapi.data.element.add(self.el_args, self.opt_id, bad_ap)
            # self.el_args.ap = b'c'
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # bad surface char
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_surf = _STS.geometry([2], [2, 2], b'c', b'z')
            # self.el_args.surf = b'z'
            self.stapi.data.element.add(self.el_args, self.opt_id, bad_surf)
            # self.el_args.surf = b'p'
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # bad aperture params
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_ap_params = _STS.geometry([-2], [2, 2], b'c', b'p')
            self.stapi.data.element.add(self.el_args, self.opt_id, bad_ap_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # bad surface params
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_surf_params = _STS.geometry([2], [2, float('nan')], b'c', b'p')
            self.stapi.data.element.add(self.el_args, self.opt_id, bad_surf_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)
        self.assertEqual(self.stapi.data.element.num(), 1)

    def test_get_element(self):
        id = self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(id, 1)

        args, optic_id, geom = self.stapi.data.element.get(id)

        self.assertDictEqual(args, self.el_args.ctype.value)
        self.assertEqual(optic_id, self.opt_id)
        self.assertEqual(geom['a_params'][0], self.geom_args.a_params[0])
        self.assertEqual(geom['s_params'][0], self.geom_args.s_params[0])
        self.assertEqual(geom['s_params'][1], self.geom_args.s_params[1])

        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.get(id + 1)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_DATA_VALUE_NOT_FOUND)

    def test_delete_element(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 2)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.delete(0)
        
        with self.assertWarns(UserWarning):
            self.stapi.data.element.delete(3)

        self.stapi.data.element.delete(1)
        self.assertEqual(self.stapi.data.element.num(), 1)
        self.stapi.data.element.delete(2)
        self.assertEqual(self.stapi.data.element.num(), 0)

    def test_clear_elements(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 2)

        self.stapi.data.element.clear()
        self.assertEqual(self.stapi.data.element.num(), 0)

    def test_element_enabled(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.enabled(0, True)

        self.stapi.data.element.enabled(1, True)
        
    def test_element_virtual(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.virtual(0, False)

        self.stapi.data.element.virtual(1, False)

    def test_element_xyz(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.xyz(0, [3, 3, 3])

        with self.assertRaises(AssertionError):
            self.stapi.data.element.xyz(0, [3, 3])

        with self.assertRaises(AssertionError):
            self.stapi.data.element.xyz(0, [3, 3, 3, 3])

        self.stapi.data.element.xyz(1, [3, 3, 3])

    def test_element_aim(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.aim(0, [3, 3, 3])

        with self.assertRaises(AssertionError):
            self.stapi.data.element.aim(0, [3, 3])

        with self.assertRaises(AssertionError):
            self.stapi.data.element.aim(0, [3, 3, 3, 3])

        self.stapi.data.element.aim(1, [3, 3, 3])

    def test_element_zrot(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        with self.assertWarns(UserWarning):
            self.stapi.data.element.zrot(0, 3)

        self.stapi.data.element.zrot(1, 3)

    def test_element_aperture(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)
        new_ap = 'r'
        new_params = [3, 3]

        with self.assertWarns(UserWarning):
            self.stapi.data.element.aperture(0, new_ap, new_params)

        # bad aperture char
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.aperture(1, 'z', new_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        # bad aperture params
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.aperture(1, new_ap, [-1, 2])
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        self.stapi.data.element.aperture(1, new_ap, new_params)

    def test_element_surface(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)
        new_surf = 's'
        new_params = [3]

        with self.assertWarns(UserWarning):
            self.stapi.data.element.surface(0, new_surf, new_params)

        # bad surface char
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.surface(1, 'z', new_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        # bad surface params
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.surface(1, new_surf, [0])
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        self.stapi.data.element.surface(1, new_surf, new_params)

    def test_element_geometry(self):
        el_id = self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)
        
        # bad aperture char
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_ap = _STS.geometry([2], [2, 2], b'z', b'p')
            self.stapi.data.element.geometry(el_id, bad_ap)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        # bad surface char
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_surf = _STS.geometry([2], [2, 2], b'c', b'z')
            self.stapi.data.element.geometry(el_id, bad_surf)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        # bad aperture params
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_ap_params = _STS.geometry([-2], [2, 2], b'c', b'p')
            self.stapi.data.element.geometry(el_id, bad_ap_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        # bad surface params
        with self.assertRaises(STAPIv2Exception) as ex:
            bad_surf_params = _STS.geometry([2], [2, float('nan')], b'c', b'p')
            self.stapi.data.element.geometry(el_id, bad_surf_params)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)

        new_geom = _STS.geometry([3, 3], [3], b'r', b's')
        self.stapi.data.element.geometry(el_id, new_geom)

    def test_element_optic(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # optical property not set
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.element.optic(1, self.opt_id + 1)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_DATA_VALUE_NOT_FOUND)

        self.stapi.data.element.optic(1, self.opt_id)

    def test_element_group(self):
        self.stapi.data.element.add(self.el_args, self.opt_id, self.geom_args)
        self.assertEqual(self.stapi.data.element.num(), 1)

        # ignored groups number
        with self.assertWarns(UserWarning):
            self.stapi.data.element.group(1, -2)

        self.stapi.data.element.group(1, 1)

class SunTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()
        self.good_angles      = [0, 1, 2]
        self.good_intensities = [0, 1, 2]
        self.bad_intensities  = [0, -1]
        self.args_sun = _STS.sun(608, 303, 1000, 0, b'd', 3)

        self.calc = glue.st_spcm.ST_SPCM_SPA
        self.loc = _STS.sun_location(40.0, -105.0, -7.0)
        self.dt  = _STS.sun_datetime(2025, 6, 20)
        self.az = 178.61128380
        self.el = 73.439035265
        self.zen = 90 - self.el
        self.sun_vector = Point(0.006908, -0.2849516, 0.9585169)

    def test_add_sun(self):
        # test bad intensities
        with self.assertRaises(AssertionError) as ex:
            self.stapi.data.sun.add(self.args_sun, self.good_angles, self.bad_intensities)

        # test bad shape
        self.args_sun.npoints = 0
        self.args_sun.shape = b'z'
        with self.assertWarns(UserWarning):
            self.stapi.data.sun.add(self.args_sun, [], [])
        
        # test bad value
        self.args_sun.shape = b'b'
        self.args_sun.sigma_halfwidth_csr = 1
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.sun.add(self.args_sun, [], [])
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_EXCEPTION)

        self.args_sun.npoints = 3
        self.stapi.data.sun.add(self.args_sun, self.good_angles, self.good_intensities)

    def test_get_sun(self):
        sun_args = _STS.sun(608, 303, 1000, .5, b'b') # 0, 
        self.stapi.data.sun.add(sun_args)

        rt_sun_args, rt_angle, rt_intensity = self.stapi.data.sun.get()
        self.assertDictEqual(rt_sun_args, sun_args.ctype.value)

        custom_args = _STS.sun(608, 303, 1000, .0, b'd', 3)
        self.stapi.data.sun.add(custom_args, self.good_angles, self.good_intensities)
        rt_sun_args, rt_angle, rt_intensity = self.stapi.data.sun.get(3)
        self.assertDictEqual(rt_sun_args, custom_args.ctype.value)
        self.assertListEqual(rt_angle, self.good_angles)
        self.assertListEqual(rt_intensity, self.good_intensities)

        with self.assertRaises(STAPIv2Exception) as ex:
                self.stapi.data.sun.get()
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_INVALID_ARGUMENTS)
    
    def test_get_sun_userdata(self):
        self.stapi.data.sun.add(self.args_sun, self.good_angles, self.good_intensities)

        rt_sun_args, rt_angle, rt_intensity = self.stapi.data.sun.get(3)
        self.assertDictEqual(rt_sun_args, self.args_sun.ctype.value)
        self.assertEqual(rt_angle, self.good_angles)
        self.assertEqual(rt_intensity, self.good_intensities)
        # TODO: test userdata

    def test_sun_shape(self):
        # test bad shape
        with self.assertWarns(UserWarning):
            self.stapi.data.sun.shape('z', 4.65)
        
        # test bad value
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.data.sun.shape('g', -4.65)
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_EXCEPTION)

        self.stapi.data.sun.shape('g', 5)

    def test_sun_xyz(self):
        self.stapi.data.sun.xyz(1, 1, 1)

    def test_sun_userdata(self):
        # test bad intensities
        with self.assertRaises(AssertionError) as ex:
            self.stapi.data.sun.userdata(3, self.good_angles, self.bad_intensities)

        self.stapi.data.sun.userdata(3, self.good_angles, self.good_intensities)

    def test_sun_az_zen(self):
        az, zen = self.stapi.data.sun.az_zen(self.calc, self.loc, self.dt)
        self.assertAlmostEqual(az, self.az, 7)
        self.assertAlmostEqual(zen, self.zen, 7)

    def test_sun_az_el(self):
        az, el = self.stapi.data.sun.az_el(self.calc, self.loc, self.dt)
        self.assertAlmostEqual(az, self.az, 7)
        self.assertAlmostEqual(el, self.el, 7)

    def test_sun_vector(self):
        v = self.stapi.data.sun.vector(self.calc, self.loc, self.dt)
        self.assertAlmostEqual((v - self.sun_vector).radius(), 0, 6)

class RunnerTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()
        self.stapi.data.json.load(locate('sample.json'))

    def test_set_up_native(self):
        self.stapi.runner.setup(glue.st_runner_type_t.ST_RUNNER_NATIVE)

    def test_set_up_embree(self):
        if self.stapi.runner.is_installed(glue.st_runner_type_t.ST_RUNNER_EMBREE):
            self.stapi.runner.setup(glue.st_runner_type_t.ST_RUNNER_EMBREE)
        else:
            with self.assertWarns(UserWarning):
                self.stapi.runner.setup(glue.st_runner_type_t.ST_RUNNER_EMBREE)
        
    def test_set_up_optix(self):
        if self.stapi.runner.is_installed(glue.st_runner_type_t.ST_RUNNER_OPTIX):
            self.stapi.runner.setup(glue.st_runner_type_t.ST_RUNNER_OPTIX)
        else:
            with self.assertWarns(UserWarning):
                self.stapi.runner.setup(glue.st_runner_type_t.ST_RUNNER_OPTIX)

    def runner_run(self, runner_type):
        if not self.stapi.runner.is_installed(runner_type):
            runner_name = glue.st_runner_type_t(runner_type).name.title()
            self.skipTest(f'{runner_name} runner not installed, skip testing running {runner_name}Runner.')
        
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.runner.run()
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_RUNNER_NOT_FOUND)

        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(runner_type)
        self.stapi.runner.run()

    def test_run_native(self): self.runner_run(glue.st_runner_type_t.ST_RUNNER_NATIVE)
    def test_run_embree(self): self.runner_run(glue.st_runner_type_t.ST_RUNNER_EMBREE)
    def test_run_optix(self):  self.runner_run(glue.st_runner_type_t.ST_RUNNER_OPTIX)

    def runner_report(self, runner_type):
        if not self.stapi.runner.is_installed(runner_type):
            runner_name = glue.st_runner_type_t(runner_type).name.title()
            self.skipTest(f'{runner_name} runner not installed, skip testing running {runner_name}Runner.')
        
        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.runner.report()
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_RUNNER_NOT_FOUND)

        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(runner_type)

        with self.assertRaises(STAPIv2Exception) as ex:
            self.stapi.runner.report()
        self.assertEqual(ex.exception.code, glue.st_return_code.ST_RC_RUNNER_NOT_READY_TO_REPORT)

        self.stapi.runner.run()
        self.stapi.runner.report()

    def test_report_native(self): self.runner_report(glue.st_runner_type_t.ST_RUNNER_NATIVE)
    def test_report_embree(self): self.runner_report(glue.st_runner_type_t.ST_RUNNER_EMBREE)
    def test_report_optix(self):  self.runner_report(glue.st_runner_type_t.ST_RUNNER_OPTIX)

class Results:
    def test_csv_dump(self):
        self.stapi.result.csv.dump('./sample.csv')

    def test_locations(self):
        loc_x, loc_y, loc_z = self.stapi.result.locations()
        self.assertEqual(len(loc_x), self.n_intersections)
        self.assertEqual(len(loc_y), self.n_intersections)
        self.assertEqual(len(loc_z), self.n_intersections)

    def test_cosines(self):
        coz_x, coz_y, coz_z = self.stapi.result.cosines()
        self.assertEqual(len(coz_x), self.n_intersections)
        self.assertEqual(len(coz_y), self.n_intersections)
        self.assertEqual(len(coz_z), self.n_intersections)

    def test_elementmap(self):
        element_map = self.stapi.result.elementmap()
        self.assertEqual(len(element_map), self.n_intersections)

    def test_stagemap(self):
        stage_map = self.stapi.result.stagemap()
        self.assertEqual(len(stage_map), self.n_intersections)

    def test_raynumbers(self):
        ray_numbers = self.stapi.result.raynumbers()
        self.assertEqual(len(ray_numbers), self.n_intersections)

    def test_sun_stats(self):
        width, height, area, nsunrays = self.stapi.result.sun_stats()

        if self.runner_type != glue.st_runner_type_t.ST_RUNNER_OPTIX: self.assertGreater(width, 0)
        else:                                                         self.assertEqual(width, 0)
        if self.runner_type != glue.st_runner_type_t.ST_RUNNER_OPTIX: self.assertGreater(height, 0)
        else:                                                         self.assertEqual(height, 0)
        
        self.assertGreater(area, 0)
        self.assertGreater(nsunrays, 0)

    def test_get_results_data(self):
        res = self.stapi.result.get()
        for k in res.keys():
            self.assertEqual(len(res[k][:self.n_intersections]), self.n_intersections)

class ResultsNativeTests(STAPIv2TestCase, Results):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_NATIVE
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report()
        self.n_intersections = self.stapi.result.num()

@unittest.skipIf(not api.is_runner_installed(glue.st_runner_type_t.ST_RUNNER_EMBREE),
                 "Embree runner not installed, skip testing EmbreeRunner results.")
class ResultsEmbreeTests(STAPIv2TestCase, Results):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_EMBREE
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report()
        self.n_intersections = self.stapi.result.num()

@unittest.skipIf(not api.is_runner_installed(glue.st_runner_type_t.ST_RUNNER_OPTIX),
                 "Optix runner not installed, skip testing OptixRunner results.")
class ResultsOptixTests(STAPIv2TestCase, Results):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_OPTIX
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report()
        self.n_intersections = self.stapi.result.num()

class GroupResults:
    def test_json_dump(self):
        self.stapi.result.json.dump('./groups_sample.json')
    
    def test_get(self):
        # test something happened for each group
        for group in self.stapi.result.groups():
            self.assertTrue((group['absorb_count'] > 0) or (group['reflect_count'] > 0) or (group['transmit_count'] > 0))

class GroupResultsNativeTests(STAPIv2TestCase, GroupResults):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_NATIVE
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report(glue.st_runner_statistics.ST_RS_GROUPED_COUNTS)

@unittest.skipIf(not api.is_runner_installed(glue.st_runner_type_t.ST_RUNNER_EMBREE),
                 "Embree runner not installed, skip testing EmbreeRunner results.")
class GroupResultsEmbreeTests(STAPIv2TestCase, GroupResults):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_EMBREE
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report(glue.st_runner_statistics.ST_RS_GROUPED_COUNTS)

@unittest.skipIf(not api.is_runner_installed(glue.st_runner_type_t.ST_RUNNER_OPTIX),
                 "Optix runner not installed, skip testing OptixRunner results.")
class GroupResultsOptixTests(STAPIv2TestCase, GroupResults):
    def setUp(self):
        super().setUp()
        self.runner_type = glue.st_runner_type_t.ST_RUNNER_OPTIX
        self.stapi.data.json.load(locate('sample.json'))
        self.stapi.parameters.rays(1000, 100000)
        self.stapi.runner.setup(self.runner_type)
        self.stapi.runner.run()
        self.stapi.runner.report(glue.st_runner_statistics.ST_RS_GROUPED_COUNTS)

class LegacyTests(STAPIv2TestCase):
    def setUp(self):
        super().setUp()

        self.legacy = PySolTrace(testing = True)
        # set up dummy values
        # sun
        self.sun = self.legacy.add_sun()
        self.sun.position = Point(608, 303, 1000)
        self.sun.shape = 'b'
        self.sun.sigma = .5
        self.sun_args = _STS.sun(608, 303, 1000, .5, 'b'.encode())

        # optical property set
        self.opt = self.legacy.add_optic('dummy')

        # front face object (f is 6th letter)
        self.opt.front.dist_type       = 'f'
        self.opt.front.refraction_real = 1.6
        self.opt.front.reflectivity    = .6
        self.opt.front.transmissivity  = .6
        self.opt.front.slope_error     = 6
        self.opt.front.spec_error      = 6

        # back face object (b is 2nd letter)
        self.opt.back.dist_type       = 'p'
        self.opt.back.refraction_real = 1.2
        self.opt.back.reflectivity    = .2
        self.opt.back.transmissivity  = .2
        self.opt.back.slope_error     = 2
        self.opt.back.spec_error      = 2

        self.opt_args   = _STS.optical_properties_set("dummy".encode(), 1.6, 1.2, 2)
        self.front_args = _STS.optical_properties_face(.6, .6, 6, 6, 'f'.encode())
        self.back_args  = _STS.optical_properties_face(.2, .2, 2, 2, 'p'.encode())

        # dummy element (e is 5th letter)
        self.stage = self.legacy.add_stage()
        self.el = self.stage.add_element()

        self.el.optic    = self.opt
        self.el.position = Point(5, 5, 5)
        self.el.aim      = Point(5, 5, 5)
        self.el.zrot     = 5
        self.el.aperture_circle(5)
        self.el.surface_parabolic(5, 5)

        self.el_args = _STS.element([5, 5, 5], [5, 5, 5], 5, True, False)
        self.opt_id = 0
        self.geom_args = _STS.geometry([5], [5, 5], b'c', b'p')

    def test_legacy_sun(self):
        self.sun.Create(self.stapi)

        rt_sun_args, *_ = self.stapi.data.sun.get()
        self.assertDictEqual(rt_sun_args, self.sun_args.ctype.value)

    def test_legacy_optic(self):
        self.opt.Create(self.stapi)

        _opt_set, _front, _back = self.stapi.data.optic.get(0)
        self.assertDictEqual(_opt_set, self.opt_args.ctype.value)
        self.assertDictEqual(_front, self.front_args.ctype.value)
        self.assertDictEqual(_back, self.back_args.ctype.value)

    def test_legacy_element(self):
        self.opt.Create(self.stapi)
        self.el.Create(self.stapi)

        args, optic_id, geom = self.stapi.data.element.get(1)
        
        self.assertDictEqual(args, self.el_args.ctype.value)
        self.assertEqual(optic_id, self.opt_id)
        self.assertEqual(geom['a_params'][0], self.geom_args.a_params[0])
        self.assertEqual(geom['s_params'][0], self.geom_args.s_params[0])
        self.assertEqual(geom['s_params'][1], self.geom_args.s_params[1])

class TowerDemoTest(STAPIv2TestCase):
    def setUp(self):
        super().setUp()

    def test_with_stages(self):
        PT = PySolTrace(testing = True)
        
        # Create two optics types - one for reflector, and one for absorber.
        opt_ref = PT.add_optic("Reflector")
        opt_ref.front.reflectivity = 1.
        opt_abs = PT.add_optic("Absorber")
        opt_abs.front.reflectivity = 0.

        # Sun
        sun = PT.add_sun()
        # Give sun an arbitrary position
        sun.position.x = 1.
        sun.position.y = -1.
        sun.position.z = 99.

        # Reflector stage
        st = PT.add_stage()

        #absorber element height
        abs_pos = Point(0., 0., 10.)

        # Create a heliostat at some random x,y position, reflecting to the receiver
        for i in range(-1,2):
            hpos = [sin(i*pi/2)*5, cos(i*pi/2)*5]
            # hpos = [random.uniform(-10,10), random.uniform(-10,10)]
            el = st.add_element()
            el.optic = opt_ref
            el.position.x = hpos[0]
            el.position.y = hpos[1]
            # calculate the vectors - receiver, sun, and aim
            rvec = (abs_pos - el.position).unitize()
            svec = sun.position.unitize()
            avec = (rvec + svec)/2.
            # assign the aim vector. scale by a large number
            el.aim = el.position + avec*100.
            # compute surface z rotation to align with plane of the ground
            el.zrot = PT.util_calc_zrot_azel(avec)
            # Set surface and aperture characteristics
            el.surface_flat()
            el.aperture_rectangle(1.0,1.95)

        sta = PT.add_stage()
        # flat absorber element
        ela = sta.add_element()
        ela.position = abs_pos
        ela.aim.z = 0.
        ela.aim.x = 0.
        ela.aim.y = 5.
        ela.optic = opt_abs
        ela.surface_flat()
        ela.aperture_rectangle(2,2)  

        # set simulation parameters
        PT.num_ray_hits = 1e3
        PT.max_rays_traced = PT.num_ray_hits*100
        PT.is_sunshape = True 
        PT.is_surface_errors = True

        PT.run(-1, True, 4)
    
    def test_without_stages(self):
        PT = PySolTrace(testing = True)
        
        # Create two optics types - one for reflector, and one for absorber.
        opt_ref = PT.add_optic("Reflector")
        opt_ref.front.reflectivity = 1.
        opt_abs = PT.add_optic("Absorber")
        opt_abs.front.reflectivity = 0.

        # Sun
        sun = PT.add_sun()
        # Give sun an arbitrary position
        sun.position.x = 1.
        sun.position.y = -1.
        sun.position.z = 99.

        #absorber element height
        abs_pos = Point(0., 0., 10.)

        # Create a heliostat at some random x,y position, reflecting to the receiver
        for i in range(-1,2):
            hpos = [sin(i*pi/2)*5, cos(i*pi/2)*5]
            # hpos = [random.uniform(-10,10), random.uniform(-10,10)]
            el = PT.add_element()
            el.optic = opt_ref
            el.position.x = hpos[0]
            el.position.y = hpos[1]
            # calculate the vectors - receiver, sun, and aim
            rvec = (abs_pos - el.position).unitize()
            svec = sun.position.unitize()
            avec = (rvec + svec)/2.
            # assign the aim vector. scale by a large number
            el.aim = el.position + avec*100.
            # compute surface z rotation to align with plane of the ground
            el.zrot = PT.util_calc_zrot_azel(avec)
            # Set surface and aperture characteristics
            el.surface_flat()
            el.aperture_rectangle(1.0,1.95)

        # flat absorber element
        ela = PT.add_element()
        ela.position = abs_pos
        ela.aim.z = 0.
        ela.aim.x = 0.
        ela.aim.y = 5.
        ela.optic = opt_abs
        ela.surface_flat()
        ela.aperture_rectangle(2,2)  

        # set simulation parameters
        PT.num_ray_hits = 1e3
        PT.max_rays_traced = PT.num_ray_hits*100
        PT.is_sunshape = True 
        PT.is_surface_errors = True

        PT.run(-1, True, 4)
 
    def test_run_reseed_run(self):
        PT = PySolTrace(testing = True)
        
        # Create two optics types - one for reflector, and one for absorber.
        opt_ref = PT.add_optic("Reflector")
        opt_ref.front.reflectivity = 1.
        opt_abs = PT.add_optic("Absorber")
        opt_abs.front.reflectivity = 0.

        # Sun
        sun = PT.add_sun()
        # Give sun an arbitrary position
        sun.position.x = 1.
        sun.position.y = -1.
        sun.position.z = 99.

        #absorber element height
        abs_pos = Point(0., 0., 10.)

        # Create a heliostat at some random x,y position, reflecting to the receiver
        for i in range(-1,2):
            hpos = [sin(i*pi/2)*5, cos(i*pi/2)*5]
            # hpos = [random.uniform(-10,10), random.uniform(-10,10)]
            el = PT.add_element()
            el.optic = opt_ref
            el.position.x = hpos[0]
            el.position.y = hpos[1]
            # calculate the vectors - receiver, sun, and aim
            rvec = (abs_pos - el.position).unitize()
            svec = sun.position.unitize()
            avec = (rvec + svec)/2.
            # assign the aim vector. scale by a large number
            el.aim = el.position + avec*100.
            # compute surface z rotation to align with plane of the ground
            el.zrot = PT.util_calc_zrot_azel(avec)
            # Set surface and aperture characteristics
            el.surface_flat()
            el.aperture_rectangle(1.0,1.95)

        # flat absorber element
        ela = PT.add_element()
        ela.position = abs_pos
        ela.aim.z = 0.
        ela.aim.x = 0.
        ela.aim.y = 5.
        ela.optic = opt_abs
        ela.surface_flat()
        ela.aperture_rectangle(2,2)  

        # set simulation parameters
        PT.num_ray_hits = 1e3
        PT.max_rays_traced = PT.num_ray_hits*100
        PT.is_sunshape = True 
        PT.is_surface_errors = True

        PT.run(608, True, 4)
        ray_data_608 = PT.raydata

        PT.run(415, True, 4)
        ray_data_415 = PT.raydata

        for i in range(min(len(ray_data_608['loc_x']), len(ray_data_415['loc_x']))):
            # check locations are different
            self.assertNotEqual(ray_data_608['loc_x'][i], ray_data_415['loc_x'][i])
            self.assertNotEqual(ray_data_608['loc_y'][i], ray_data_415['loc_y'][i])
            self.assertNotEqual(ray_data_608['loc_z'][i], ray_data_415['loc_z'][i])
        
if __name__ == '__main__':
    unittest.main()