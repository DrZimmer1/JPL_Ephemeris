"""Проверка полного ответа Python и PHP относительно одиночных вызовов."""
import argparse
import json
import subprocess
from pathlib import Path

from jpl_ephemeris import BODY_IDS, ephemeris


# ----------------------------------------------------------------------
# Проверяет полную схему, JSON и отказ при отсутствии Хирона.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    args = parser.parse_args()
    paths = [args.data / 'de440s.bsp',
             args.data / 'chiron_1850-01-01_2150-01-01.bsp']
    epochs = [2451545.0, 2448778.920812315, 2461192.8139951853]
    engine = ephemeris(paths)
    comparisons = 0
    php_results = json.loads(subprocess.check_output([
        'php', str(Path(__file__).with_suffix('.php')), str(args.data)
    ], text=True))
    for jd_tt, php_objects in zip(epochs, php_results['objects'], strict=True):
        objects = engine.calculate_all(jd_tt)
        assert list(objects) == list(BODY_IDS)
        assert len(objects) == 18
        assert json.loads(engine.calculate_all_json(jd_tt)) == objects
        for name, point in objects.items():
            assert point == engine.calculate(name, jd_tt)
            assert set(point) == {'longitude', 'latitude', 'declination', 'speed', 'retrograde'}
            assert type(point['retrograde']) is bool
            for field, value in point.items():
                if field == 'retrograde':
                    assert php_objects[name][field] is value
                else:
                    assert abs(php_objects[name][field] - value) <= 1e-9
                comparisons += 1
    incomplete = ephemeris(paths[:1])
    for operation in (incomplete.calculate_all, incomplete.calculate_all_json):
        try:
            operation(epochs[0])
        except LookupError:
            pass
        else:
            raise AssertionError('missing Chiron must fail the entire response')
    assert php_results['missing_chiron_rejected']
    print(json.dumps({'status': 'PASS', 'epochs': len(epochs), 'objects': 18,
                      'cross_language_field_checks': comparisons,
                      'single_vs_batch_and_json': 'PASS',
                      'missing_chiron_rejected': True}, indent=2))


if __name__ == '__main__':
    main()
