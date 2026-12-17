"""Проверка читалки на четырёх пакетах DE; NumPy — независимый вычислитель."""
import argparse
import csv
import hashlib
import json
import struct
from pathlib import Path

import numpy as np
from jpl_ephemeris import ephemeris

KERNELS = {
    'de432s': 'd66c2153188958472fec67016b4b4e7a',
    'de440s': '3917ee56769db332790c751e2168843d',
    'de440': 'c9d581bfd84209dbeee8b1583939b148',
    'de442s': 'cc49327e06088124c0e39d8dde9f0b58',
}


# ----------------------------------------------------------------------
# Независимая интерпретация каталога DAF и полиномов Чебышёва.
class reference_kernel:
    def __init__(self, path):
        self.path = path
        self.segments = {}
        with path.open('rb') as file:
            header = file.read(1024)
            assert header[:8] == b'DAF/SPK '
            order = {b'LTL-IEEE': '<', b'BIG-IEEE': '>'}[header[88:96]]
            record = struct.unpack_from(order + 'i', header, 76)[0]
            while record:
                file.seek((record - 1) * 1024)
                block = file.read(1024)
                following, _, count = struct.unpack_from(order + 'ddd', block)
                for index in range(int(count)):
                    lo, hi, body, center, frame, kind, first, last = struct.unpack_from(
                        order + 'ddiiiiii', block, 24 + 40 * index)
                    assert frame == 1 and kind == 2 and body not in self.segments
                    self.segments[body] = (lo, hi, center, first, last)
                record = int(following)
        self.words = np.memmap(path, mode='r', dtype=order + 'f8')
        self.start = max(row[0] for row in self.segments.values())
        self.stop = min(row[1] for row in self.segments.values())

    # Использует готовые полиномы и производные NumPy, а не C++ рекурсию.
    def state(self, body, epoch):
        if body == 0:
            return np.zeros(6)
        _, _, center, first, last = self.segments[body]
        initial, interval, size, count = self.words[last - 4:last]
        size, count = int(size), int(count)
        index = min(int((epoch - initial) // interval), count - 1)
        offset = first - 1 + index * size
        midpoint, radius = self.words[offset:offset + 2]
        coefficients = self.words[offset + 2:offset + size].reshape(3, -1)
        time = (epoch - midpoint) / radius
        position = np.polynomial.chebyshev.chebval(time, coefficients.T)
        velocity = np.polynomial.chebyshev.chebval(
            time, np.polynomial.chebyshev.chebder(coefficients.T, axis=0)) / radius
        return np.r_[position, velocity] + self.state(center, epoch)

    # Добавляет стыки полиномов и обе границы покрытия к случайной выборке.
    def epochs(self, rng):
        epochs = list(rng.uniform(self.start, self.stop, 1000))
        epochs += [self.start, self.stop, np.nextafter(self.start, self.stop),
                   np.nextafter(self.stop, self.start)]
        for _, _, _, _, last in self.segments.values():
            initial, interval, _, count = self.words[last - 4:last]
            for index in np.linspace(1, int(count) - 1, 10, dtype=int):
                boundary = initial + index * interval
                epochs.extend([boundary - 1, boundary, boundary + 1])
        return sorted(set(t for t in epochs if self.start <= t <= self.stop))


# ----------------------------------------------------------------------
# Воспроизводимая выборка и проверка короткого и полного DE440.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(20261215)
    summary = {}
    with (args.out / 'reader_matrix.csv').open('w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(['kernel', 'body', 'et_tdb_s', 'position_error_km', 'velocity_error_km_s'])
        for name, expected in KERNELS.items():
            path = args.data / (name + '.bsp')
            with path.open('rb') as binary:
                assert hashlib.file_digest(binary, 'md5').hexdigest() == expected
            reference = reference_kernel(path)
            memory = ephemeris([path])
            paged = ephemeris([path], memory_limit=0)
            maximum = np.zeros(2)
            count = 0
            for epoch in reference.epochs(rng):
                for target in sorted(reference.segments):
                    actual = memory.state(target, epoch)
                    assert actual == paged.state(target, epoch)
                    desired = reference.state(target, epoch)
                    error = np.asarray(actual) - desired
                    errors = [np.linalg.norm(error[:3]), np.linalg.norm(error[3:])]
                    maximum = np.maximum(maximum, errors)
                    writer.writerow([name, target, epoch, *errors])
                    count += 1
            assert maximum[0] < 1e-5 and maximum[1] < 1e-9
            for target, (start, stop, *_) in reference.segments.items():
                memory.require_coverage(target, start, stop)
                for outside in (start - 1, stop + 1):
                    try:
                        memory.require_coverage(target, outside, outside)
                    except LookupError:
                        pass
                    else:
                        raise AssertionError('missing coverage error')
            summary[name] = {'states': count, 'max_position_error_km': float(maximum[0]),
                             'max_velocity_error_km_s': float(maximum[1]), 'coverage_checks': 42,
                             'memory_paged': 'bit-identical', 'md5': expected}
            print(name, summary[name], flush=True)
    short_path = args.data / 'de440s.bsp'
    short = reference_kernel(short_path)
    small, large = ephemeris([short_path]), ephemeris([args.data / 'de440.bsp'])
    epochs = sorted(list(rng.uniform(short.start, short.stop, 2000)) + [short.start, short.stop, 0.0])
    identical = total = 0
    maximum = 0.0
    for epoch in epochs:
        for target in short.segments:
            first, second = small.state(target, epoch), large.state(target, epoch)
            identical += first == second
            total += 1
            maximum = max(maximum, max(abs(x - y) for x, y in zip(first[:3], second[:3])))
    assert maximum < 1e-5
    summary['de440_pair'] = {'states': total, 'identical': identical, 'max_component_km': maximum}
    (args.out / 'reader_summary.json').write_text(json.dumps(summary, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
