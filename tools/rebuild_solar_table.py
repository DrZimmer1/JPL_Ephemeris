"""Воспроизводит таблицу проекционной массы политропы Лейна — Эмдена n=3."""
import argparse
from pathlib import Path

import numpy as np
from scipy.integrate import solve_ivp, quad
from scipy.interpolate import CubicSpline


# ----------------------------------------------------------------------
# Интегрирует уравнение Лейна — Эмдена до первой положительной границы.
def solve_polytrope():
    def equation(radius, state):
        return [state[1], -2*state[1]/radius - max(state[0],0)**3]
    def surface(radius,state):
        return state[0]
    surface.terminal = True
    surface.direction = -1
    start = 1e-6
    solution=solve_ivp(equation,[start,10],[1-start*start/6,-start/3],events=surface,
                       rtol=2e-12,atol=1e-13,dense_output=True,max_step=.025)
    return solution,start,solution.t_events[0][0]


# Вычисляет массу в цилиндре и сплайн на равномерной сетке.
def coefficients():
    solution,start,radius=solve_polytrope()
    def density(r):
        return max(solution.sol(max(r*radius,start))[0],0)**3
    mass=quad(lambda r:r*r*density(r),0,1,epsabs=1e-13)[0]
    def factor(b):
        if b==0:
            return quad(density,0,1,epsabs=1e-13)[0]/(2*mass)
        if b==1:
            return 1.
        inside=quad(lambda r:r*r*density(r),0,b,epsabs=1e-13)[0]
        outside=quad(lambda r:density(r)/(1+np.sqrt(max(0,1-(b/r)**2))),b,1,epsabs=1e-13)[0]*b*b
        return (inside+outside)/(mass*b*b)
    grid=np.linspace(0,1,257)
    spline=CubicSpline(grid,[factor(b) for b in grid],bc_type=((1,0.),(1,-2.)))
    error=max(abs(float(spline(b))-factor(b))*b*b for b in np.linspace(.001,.999,501))
    print('root',radius,'mass',mass,'max fraction interpolation error',error)
    return spline.c[::-1].T


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    rows=coefficients()
    args.output.write_text('/*----------------------------------------------------------------------*/\n// Коэффициенты кубического сплайна проекционной массы политропы n=3.\n'+
                           ''.join('    {'+', '.join(f'{v:.17g}' for v in row)+'},\n' for row in rows),encoding='utf-8')
