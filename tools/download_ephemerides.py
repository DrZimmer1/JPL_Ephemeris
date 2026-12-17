"""Загрузка оригинальных BSP из NASA NAIF и Хирона из Horizons."""
import argparse
import base64
import hashlib
import json
from datetime import date
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import Request, urlopen

from catalog import BASE_URL, PACKAGES

KNOWN = {
    'de432s.bsp': 'd66c2153188958472fec67016b4b4e7a',
    'de440s.bsp': '3917ee56769db332790c751e2168843d',
    'de440.bsp': 'c9d581bfd84209dbeee8b1583939b148',
    'de442s.bsp': 'cc49327e06088124c0e39d8dde9f0b58',
}
FILES = {name: size for _,names,sizes,_,_ in PACKAGES for name,size in zip(names,sizes)}
DEFAULT_DIR = Path(__file__).resolve().parents[1] / 'ephemerides'


# ----------------------------------------------------------------------
# Проверяет формат, длину и известную официальную контрольную сумму.
def validate(path, expected_size=None, expected_md5=None):
    if expected_size is not None and path.stat().st_size != expected_size:
        raise IOError('unexpected file size')
    with path.open('rb') as file:
        if file.read(8) != b'DAF/SPK ':
            raise ValueError('not a DAF/SPK file')
        file.seek(0)
        sha256 = hashlib.sha256()
        md5 = hashlib.md5()
        for block in iter(lambda:file.read(1024*1024), b''):
            sha256.update(block)
            md5.update(block)
    if expected_md5 is not None and md5.hexdigest() != expected_md5:
        raise ValueError('MD5 does not match published value')
    return {'file':path.name,'bytes':path.stat().st_size,'sha256':sha256.hexdigest(),'md5':md5.hexdigest()}


# Открывает HTTPS-ресурс с ограниченным временем ожидания.
def request(url):
    return urlopen(Request(url,headers={'User-Agent':'JPL-Ephemeris-Downloader/0.1'}),timeout=240)


# Сохраняет во временный файл; не подменяет исправный BSP при ошибке.
def download_planets(folder, name):
    path = folder/name
    if path.exists():
        return validate(path,FILES[name],KNOWN.get(name))
    temporary = path.with_suffix('.bsp.part')
    try:
        with request(BASE_URL+name) as response, temporary.open('wb') as file:
            while block := response.read(1024*1024):
                file.write(block)
        validate(temporary,FILES[name],KNOWN.get(name))
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)
    return validate(path,FILES[name],KNOWN.get(name))


# Запрашивает отдельную эфемериду малого тела 2060 Chiron.
def download_chiron(folder,start,stop):
    path = folder/f'chiron_{start}_{stop}.bsp'
    if path.exists():
        return validate(path)
    query = urlencode({'format':'json','COMMAND':"'2060;'",'EPHEM_TYPE':'SPK','OBJ_DATA':'NO',
                       'START_TIME':f"'{start}'",'STOP_TIME':f"'{stop}'"})
    url = 'https://ssd.jpl.nasa.gov/api/horizons.api?' + query
    with request(url) as response:
        data = json.load(response)
    if not data.get('spk'):
        raise RuntimeError(data.get('error') or data.get('result') or 'No SPK returned')
    temporary = path.with_suffix('.bsp.part')
    try:
        temporary.write_bytes(base64.b64decode(''.join(data['spk'].split()),validate=True))
        validate(temporary)
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)
    path.with_suffix('.horizons.json').write_text(json.dumps({k:v for k,v in data.items() if k!='spk'},indent=2),encoding='utf-8')
    return dict(validate(path), source=url)


# ----------------------------------------------------------------------
# По умолчанию скачивает только компактную планетарную модель.
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,default=DEFAULT_DIR)
    parser.add_argument('--file',action='append',choices=sorted(FILES))
    parser.add_argument('--chiron',action='store_true')
    parser.add_argument('--start',default='1850-01-01')
    parser.add_argument('--stop',default='2150-01-01')
    args=parser.parse_args()
    if date.fromisoformat(args.start)>=date.fromisoformat(args.stop):
        parser.error('start must be before stop')
    args.out.mkdir(parents=True,exist_ok=True)
    results=[]
    for name in args.file or ['de440s.bsp']:
        result=download_planets(args.out,name)
        results.append(dict(result,source=BASE_URL+name))
        print(json.dumps(result),flush=True)
    if args.chiron:
        result=download_chiron(args.out,args.start,args.stop)
        results.append(result)
        print(json.dumps(result),flush=True)
    (args.out/'download_manifest.json').write_text(json.dumps(results,indent=2),encoding='utf-8')


if __name__=='__main__':
    main()
