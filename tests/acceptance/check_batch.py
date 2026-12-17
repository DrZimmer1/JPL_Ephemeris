"""Проверка пакетного API через CPython и отдельную библиотеку C ABI."""
import argparse
import ctypes as c
import json
from pathlib import Path
import time

import _jpl_ephemeris as native
from jpl_ephemeris import BODY_IDS, ephemeris
from check_native import coordinates, open_library, require_success


# ----------------------------------------------------------------------
# Структура массива соответствует публичному C ABI.
class named_coordinates(c.Structure):
    _fields_ = [('name', c.c_char_p), ('value', coordinates)]


def configure_batch(lib):
    names = c.POINTER(c.c_char_p)
    points = c.POINTER(named_coordinates)
    json_slot = c.POINTER(c.c_void_p)
    lib.jpl_calculate_selected.argtypes = [c.c_void_p, c.c_double, names, c.c_size_t, points, c.c_size_t]
    lib.jpl_calculate_all.argtypes = [c.c_void_p, c.c_double, points, c.c_size_t]
    lib.jpl_calculate_selected_json.argtypes = [c.c_void_p, c.c_double, names, c.c_size_t, json_slot]
    lib.jpl_calculate_all_json.argtypes = [c.c_void_p, c.c_double, json_slot]
    for method in (lib.jpl_calculate_selected, lib.jpl_calculate_all,
                   lib.jpl_calculate_selected_json, lib.jpl_calculate_all_json):
        method.restype = c.c_int
    lib.jpl_free_json.argtypes = [c.c_void_p]
    lib.jpl_free_json.restype = None


# Считывает выделенный библиотекой JSON и гарантированно освобождает строку.
def read_json(lib, operation, *args):
    slot = c.c_void_p()
    require_success(lib, operation(*args, c.byref(slot)))
    try:
        return json.loads(c.string_at(slot))
    finally:
        lib.jpl_free_json(slot)


# Проверяет структуру, порядок, значения и тип ретроградности.
def verify_objects(actual, expected):
    assert list(actual) == list(expected), (list(actual), list(expected))
    for name, point in actual.items():
        assert set(point) == set(expected[name])
        assert type(point['retrograde']) is bool
        assert point == expected[name], (name, point, expected[name])
    return len(actual) * 5


def array_to_dict(array):
    return {item.name.decode(): {field: (bool(getattr(item.value, field)) if field == 'retrograde'
                                        else getattr(item.value, field))
                                 for field, _ in coordinates._fields_} for item in array}


def require_rejection(operation, *args):
    try:
        operation(*args)
    except (TypeError, ValueError, RuntimeError, LookupError):
        return
    raise AssertionError('invalid batch accepted')


