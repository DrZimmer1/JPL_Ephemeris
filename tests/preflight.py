"""Проверка высокоуровневого покрытия и контекстов с разными файлами."""
import argparse
import json
from pathlib import Path
from jpl_ephemeris import ephemeris
from smoke import expect_error


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    args=parser.parse_args()
    small=ephemeris([args.data/'de440s.bsp'])
    large=ephemeris([args.data/'de440.bsp'])
    small.require_calculation_coverage('mars',2451545,2451546)
    small.require_calculation_coverage('interpolated_lilith',2451545,2451546)
    expect_error(LookupError,lambda:small.require_calculation_coverage('mars',2350000,2350001))
    large.require_calculation_coverage('mars',2350000,2350001)
    expect_error(LookupError,lambda:small.require_calculation_coverage('interpolated_lilith',2396800,2396800))
    expect_error(LookupError,lambda:small.require_calculation_coverage('chiron',2451545,2451545))
    before=small.calculate('mars',2451545)
    assert before==large.calculate('mars',2451545)
    small.load(args.data/'chiron_1850-01-01_2150-01-01.bsp')
    small.require_calculation_coverage('chiron',2451545,2451545)
    assert small.calculate('mars',2451545)==before
    print(json.dumps({'preflight':'PASS','separate_contexts':'PASS','load_invalidation':'PASS'}))


if __name__=='__main__':
    main()
