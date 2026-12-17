"""Пример расчёта Венеры на заданную дату TT."""
import sys
from jpl_ephemeris import ephemeris

engine = ephemeris([sys.argv[1]])
engine.require_calculation_coverage('venus', 2451545.0, 2451545.0)
print(engine.calculate('venus', 2451545.0))
