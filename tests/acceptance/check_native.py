"""Проверка паритета собранных нативных модулей с Linux RC; без NumPy/SWE."""
import argparse
import ctypes
import hashlib
import importlib
import json
import math
import platform
import struct
import sys
from pathlib import Path

POSITION_TOLERANCE_KM = 1e-3
VELOCITY_TOLERANCE_KM_S = 1e-7
ANGLE_TOLERANCE_DEG = 1e-6
SPEED_TOLERANCE_DEG_DAY = 1e-5


# ----------------------------------------------------------------------
# Структура точно соответствует jpl_coordinates из публичного заголовка.
class coordinates(ctypes.Structure):
    _fields_ = [("longitude", ctypes.c_double), ("latitude", ctypes.c_double),
                ("declination", ctypes.c_double), ("speed", ctypes.c_double),
                ("retrograde", ctypes.c_int)]


# Сравнивает углы по окружности и отдельно проверяет знак скорости.
def verify_point(actual, expected):
    delta_longitude = (actual['longitude'] - expected['longitude'] + 180) % 360 - 180
    angle_error = max(abs(delta_longitude), abs(actual['latitude'] - expected['latitude']),
                      abs(actual['declination'] - expected['declination']))
    speed_error = abs(actual['speed'] - expected['speed'])
    if not all(math.isfinite(actual[key]) for key in ('longitude', 'latitude', 'declination', 'speed')):
        raise AssertionError('nonfinite result')
    if angle_error > ANGLE_TOLERANCE_DEG or speed_error > SPEED_TOLERANCE_DEG_DAY:
        raise AssertionError((actual, expected, angle_error, speed_error))
    if bool(actual['retrograde']) != (actual['speed'] < 0):
        raise AssertionError('retrograde does not match own speed')
    if abs(expected['speed']) > SPEED_TOLERANCE_DEG_DAY and bool(actual['retrograde']) != expected['retrograde']:
        raise AssertionError('retrograde differs from fixture')
    return angle_error, speed_error


# Сверяет компоненты декартовых векторов в исходных единицах.
def verify_state(actual, expected):
    if len(actual) != 6 or not all(map(math.isfinite, actual)):
        raise AssertionError('invalid state')
    position_error = max(abs(a - b) for a, b in zip(actual[:3], expected[:3]))
    velocity_error = max(abs(a - b) for a, b in zip(actual[3:], expected[3:]))
    if position_error > POSITION_TOLERANCE_KM or velocity_error > VELOCITY_TOLERANCE_KM_S:
        raise AssertionError((actual, expected))
    return position_error, velocity_error


# ----------------------------------------------------------------------
# Загружает C ABI с явными типами, в том числе на Win32.
def open_library(path):
    lib = ctypes.CDLL(str(path.resolve()))
    lib.jpl_abi_version.argtypes = []
    lib.jpl_abi_version.restype = ctypes.c_uint32
    if lib.jpl_abi_version() != 1:
        raise AssertionError("C ABI version mismatch")
    pointer = ctypes.c_void_p
    lib.jpl_create.argtypes = [pointer]
    lib.jpl_create.restype = pointer
    lib.jpl_destroy.argtypes = [pointer]
    lib.jpl_destroy.restype = None
    lib.jpl_load.argtypes = [pointer, ctypes.c_char_p, ctypes.c_uint64]
    lib.jpl_load.restype = ctypes.c_int
    lib.jpl_state.argtypes = [pointer, ctypes.c_int, ctypes.c_double, ctypes.POINTER(ctypes.c_double)]
    lib.jpl_state.restype = ctypes.c_int
    lib.jpl_calculate.argtypes = [pointer, ctypes.c_int, ctypes.c_double, ctypes.POINTER(coordinates)]
    lib.jpl_calculate.restype = ctypes.c_int
    lib.jpl_last_error.argtypes = []
    lib.jpl_last_error.restype = ctypes.c_char_p
    lib.jpl_orientation_model.argtypes = []
    lib.jpl_orientation_model.restype = ctypes.c_char_p
    return lib


# Проверяет результат каждого вызова C до обращения к выходной структуре.
def require_success(lib, status):
    if status != 0:
        raise RuntimeError((status, lib.jpl_last_error()))


# ----------------------------------------------------------------------
# Выполняет один и тот же набор через Python и через отдельный C ABI.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--library', type=Path, required=True)
    parser.add_argument('--bits', type=int, choices=[32, 64], required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if struct.calcsize('P') * 8 != args.bits:
        raise AssertionError('interpreter architecture mismatch')
    fixture = json.loads(Path(__file__).with_name('linux_reference.json').read_text(encoding='utf-8'))
    paths = []
    for filename, expected_hash in fixture['data'].items():
        path = args.data / filename
        sha = hashlib.sha256()
        with path.open('rb') as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b''):
                sha.update(block)
        if sha.hexdigest() != expected_hash:
            raise AssertionError('wrong kernel: ' + filename)
        paths.append(path)

    from jpl_ephemeris import ephemeris
    native = importlib.import_module('_jpl_ephemeris')
    lib = open_library(args.library)
    if lib.jpl_orientation_model().decode() != fixture['orientation']:
        raise AssertionError('C ABI orientation mismatch')
    result = {'python': sys.version, 'bits': args.bits, 'platform': platform.platform(),
              'module': native.__file__, 'library': str(args.library.resolve()), 'runs': []}
    for memory_limit in (0, 128 * 1024 * 1024):
        engine = ephemeris(paths, memory_limit=memory_limit)
        if engine.orientation_model() != fixture['orientation']:
            raise AssertionError('Python orientation mismatch')
        ctx = lib.jpl_create(None)
        if not ctx:
            raise RuntimeError(lib.jpl_last_error())
        maxima = [0.0] * 4
        try:
            for path in paths:
                require_success(lib, lib.jpl_load(ctx, str(path.resolve()).encode('utf-8'), memory_limit))
            for row in fixture['states']:
                value = (ctypes.c_double * 6)()
                require_success(lib, lib.jpl_state(ctx, row['id'], row['et'], value))
                for actual in (engine.state(row['id'], row['et']), tuple(value)):
                    errors = verify_state(actual, row['expected'])
                    maxima[:2] = [max(a, b) for a, b in zip(maxima[:2], errors)]
            for row in fixture['points']:
                value = coordinates()
                require_success(lib, lib.jpl_calculate(ctx, row['id'], row['jd_tt'], ctypes.byref(value)))
                c_result = {key: getattr(value, key) for key, _ in coordinates._fields_}
                for actual in (engine.calculate(row['name'], row['jd_tt']), c_result):
                    errors = verify_point(actual, row['expected'])
                    maxima[2:] = [max(a, b) for a, b in zip(maxima[2:], errors)]
            result['runs'].append({'memory_limit': memory_limit, 'states': len(fixture['states']),
                                   'points': len(fixture['points']), 'interfaces': 2,
                                   'max_errors': dict(zip(('position_km', 'velocity_km_s', 'angle_deg',
                                                           'speed_deg_day'), maxima))})
        finally:
            lib.jpl_destroy(ctx)
    result['status'] = 'PASS'
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
