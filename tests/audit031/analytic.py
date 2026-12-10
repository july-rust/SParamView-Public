"""Independent time-domain reference verification for six analytic channels."""
import numpy as np
from scipy.signal import lfilter
B=256; S=2000; A=.4; reg=127; bits=[]
for _ in range(B):
    bits.append(reg&1); reg=((reg<<1)|(((reg>>6)^(reg>>5))&1))&127
b=np.asarray(bits); n=B*S; dt=1/S; phase=np.arange(n)/S; idx=np.floor(phase).astype(int); u=phase-idx
# Exact periodic linear ramp, centered on symbol boundaries.
def tx(r):
    y=(b[idx]-.5)*A; left=u<r/2; right=u>1-r/2
    v0=(b[(idx[left]-1)%B]-.5)*A; v1=y[left].copy(); y[left]=v0+(v1-v0)*(u[left]+r/2)/r
    v0=y[right].copy(); v1=(b[(idx[right]+1)%B]-.5)*A; y[right]=v0+(v1-v0)*(u[right]-1+r/2)/r
    return y
# Exact first-order state evolution for linear input within each sample interval.
def lp(x,fc):
    a=np.exp(-2*np.pi*fc*dt); q=-np.expm1(-2*np.pi*fc*dt)/(2*np.pi*fc*dt)
    drive=(q-a)*np.roll(x,1)+(1-q)*x
    y0=lfilter([1],[1,-a],drive)[-1]/(-np.expm1(-2*np.pi*fc*dt*len(x)))
    return lfilter([1],[1,-a],drive,zi=[a*y0])[0]
# Lossy second-order cascade: exact first-order solution followed by an
# independently refined piecewise-linear approximation of its smooth output.
f=np.fft.rfftfreq(n,1/S); k=np.arange(len(f)); dft=np.fft.fft((b-.5)*A)
models={'thru':lambda f:np.ones_like(f),'delay':lambda f:np.exp(-2j*np.pi*f*.25),'lowpass':lambda f:1/(1+1j*f/.75),'reflection':lambda f:.65+.22*np.exp(-2j*np.pi*f*.5)-.12*np.exp(-2j*np.pi*f),'ac':lambda f:1j*f/(.02+1j*f),'lossy':lambda f:.7/(1+1j*f/1.5)**2}
for r in [.1,.3]:
    x=tx(r); X=dft[k%B]*S*np.sinc(f)*np.exp(-1j*np.pi*f)*np.sinc(f*r)
    t={'thru':x,'delay':np.roll(x,S//4),'lowpass':lp(x,.75),'reflection':.65*x+.22*np.roll(x,S//2)-.12*np.roll(x,S),'ac':x-lp(x,.02),'lossy':.7*lp(lp(x,1.5),1.5)}
    for name,fn in models.items():
        y=np.fft.irfft(X*fn(f),n=n); err=np.max(abs(y-t[name]))/A
        print(name,r,'max normalized error',err); assert err<.002
# Separate analytic first-order step at tau multiples; exact recursion.
fc=.75; tau=1/(2*np.pi*fc); tt=np.arange(1,101)*tau/20; a=np.exp(-1/20)
step=lfilter([1-a],[1,-a],np.ones(100)); assert np.max(abs(step-(1-np.exp(-tt/tau))))<1e-13
print('analytic first-order step PASS')
