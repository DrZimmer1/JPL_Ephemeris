"""Полный список штатных объектов и полей ответа."""
import argparse
import json
from pathlib import Path

from jpl_ephemeris import ephemeris


# ----------------------------------------------------------------------
# Создаёт контекст, проверяет покрытие и собирает словарь ответов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    args = parser.parse_args()
    jd_tt = 2451545.0
    engine = ephemeris([
        args.data / 'de440s.bsp',
        args.data / 'chiron_1850-01-01_2150-01-01.bsp',
    ])
    objects = engine.calculate_all(jd_tt)

    # ----------------------------------------------------------------------
    # Метаданные добавляет приложение, а не отдельный вызов calculate().
    result = {
        'jd_tt': jd_tt,
        'orientation_model': engine.orientation_model(),
        'objects': objects,
        'earth_state_et_0': engine.state(399, 0.0),
    }
    print(json.dumps(result, indent=2, allow_nan=False))


if __name__ == '__main__':
    main()