# ----------------------------------------------------------------------
# Сравнивает одиночные и пакетные вычисления в каждом режиме чтения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--library', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    paths = [args.data / 'de440s.bsp', args.data / 'chiron_1850-01-01_2150-01-01.bsp']
    lib = open_library(args.library)
    configure_batch(lib)
    comparisons = 0
    error_checks = 0
    epochs = [2451545.0, 2448778.920812315, 2461192.8139951853]
    selections = [['VENUS', 'moon', 'true_node'], ['chiron'], ['mean_south_node', 'sun', 'interpolated_lilith'],
                  list(reversed(BODY_IDS))]
    timings = []
    for memory_limit in (0, 128 * 1024 * 1024):
        engine = ephemeris(paths, memory_limit=memory_limit)
        context = lib.jpl_create(None)
        assert context
        try:
            for path in paths:
                require_success(lib, lib.jpl_load(context, str(path.resolve()).encode(), memory_limit))
            for jd_tt in epochs:
                expected = {name: engine.calculate(name, jd_tt) for name in BODY_IDS}
                for actual in (engine.calculate_all(jd_tt), json.loads(engine.calculate_all_json(jd_tt)),
                               native.calculate_all(engine._context, jd_tt),
                               json.loads(native.calculate_all_json(engine._context, jd_tt))):
                    comparisons += verify_objects(actual, expected)
                output = (named_coordinates * len(BODY_IDS))()
                require_success(lib, lib.jpl_calculate_all(context, jd_tt, output, len(output)))
                comparisons += verify_objects(array_to_dict(output), expected)
                comparisons += verify_objects(read_json(lib, lib.jpl_calculate_all_json, context, jd_tt), expected)
                for names in selections:
                    selected = {name.lower(): expected[name.lower()] for name in names}
                    encoded = (c.c_char_p * len(names))(*(name.encode() for name in names))
                    output = (named_coordinates * len(names))()
                    for actual in (engine.calculate_selected(names, jd_tt),
                                   json.loads(engine.calculate_selected_json(names, jd_tt)),
                                   native.calculate_selected(engine._context, names, jd_tt),
                                   json.loads(native.calculate_selected_json(engine._context, names, jd_tt))):
                        comparisons += verify_objects(actual, selected)
                    require_success(lib, lib.jpl_calculate_selected(context, jd_tt, encoded, len(names), output, len(output)))
                    comparisons += verify_objects(array_to_dict(output), selected)
                    comparisons += verify_objects(read_json(lib, lib.jpl_calculate_selected_json, context, jd_tt,
                                                           encoded, len(names)), selected)
            # ----------------------------------------------------------------------
            # Невалидные запросы не меняют буфер и не публикуют JSON.
            jd_tt = epochs[0]
            invalid_lists = [[], ['venus', 'VENUS'], ['venus', 'unknown'], [['venus']], [1], 'venus',
                             {'name': 'venus'}, ['venus\x00extra'], ['venus'] * 19]
            for names in invalid_lists:
                for operation in (engine.calculate_selected, engine.calculate_selected_json):
                    require_rejection(operation, names, jd_tt)
                    error_checks += 1
            for names in ([], [b'venus', b'VENUS'], [b'venus', b'unknown'], [None]):
                encoded = (c.c_char_p * len(names))(*names)
                output = (named_coordinates * 18)()
                c.memset(c.byref(output), 0xA5, c.sizeof(output))
                before = bytes(output)
                assert lib.jpl_calculate_selected(context, jd_tt, encoded, len(names), output, 18) == 1
                assert bytes(output) == before
                slot = c.c_void_p()
                assert lib.jpl_calculate_selected_json(context, jd_tt, encoded, len(names), c.byref(slot)) == 1
                assert not slot.value
                error_checks += 2
            output = (named_coordinates * 18)()
            assert lib.jpl_calculate_all(context, jd_tt, output, 17) == 1
            assert lib.jpl_calculate_all(context, jd_tt, None, 18) == 1
            assert lib.jpl_calculate_all_json(context, jd_tt, None) == 1
            require_rejection(engine.calculate_selected, ['sun'], float('nan'))
            error_checks += 4
            # ----------------------------------------------------------------------
            # Сравнивает время одного и того же запроса без учёта загрузки BSP.
            for label, operation in [('selected', lambda: engine.calculate_selected(['sun', 'moon', 'venus'], jd_tt)),
                                     ('full', lambda: engine.calculate_all(jd_tt))]:
                operation()
                start = time.perf_counter()
                for _ in range(30):
                    operation()
                timings.append({'memory_limit': memory_limit, 'method': label,
                                'mean_ms': (time.perf_counter() - start) * 1000 / 30})
        finally:
            lib.jpl_destroy(context)
    # ----------------------------------------------------------------------
    # Выборочные запросы не требуют покрытия незапрошенного Хирона.
    engine = ephemeris(paths[:1])
    assert list(engine.calculate_selected(['venus', 'moon'], epochs[0])) == ['venus', 'moon']
    require_rejection(engine.calculate_all, epochs[0])
    require_rejection(engine.calculate_all_json, epochs[0])
    require_rejection(engine.calculate_selected, ['venus', 'chiron'], epochs[0])
    context = lib.jpl_create(None)
    try:
        require_success(lib, lib.jpl_load(context, str(paths[0].resolve()).encode(), 0))
        encoded = (c.c_char_p * 2)(b'venus', b'moon')
        assert list(read_json(lib, lib.jpl_calculate_selected_json, context, epochs[0], encoded, 2)) == ['venus', 'moon']
        output = (named_coordinates * 18)()
        before = bytes(output)
        assert lib.jpl_calculate_all(context, epochs[0], output, 18) == 2
        assert bytes(output) == before
        slot = c.c_void_p()
        assert lib.jpl_calculate_all_json(context, epochs[0], c.byref(slot)) == 2
        assert not slot.value
    finally:
        lib.jpl_destroy(context)
    error_checks += 6
    report = {'status': 'PASS', 'field_comparisons': comparisons, 'error_checks': error_checks,
              'timings': timings, 'module': native.__file__, 'library': str(args.library.resolve())}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
