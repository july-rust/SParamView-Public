"""Replay the base Eye suite before the delay alias and hidden-pole checks."""
import csv

import numpy as np
from scipy import fft

import reference


def main():
    reference.main()
    N, M, FS, F = reference.N, reference.M, reference.FS, reference.F
    run, tap = reference.run, reference.tap
    check, logical = reference.check, reference.logical
    rows, logs = reference.rows, reference.logs
    nlong=N+13
    dense_grid=np.unique(np.r_[np.arange(16*(N//2)+1)*FS/(16*N),np.geomspace(1e3,3e6,161)])
    d=run('delay-alias',tap([(nlong,1)]),f=dense_grid)
    target=nlong/FS
    logical('delay-alias','resolved','delay' in d.get('reject',''),'reject identifiable circularly aliased physical delay')
    logical('delay-alias','inputIdentifiable',np.max(2*np.pi*target*np.diff(dense_grid))<np.pi,'original 019 measured phase sampling condition')
    b=np.r_[np.zeros(64,int),np.ones(192,int)]
    def hidden(f):
        return 1j*f/(.1+1j*f)
    d=run('hidden-pole',hidden,pattern=b,first=1e3,cap=3e9)
    x=np.repeat(np.where(b,.2,-.2),M)
    truth=hidden(F); truth[F>3e9]=0
    y=fft.irfft(fft.rfft(x)*truth,N)
    bias=np.mean(d['rx']-y)
    check('hidden-pole','biasTheory',d['dc']*np.mean(x),bias,1e-9,'bias from unobserved pole = (estimated H0 − physical H0) × TX mean')
    logical('hidden-pole','limitationWarning','UNOBSERVED_DC_NOT_QUALIFIED' in d['diag'],'unobserved physical pole must be explicitly unqualified')
    with (reference.out/'extra-results.csv').open('w',newline='') as g:
        w=csv.writer(g);w.writerow('Test ID,Area,Input,Reference formula,Expected,Actual,Error,Criterion,Verdict,Reproduction'.split(','));w.writerows([r[:-1]+['python3 extra_022.py PROBE'] for r in rows if r[2] in ['hidden-pole','delay-alias']])
    (reference.out/'extra.log').write_text('\n'.join(logs[-2:])+f'\nDC bias {bias:.16g} V\n')
    print('Original long-delay and hidden-pole fixtures:',logs[-2:],'DC RX bias',bias)


if __name__ == '__main__':
    main()
