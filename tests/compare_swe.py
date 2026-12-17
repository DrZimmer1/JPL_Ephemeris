"""Сверка видимых координат DE440; Swiss Ephemeris только для QA."""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
import swisseph as swe
from scipy.optimize import brentq
from jpl_ephemeris import ephemeris

OBJECTS = {
    'sun': swe.SUN, 'moon': swe.MOON, 'mercury': swe.MERCURY, 'venus': swe.VENUS,
    'mars': swe.MARS, 'jupiter': swe.JUPITER, 'saturn': swe.SATURN, 'uranus': swe.URANUS,
    'neptune': swe.NEPTUNE, 'pluto': swe.PLUTO, 'mean_node': swe.MEAN_NODE,
    'true_node': swe.TRUE_NODE, 'mean_lilith': swe.MEAN_APOG, 'true_lilith': swe.OSCU_APOG,
    'interpolated_lilith': swe.INTP_APOG,
}
FLAGS = swe.FLG_JPLEPH | swe.FLG_SPEED


def difference(left, right):
    return (left - right + 180) % 360 - 180


# Принудительно проверяет флаг JPL; скрытый Moshier недопустим.
def reference(jd, body, flags=FLAGS):
    values, actual_flags = swe.calc(jd, body, flags)
    if actual_flags & 7 != swe.FLG_JPLEPH:
        raise RuntimeError(f'JPL fallback: {actual_flags}')
    return values


def statistics(values):
    values = np.abs(values)
    return {'max': float(np.max(values)), 'p95': float(np.percentile(values,95)),
            'median': float(np.median(values))}


# ----------------------------------------------------------------------
# Сравнивает углы и скорости на регулярных и случайных датах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    swe.set_ephe_path(str(args.data))
    swe.set_jpl_file('de440.eph')
    engine = ephemeris([args.data / 'de440s.bsp'])
    rng = np.random.default_rng(20261215)
    dates = sorted(np.r_[np.linspace(2396848.5,2506139.5,1133),rng.uniform(2396848.5,2506139.5,1000)])
    rows = []
    for jd in dates:
        for name, body in OBJECTS.items():
            actual = engine.calculate(name, float(jd))
            desired = reference(jd, body)
            rows.append([jd,name,difference(actual['longitude'],desired[0])*3600,
                         (actual['latitude']-desired[1])*3600,(actual['speed']-desired[3])*3600,
                         int(actual['retrograde'] != (desired[3]<0))])
    with (args.out / 'swe_comparison.csv').open('w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(['jd_tt','body','longitude_arcsec','latitude_arcsec','speed_arcsec_day','retro_mismatch'])
        writer.writerows(rows)
    summary = {'model':engine.orientation_model(), 'reference_version':swe.version,
               'dates':len(dates), 'comparisons':len(rows), 'objects':{}}
    for name in OBJECTS:
        selected = np.asarray([row[2:] for row in rows if row[1]==name])
        summary['objects'][name] = {key:statistics(selected[:, i]) for i,key in enumerate(['longitude_arcsec','latitude_arcsec','speed_arcsec_day'])}
        summary['objects'][name]['retro_mismatches'] = int(selected[:,3].sum())
    (args.out / 'swe_summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    print('SWE comparison',len(rows),'complete',flush=True)

    # ----------------------------------------------------------------------
    # Развороты: одинаковые данные и разные полуширины разностной схемы.
    steps = [1,2,5,10,20,40,80,160]
    contexts = {step:ephemeris([args.data/'de440s.bsp'],slow_step_minutes=step) for step in steps}
    mean = ephemeris([args.data/'de440s.bsp'],nutation=False)
    station_rows = []
    start, stop = swe.julday(2024,1,1), swe.julday(2028,1,1)
    for name in ['mercury','venus','mars','jupiter','saturn','uranus','neptune','pluto']:
        body = OBJECTS[name]
        grid = np.arange(start,stop+1,1.)
        previous = reference(grid[0],body)[3]
        for left,right in zip(grid,grid[1:]):
            current = reference(right,body)[3]
            if previous*current<0:
                anchor = brentq(lambda jd:reference(jd,body)[3],left,right,xtol=1e-9)
                def root(function):
                    return brentq(lambda offset:function(anchor+offset/86400),-5*86400,5*86400,xtol=.02)
                def reference_derivative(jd, step, flags):
                    h=step/1440
                    a,b,c,d=jd-h,jd+h,jd-h/2,jd+h/2
                    outer=difference(reference(b,body,flags)[0],reference(a,body,flags)[0])/(b-a)
                    inner=difference(reference(d,body,flags)[0],reference(c,body,flags)[0])/(d-c)
                    ratio=((b-a)/(d-c))**2
                    return (ratio*inner-outer)/(ratio-1)
                default=root(lambda jd:engine.calculate(name,jd)['speed'])
                mean_delta=root(lambda jd:mean.calculate(name,jd)['speed'])-root(lambda jd:reference_derivative(jd,20,FLAGS|swe.FLG_NONUT))
                for step,context in contexts.items():
                    offset=root(lambda jd:context.calculate(name,jd)['speed'])
                    reference_offset=root(lambda jd:reference_derivative(jd,step,FLAGS))
                    station_rows.append([name,anchor,step,offset,offset-default,reference_offset,offset-reference_offset,mean_delta])
            previous=current
    with (args.out/'station_convergence.csv').open('w',newline='') as file:
        writer=csv.writer(file)
        writer.writerow(['body','reference_jd_tt','halfwidth_min','offset_s','from_default_s','swe_same_offset_s','same_method_delta_s','mean_ecliptic_delta_s'])
        writer.writerows(station_rows)
    station_summary={str(step):statistics([row[4] for row in station_rows if row[2]==step]) for step in steps}
    station_summary['stations']=len(station_rows)//len(steps)
    station_summary['default_same_method']=statistics([row[6] for row in station_rows if row[2]==20])
    station_summary['mean_ecliptic']=statistics([row[7] for row in station_rows if row[2]==20])
    (args.out/'station_summary.json').write_text(json.dumps(station_summary,indent=2),encoding='utf-8')
    print(station_summary,flush=True)


if __name__ == '__main__':
    main()
