"""Запускает полную численную проверку на фиксированном наборе данных."""
import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


# ----------------------------------------------------------------------
# Проверяет происхождение набора, прежде чем запускать сравнения.
def verify_data(data):
    manifest = json.loads((ROOT / 'results/current/environment.json').read_text(encoding='utf-8'))
    for name, expected in manifest['data'].items():
        path = data / name
        if path.stat().st_size != expected['bytes']:
            raise AssertionError(f'wrong size: {name}')
        with path.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest() if hasattr(hashlib, 'file_digest') else hash_stream(stream)
        if digest != expected['sha256']:
            raise AssertionError(f'wrong SHA256: {name}')


# Совместимость с интерпретаторами без hashlib.file_digest.
def hash_stream(stream):
    digest = hashlib.sha256()
    for block in iter(lambda: stream.read(1024 * 1024), b''):
        digest.update(block)
    return digest.hexdigest()


# ----------------------------------------------------------------------
# Результаты пишутся в новую папку, прежние отчёты не затираются.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--library', type=Path, required=True)
    args = parser.parse_args()
    if args.out.exists() and any(args.out.iterdir()):
        parser.error('output directory must be empty')
    args.out.mkdir(parents=True, exist_ok=True)
    verify_data(args.data)
    tasks = [
        ('smoke', ['--library', str(args.library)]),
        ('input_contract', ['--php']),
        ('preflight', [str(args.data)]),
        ('batch_api', [str(args.data)]),
    ]
    tasks.extend((name, [str(args.data), str(args.out)]) for name in
                 ('reader_matrix', 'compare_php', 'compare_swe', 'lunar_and_chiron', 'solar_dense'))
    tasks.append(('check_release_results', [str(args.out)]))
    statuses = {}
    for name, arguments in tasks:
        process = subprocess.run([sys.executable, str(ROOT / 'tests' / (name + '.py')), *arguments],
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        (args.out / (name + '.log')).write_text(process.stdout, encoding='utf-8')
        statuses[name] = 'PASS' if process.returncode == 0 else 'FAIL'
        print(name, statuses[name], flush=True)
        if process.returncode:
            break
    (args.out / 'run_status.json').write_text(json.dumps(statuses, indent=2), encoding='utf-8')
    return 0 if len(statuses) == len(tasks) and all(v == 'PASS' for v in statuses.values()) else 1


if __name__ == '__main__':
    raise SystemExit(main())
