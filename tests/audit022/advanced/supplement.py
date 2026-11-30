"""Confirm coarse-grid effect across multiple grids at identical settings."""
import csv
import runpy
import numpy as np
from scipy.integrate import quad
from scipy.special import ndtri
r=runpy.run_path(str(__import__('pathlib').Path(__file__).with_name('reference.py')))
fref=lambda g: .1**2*2*(.8/2)**2/2*np.sinc(g/2)**2*np.exp(-(2*np.pi*g*.030/(2*ndtri(.9)))**2)/(1+(g/5)**2)
ref=np.sqrt(quad(fref,0,8,epsabs=1e-15)[0])
with (r['work']/'grid_convergence.csv').open('w',newline='') as fx:
    w=csv.writer(fx);w.writerow(['points','status enum','continuous reference V','C++ V','relative error','physical upper bound V'])
    for n in [2,3,5,9,17,33,65,129,257]:
        f=np.linspace(0,8e9,n)
        a=r['send'](f'grid_{n}',["ICN 0","1 0 8000000000 2000000000 0.8 3e-11 5000000000","A 0"]+r['trace'](f,np.full(n,.1)))
        w.writerow([n,int(a[2]),ref,a[5],a[5]/ref-1,.04])
