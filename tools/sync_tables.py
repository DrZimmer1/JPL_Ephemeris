"""Синхронизирует численные таблицы PHP с исходными таблицами C++."""
import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


# ----------------------------------------------------------------------
# Формирует только данные, не изменяет алгоритмы.
def table_text():
    sections = []
    for name in ('nutation_terms','solar_mass'):
        source = (ROOT/'src'/f'{name}.inc').read_text(encoding='utf-8')
        rows = re.findall(r'\{([^{}]+)\}', source)
        sections.append(f"    '{name}' => [\n" +
                        ''.join('        [' + ', '.join(value.strip() for value in row.split(',')) + '],\n'
                                for row in rows) + '    ],\n')
    return ('<?php\n/*----------------------------------------------------------------------*/\n'
            '// Численные таблицы IAU 2000B (ERFA) и политропы n=3; см. licenses/ERFA.txt.\n'
            'return [\n' + ''.join(sections) + '];\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args = parser.parse_args()
    target = ROOT/'bindings/php/coefficients.php'
    if args.check:
        assert target.read_text(encoding='utf-8') == table_text(), 'coefficient tables differ'
        print('coefficient tables identical')
    else:
        target.write_text(table_text(),encoding='utf-8')
