"""Проверяет новые ограничения API и отклонение ошибочных входов."""
import argparse
import ctypes
import json
import subprocess
import sys
from pathlib import Path

import _jpl_ephemeris as native
from jpl_ephemeris import ephemeris
from smoke import expect_error


# ----------------------------------------------------------------------
# Проверяет типы и допустимые границы опций на обоих уровнях Python.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--php', action='store_true')
    args = parser.parse_args()
    for value in (-1, 2**80):
        expect_error(ValueError, lambda: ephemeris(memory_limit=value))
    for value in (True, 1.5, '123'):
        expect_error(TypeError, lambda: ephemeris(memory_limit=value))
    for value in ('false', 0, 1, None):
        expect_error(TypeError, lambda: ephemeris(nutation=value))
        expect_error(TypeError, lambda: native.create_context(value))
    for value in (0, 0.5, 161, 100000, float('nan'), float('inf'), True, '5'):
        expect_error(ValueError, lambda: ephemeris(slow_step_minutes=value))
    expect_error(ValueError, lambda: ephemeris(fast_step_minutes=21))
    context = native.create_context()
    expect_error(OverflowError, lambda: native.load_kernel(context, 'missing.bsp', -1))
    expect_error(TypeError, lambda: native.load_kernel(context, 'missing.bsp', True))
    expect_error(RuntimeError, lambda: native.create_context(True, True, True, True, 100000, 5))
    engine = ephemeris(slow_step_minutes=160, fast_step_minutes=20, memory_limit=0)
    assert engine.calculate('mean_node', 2451545)['retrograde']
    expect_error(RuntimeError, lambda: engine.calculate('mean_node', 100000000))
    expect_error(RuntimeError, lambda: engine.require_calculation_coverage('mean_node', 100000000, 100000001))
    assert engine.state(0, 1e12) == (0, 0, 0, 0, 0, 0)
    if args.php:
        subprocess.run(['php', str(Path(__file__).with_name('input_contract.php'))], check=True)
    print(json.dumps({'input_contract': 'PASS', 'php': args.php}))


if __name__ == '__main__':
    main()
