"""Подбор планетарных BSP по полным астрономическим годам."""
import argparse
import json

BASE_URL = 'https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/'
PACKAGES = [
    ('DE432s', ['de432s.bsp'], [10895360], 1950, 2049),
    ('DE440s', ['de440s.bsp'], [32726016], 1850, 2149),
    ('DE442s', ['de442s.bsp'], [32701440], 1850, 2149),
    ('DE430', ['de430.bsp'], [119741440], 1550, 2649),
    ('DE440', ['de440.bsp'], [119799808], 1550, 2649),
    ('DE442', ['de442.bsp'], [119771136], 1550, 2649),
    ('DE431 part 1', ['de431_part-1.bsp'], [1436796928], -13199, 0),
    ('DE431 part 2', ['de431_part-2.bsp'], [1871023104], 2, 17190),
    ('DE431', ['de431_part-1.bsp','de431_part-2.bsp'], [1436796928,1871023104], -13199, 17190),
    ('DE441 part 1', ['de441_part-1.bsp'], [1651119104], -13199, 1968),
    ('DE441 part 2', ['de441_part-2.bsp'], [1656830976], 1970, 17190),
    ('DE441', ['de441_part-1.bsp','de441_part-2.bsp'], [1651119104,1656830976], -13199, 17190),
]
TESTED = {'DE432s','DE440s','DE440','DE442s'}


# ----------------------------------------------------------------------
# Каталог даёт рекомендации, точные границы определяются по самому BSP.
def recommend(start_year, stop_year):
    if start_year > stop_year:
        raise ValueError('start_year > stop_year')
    result = []
    for name, files, sizes, low, high in PACKAGES:
        if low <= start_year <= stop_year <= high:
            result.append({
                'name': name,
                'files': [{'filename': filename, 'url': BASE_URL + filename, 'bytes': size}
                          for filename, size in zip(files, sizes)],
                'total_bytes': sum(sizes), 'complete_astronomical_years': [low, high],
                'reader_tested': name in TESTED,
            })
    return sorted(result, key=lambda item: item['total_bytes'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('start_year', type=int)
    parser.add_argument('stop_year', type=int)
    args = parser.parse_args()
    print(json.dumps({'warning': 'Planetary coverage only; year 0 = 1 BCE. Check exact ET, margins, and model validity.',
                      'candidates': recommend(args.start_year,args.stop_year)},indent=2))
