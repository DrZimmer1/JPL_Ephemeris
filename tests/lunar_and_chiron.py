"""Независимая проверка геометрии Луны и опорных состояний Type 21."""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from scipy.optimize import brentq
from jpl_ephemeris import ephemeris
from reader_matrix import reference_kernel

MU = 403503.2355022598


# ----------------------------------------------------------------------
# Матрицы поворота строятся независимо от векторных функций C++.
def rotation_x(angle):
    cosine, sine = np.cos(angle), np.sin(angle)
    return np.array([[1,0,0],[0,cosine,-sine],[0,sine,cosine]])


def rotation_z(angle):
    cosine, sine = np.cos(angle), np.sin(angle)
    return np.array([[cosine,-sine,0],[sine,cosine,0],[0,0,1]])


def frame(jd):
    t = (jd - 2451545) / 36525
    coefficients = [[-.052928,10.556378,.4932044,-.00031238,-.000002788,.000000026],
                    [84381.412819,-46.811016,.0511268,.00053289,-.000000440,-.0000000176],
                    [-.041775,5038.481484,1.5584175,-.00018522,-.000026452,-.0000000148]]
    gamma, phi, psi = [np.deg2rad(np.polynomial.polynomial.polyval(t,row)/3600) for row in coefficients]
    return rotation_z(psi) @ rotation_x(-phi) @ rotation_z(-gamma)


def to_et(jd):
    anomaly = np.deg2rad(357.5277233 + 35999.05034 * (jd-2451545)/36525)
    return (jd-2451545)*86400 + .001657*np.sin(anomaly) + .000022*np.sin(2*anomaly)


def longitude_latitude(value):
    return np.array([np.rad2deg(np.arctan2(value[1],value[0]))%360,
                     np.rad2deg(np.arctan2(value[2],np.hypot(value[0],value[1])))])


def angular_error(actual, expected):
    return max(abs((actual['longitude']-expected[0]+180)%360-180),abs(actual['latitude']-expected[1]))*3600


# ----------------------------------------------------------------------
# Type 21: читает непосредственно опорные векторы из файла Horizons.
def test_chiron(paths, rng):
    kernel = paths[1]
    raw = kernel.read_bytes()
    endian = '<' if raw[88:96] == b'LTL-IEEE' else '>'
    words = np.frombuffer(raw,dtype=endian+'f8')
    engine = ephemeris(paths)
    position_max = velocity_max = derivative_max = 0.
    anchors = derivatives = 0
    record = struct.unpack_from(endian+'i',raw,76)[0]
    while record:
        offset = (record-1)*1024
        following,_,count = struct.unpack_from(endian+'3d',raw,offset)
        for i in range(int(count)):
            low,high,target,center,_,kind,first,last = struct.unpack_from(endian+'2d6i',raw,offset+24+i*40)
            assert kind == 21
            segment = words[first-1:last]
            dimension,count_records = map(int,segment[-2:])
            width = 4*dimension+11
            for row in segment[:count_records*width].reshape(count_records,width):
                epoch = row[0]
                if not low<=epoch<=high:
                    continue
                expected = np.r_[row[dimension+1:dimension+7:2],row[dimension+2:dimension+7:2]]
                actual = np.asarray(engine.state(target,epoch))-engine.state(center,epoch)
                position_max=max(position_max,float(np.linalg.norm(actual[:3]-expected[:3])))
                velocity_max=max(velocity_max,float(np.linalg.norm(actual[3:]-expected[3:])))
                anchors+=1
            for epoch in rng.uniform(low+1000,high-1000,40):
                def position(time):
                    return np.asarray(engine.state(target,time))-engine.state(center,time)
                actual=position(epoch)
                derivative=(position(epoch+10)[:3]-position(epoch-10)[:3])/20
                derivative_max=max(derivative_max,float(np.linalg.norm(actual[3:]-derivative)))
                derivatives+=1
        record=int(following)
    assert position_max<.01 and velocity_max<1e-6 and derivative_max<1e-6
    return {'anchors':anchors,'max_position_km':position_max,'max_velocity_km_s':velocity_max,
            'derivatives':derivatives,'max_derivative_km_s':derivative_max}


# ----------------------------------------------------------------------
# Геометрия без нутации: независимые векторы, эксцентриситет и корни SciPy.
def test_lunar(paths,rng):
    ref=reference_kernel(paths[0])
    engine=ephemeris([paths[0]],nutation=False)
    def moon(jd):
        epoch=to_et(jd)
        return (ref.state(301,epoch)-ref.state(399,epoch)).reshape(2,3)
    def radial(jd):
        radius,velocity=moon(jd)
        return np.dot(radius,velocity)/np.linalg.norm(radius)
    errors={'true_node':[],'true_lilith':[],'interpolated_lilith_at_apogee':[], 'speed_change_deg_day':[]}
    for jd in rng.uniform(2396900,2506100,300):
        radius,velocity=moon(jd)@frame(jd).T
        momentum=np.cross(radius,velocity)
        eccentricity=((np.dot(velocity,velocity)-MU/np.linalg.norm(radius))*radius-np.dot(radius,velocity)*velocity)/MU
        for name,value in [('true_node',[-momentum[1],momentum[0],0]),('true_lilith',-eccentricity)]:
            errors[name].append(angular_error(engine.calculate(name,jd),longitude_latitude(value)))
        for offset in np.arange(0,40,.5):
            left,right=jd+offset,jd+offset+.5
            if radial(left)>0>radial(right):
                root=brentq(radial,left,right,xtol=1e-8,rtol=1e-15)
                actual=engine.calculate('interpolated_lilith',root)
                errors['interpolated_lilith_at_apogee'].append(angular_error(actual,longitude_latitude(frame(root)@moon(root)[0])))
                before=engine.calculate('interpolated_lilith',root-1/1440)['speed']
                after=engine.calculate('interpolated_lilith',root+1/1440)['speed']
                errors['speed_change_deg_day'].append(abs(after-before))
                break
    assert all(max(errors[key])<.1 for key in list(errors)[:3])
    return {key:{'count':len(values),'max':float(max(values)),'p95':float(np.percentile(values,95))} for key,values in errors.items()}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    paths=[args.data/'de440s.bsp',args.data/'chiron_1850-01-01_2150-01-01.bsp']
    rng=np.random.default_rng(20261215)
    summary={'chiron':test_chiron(paths,rng),'lunar':test_lunar(paths,rng)}
    (args.out/'lunar_chiron_summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    print(summary,flush=True)


if __name__=='__main__':
    main()
