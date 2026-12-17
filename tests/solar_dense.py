"""Плотная выборка около двух покрытий Солнцем; отдельно от обычных дат."""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
import swisseph as swe
from jpl_ephemeris import ephemeris
from compare_swe import difference, reference, statistics


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    swe.set_ephe_path(str(args.data))
    swe.set_jpl_file('de440.eph')
    engine=ephemeris([args.data/'de440s.bsp'])
    rows=[]
    # Два независимо выделенных события, окно ±2 суток.
    for name,body,center in [('venus',swe.VENUS,swe.julday(1870,12,7)),('saturn',swe.SATURN,swe.julday(1975,7,15))]:
        for offset in range(-2880,2881,10):
            jd=center+offset/1440
            actual=engine.calculate(name,jd)
            desired=reference(jd,body)
            sun=reference(jd,swe.SUN)
            lon,lat=np.deg2rad(desired[:2])
            slon,slat=np.deg2rad(sun[:2])
            cosine=np.sin(lat)*np.sin(slat)+np.cos(lat)*np.cos(slat)*np.cos(lon-slon)
            elongation=np.rad2deg(np.arccos(np.clip(cosine,-1,1)))*3600
            radius=np.rad2deg(np.arcsin(695700/(sun[2]*149597870.7)))*3600
            rows.append([name,jd,offset,elongation,radius,difference(actual['longitude'],desired[0])*3600,
                         (actual['speed']-desired[3])*3600])
    with (args.out/'solar_dense.csv').open('w',newline='') as file:
        writer=csv.writer(file)
        writer.writerow(['body','jd_tt','offset_min','elongation_arcsec','solar_radius_arcsec','longitude_delta_arcsec','speed_delta_arcsec_day'])
        writer.writerows(rows)
    summary={}
    for name in ('venus','saturn'):
        selected=[row for row in rows if row[0]==name]
        summary[name]={'count':len(selected),'inside_disk':int(sum(row[3]<row[4] for row in selected)),
                       'longitude_arcsec':statistics([row[5] for row in selected]),
                       'speed_arcsec_day':statistics([row[6] for row in selected])}
    (args.out/'solar_summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    print(summary)


if __name__=='__main__':
    main()
