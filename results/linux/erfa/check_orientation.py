"""Проверка C/Python и применения полной нутации на контрольных эпохах."""
import argparse
import ctypes
import json
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tests/acceptance'))
from check_native import open_library, require_success, coordinates, verify_point, verify_state
from jpl_ephemeris import ephemeris


# ----------------------------------------------------------------------
# Сверяет углы поворота с прямым вызовом ERFA и два интерфейса ядра.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('library', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    fixture = json.loads((ROOT / 'tests/acceptance/linux_reference.json').read_text())
    paths = [args.data / name for name in fixture['data']]
    lib = open_library(args.library)
    assert lib.jpl_orientation_model() == b'IAU2006/2000A-ERFA'
    erfa = ctypes.CDLL('liberfa.so.1')
    double_pointer = ctypes.POINTER(ctypes.c_double)
    erfa.eraNut06a.argtypes = [ctypes.c_double, ctypes.c_double, double_pointer, double_pointer]
    erfa.eraNut06a.restype = None
    erfa.eraObl06.argtypes = [ctypes.c_double, ctypes.c_double]
    erfa.eraObl06.restype = ctypes.c_double
    maxima = [0.0] * 4
    comparisons = orientation_checks = 0
    orientation_max = 0.0

    for limit in (0, 128 * 1024 * 1024):
        engine = ephemeris(paths, memory_limit=limit)
        mean = ephemeris(paths, memory_limit=limit, nutation=False)
        context = lib.jpl_create(None)
        try:
            for path in paths:
                require_success(lib, lib.jpl_load(context, str(path.resolve()).encode(), limit))
            # ----------------------------------------------------------------------
            # Состояния не зависят от профиля ориентации.
            for row in fixture['states']:
                vector = (ctypes.c_double * 6)()
                require_success(lib, lib.jpl_state(context, row['id'], row['et'], vector))
                actual = engine.state(row['id'], row['et'])
                errors = verify_state(tuple(vector), actual)
                maxima[:2] = [max(a, b) for a, b in zip(maxima[:2], errors)]
                verify_state(actual, row['expected'])
                comparisons += 1
            # ----------------------------------------------------------------------
            # Истинная эклиптика: долгота плюс dpsi, склонение через истинный наклон.
            for row in fixture['points']:
                value = coordinates()
                jd_tt = row['jd_tt']
                require_success(lib, lib.jpl_calculate(context, row['id'], jd_tt, ctypes.byref(value)))
                actual = engine.calculate(row['name'], jd_tt)
                c_result = {key: getattr(value, key) for key, _ in coordinates._fields_}
                errors = verify_point(c_result, actual)
                maxima[2:] = [max(a, b) for a, b in zip(maxima[2:], errors)]
                comparisons += 1
                if row['id'] <= 0:
                    continue
                mean_point = mean.calculate(row['name'], jd_tt)
                delta_psi, delta_epsilon = ctypes.c_double(), ctypes.c_double()
                erfa.eraNut06a(2451545.0, jd_tt - 2451545.0, ctypes.byref(delta_psi), ctypes.byref(delta_epsilon))
                longitude = math.radians(mean_point['longitude']) + delta_psi.value
                latitude = math.radians(mean_point['latitude'])
                obliquity = erfa.eraObl06(2451545.0, jd_tt - 2451545.0) + delta_epsilon.value
                declination = math.degrees(math.asin(math.sin(latitude) * math.cos(obliquity) +
                    math.cos(latitude) * math.sin(obliquity) * math.sin(longitude)))
                error = max(abs(math.remainder(actual['longitude'] - math.degrees(longitude), 360)),
                            abs(actual['latitude'] - mean_point['latitude']),
                            abs(actual['declination'] - declination))
                orientation_max = max(orientation_max, error)
                orientation_checks += 1
                assert error < 1e-9, (row, error)
        finally:
            lib.jpl_destroy(context)
    result = {'status': 'PASS', 'c_python_comparisons': comparisons,
              'max_errors': dict(zip(('position_km', 'velocity_km_s', 'angle_deg', 'speed_deg_day'), maxima)),
              'direct_erfa_orientation_checks': orientation_checks, 'orientation_max_deg': orientation_max}
    args.out.write_text(json.dumps(result, indent=2))
    print(result)


if __name__ == '__main__':
    main()
