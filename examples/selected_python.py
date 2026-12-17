"""Выборочный и полный пакетный запрос; дата — JD TT."""
import sys
from pathlib import Path
from jpl_ephemeris import ephemeris

# ----------------------------------------------------------------------
# Для выбранных планет и узла достаточно планетарного BSP.
data = Path(sys.argv[1])
engine = ephemeris([data / 'de440s.bsp'])
jd_tt = 2448778.920812315
print(engine.calculate_selected_json(['venus', 'moon', 'true_node'], jd_tt))

# Полный каталог требует также файл Хирона.
engine.load(data / 'chiron_1850-01-01_2150-01-01.bsp')
print(engine.calculate_all_json(jd_tt))
