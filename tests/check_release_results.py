"""Пороговая проверка численных отчётов, независимая от их форматирования."""
import argparse
import csv
import json
import math
from pathlib import Path

# Пороги регрессии по согласованной выборке DE440, не универсальная физическая точность.
SWE_LIMITS = {
    'sun': (0.005, 0.005, 0.01), 'moon': (0.01, 0.005, 0.4),
    'mercury': (0.005, 0.005, 0.06), 'venus': (0.005, 0.005, 0.02),
    'mars': (0.005, 0.005, 0.015), 'jupiter': (0.005, 0.005, 0.01),
    'saturn': (0.005, 0.005, 0.01), 'uranus': (0.005, 0.005, 0.01),
    'neptune': (0.005, 0.005, 0.01), 'pluto': (0.005, 0.005, 0.04),
    'mean_node': (0.4, 0.005, 0.005), 'true_node': (0.03, 0.005, 0.01),
    'mean_lilith': (0.5, 0.02, 0.02), 'true_lilith': (0.7, 0.08, 0.25),
    'interpolated_lilith': (1800, 200, 300),
}


# ----------------------------------------------------------------------
# Не допускает NaN, бесконечность или превышение указанного порога.
def require_limit(value, limit, name):
    if not math.isfinite(value) or abs(value) > limit:
        raise AssertionError(f'{name}: {value} exceeds {limit}')


# ----------------------------------------------------------------------
# Проверяет размер и каждую строку сравнений с SWE, включая ретро.
def check_swe(folder):
    counts = {name: 0 for name in SWE_LIMITS}
    retro_mismatches = {name: 0 for name in SWE_LIMITS}
    with (folder / 'swe_comparison.csv').open(newline='') as stream:
        for row in csv.DictReader(stream):
            name = row['body']
            counts[name] += 1
            require_limit(float(row['jd_tt']), 3e6, 'JD TT')
            for key, limit in zip(('longitude_arcsec', 'latitude_arcsec', 'speed_arcsec_day'), SWE_LIMITS[name]):
                require_limit(float(row[key]), limit, f'{name}/{key}')
            mismatch = int(row['retro_mismatch'])
            if mismatch not in (0, 1):
                raise AssertionError('invalid retro flag')
            retro_mismatches[name] += mismatch
    if any(count != 2133 for count in counts.values()):
        raise AssertionError(counts)
    for name, count in retro_mismatches.items():
        require_limit(count, 50 if name == 'interpolated_lilith' else 0, name + '/retro')
    return sum(counts.values())


# ----------------------------------------------------------------------
# Проверяет плотную выборку покрытий отдельно от обычных координат.
def check_solar(folder):
    summary = json.loads((folder / 'solar_summary.json').read_text())
    for name in ('venus', 'saturn'):
        record = summary[name]
        if record['count'] != 577:
            raise AssertionError(record)
        require_limit(record['longitude_arcsec']['max'], 0.4, name + '/solar longitude')
        require_limit(record['speed_arcsec_day']['max'], 16, name + '/solar speed')
    with (folder / 'solar_dense.csv').open(newline='') as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 1154:
        raise AssertionError('solar row count')
    for row in rows:
        for key, value in row.items():
            if key not in ('body', 'planet', 'name'):
                try:
                    number = float(value)
                except ValueError:
                    continue
                if not math.isfinite(number):
                    raise AssertionError((key, value))
    return len(rows)


# ----------------------------------------------------------------------
# Проверяет остальные отчёты, их объёмы и допустимые ошибки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('results', type=Path)
    args = parser.parse_args()
    folder = args.results
    reader = json.loads((folder / 'reader_summary.json').read_text())
    for name, count in [('de432s', 15386), ('de440s', 15470), ('de440', 15512), ('de442s', 15288)]:
        entry = reader[name]
        if entry['states'] != count or entry['coverage_checks'] != 42 or entry['memory_paged'] != 'bit-identical':
            raise AssertionError(entry)
        require_limit(entry['max_position_error_km'], 1e-6, name + '/position')
        require_limit(entry['max_velocity_error_km_s'], 1e-12, name + '/velocity')
    pair = reader['de440_pair']
    if pair['states'] != 28042 or pair['identical'] < 28028:
        raise AssertionError(pair)
    require_limit(pair['max_component_km'], 1e-6, 'DE440 pair')
    php = json.loads((folder / 'php_summary.json').read_text())
    if (php['states'], php['points'], php['retro_mismatches']) != (2400, 3600, 0):
        raise AssertionError(php)
    for name, limit in {'position_km': 1e-3, 'velocity_km_s': 1e-7, 'angle_deg': 1e-6, 'speed_deg_day': 1e-5}.items():
        require_limit(php['max'][name], limit, 'PHP/' + name)
    lunar = json.loads((folder / 'lunar_chiron_summary.json').read_text())
    chiron = lunar['chiron']
    if chiron['anchors'] != 7272 or chiron['derivatives'] != 640:
        raise AssertionError(chiron)
    require_limit(chiron['max_position_km'], 1e-4, 'Chiron anchors')
    require_limit(chiron['max_velocity_km_s'], 1e-8, 'Chiron speed')
    require_limit(chiron['max_derivative_km_s'], 1e-7, 'Chiron derivative')
    for name, limit in {'true_node': 1e-5, 'true_lilith': 1e-5, 'interpolated_lilith_at_apogee': 0.001, 'speed_change_deg_day': 0.0001}.items():
        entry = lunar['lunar'][name]
        if entry['count'] != 300:
            raise AssertionError(entry)
        require_limit(entry['max'], limit, name)
    stations = json.loads((folder / 'station_summary.json').read_text())
    if stations['stations'] != 71:
        raise AssertionError(stations)
    require_limit(stations['default_same_method']['max'], 0.5, 'station same method')
    require_limit(stations['mean_ecliptic']['max'], 0.5, 'station mean ecliptic')
    for step in (10, 20, 40, 80, 160):
        require_limit(stations[str(step)]['max'], 0.05, f'station convergence {step}')
    result = {'status': 'PASS', 'swe_rows': check_swe(folder), 'solar_rows': check_solar(folder),
              'reader_states': 61656, 'php_checks': 6000, 'stations': 71}
    (folder / 'release_gates.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
