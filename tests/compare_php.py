"""Сверяет чистый PHP с нативной сборкой IAU 2000B."""
import argparse
import csv
import json
import random
import subprocess
from pathlib import Path

from jpl_ephemeris import BODY_IDS, ephemeris

ROOT = Path(__file__).resolve().parents[1]


# ----------------------------------------------------------------------
# Сравнивает сырые векторы и пять полей итогового ответа.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    chiron = args.data / 'chiron_1850-01-01_2150-01-01.bsp'
    paths = [args.data / 'de440s.bsp', chiron]
    engine = ephemeris(paths)
    assert engine.orientation_model() == 'IAU2006/2000B'
    rng = random.Random(20261215)
    dates = [2451545., 2460000.5] + [rng.uniform(2396900, 2506100) for _ in range(198)]
    requests = [dict(mode='state', target=target, time=rng.uniform(-4.5e9, 4.5e9))
                for _ in range(200) for target in (10,301,399,199,299,4,5,6,7,8,9,20002060)]
    requests += [dict(mode='calculate', target=target, time=jd)
                 for jd in dates for target in BODY_IDS.values()]
    payload = ''.join(json.dumps(row) + '\n' for row in requests)
    proc = subprocess.run(['php', str(ROOT / 'tests/php_probe.php'), *map(str, paths)],
                          input=payload, text=True, capture_output=True, check=True)
    answers = [json.loads(line) for line in proc.stdout.splitlines()]
    assert len(answers) == len(requests)
    maximum = {'position_km': 0., 'velocity_km_s': 0., 'angle_deg': 0., 'speed_deg_day': 0.}
    with (args.out / 'php_comparison.csv').open('w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(['mode', 'target', 'time', 'position_or_angle_error', 'velocity_or_speed_error'])
        for row, actual in zip(requests, answers):
            target, time = row['target'], row['time']
            if row['mode'] == 'state':
                desired = engine.state(target, time)
                pos = max(abs(a-b) for a,b in zip(actual[:3],desired[:3]))
                vel = max(abs(a-b) for a,b in zip(actual[3:],desired[3:]))
                maximum['position_km'] = max(maximum['position_km'], pos)
                maximum['velocity_km_s'] = max(maximum['velocity_km_s'], vel)
                assert pos < 1e-3 and vel < 1e-7
            else:
                desired = engine.calculate(target, time)
                pos = max(abs((actual['longitude'] - desired['longitude'] + 180) % 360 - 180),
                          abs(actual['latitude'] - desired['latitude']), abs(actual['declination'] - desired['declination']))
                vel = abs(actual['speed'] - desired['speed'])
                maximum['angle_deg'] = max(maximum['angle_deg'], pos)
                maximum['speed_deg_day'] = max(maximum['speed_deg_day'], vel)
                assert pos < 1e-6 and vel < 1e-5 and actual['retrograde'] == desired['retrograde']
            writer.writerow([row['mode'], target, time, pos, vel])
    summary = {'states': 2400, 'points': len(requests) - 2400, 'max': maximum, 'retro_mismatches': 0}
    (args.out / 'php_summary.json').write_text(json.dumps(summary, indent=2), encoding='utf-8')
    print(summary, flush=True)


if __name__ == '__main__':
    main()
