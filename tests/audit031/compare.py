"""Independent periodic NRZ spectrum screen; no SParamView executable involved."""
import csv, json, numpy as np
from pathlib import Path
from scipy.signal import lfilter
OUT=Path(__file__).resolve().parent
NBIT=256; RATE=5e9; SWING=.4
REG=127; bits=[]
for _ in range(NBIT):
    bits.append(REG&1); REG=((REG<<1)|(((REG>>6)^(REG>>5))&1))&127
bits=np.array(bits,dtype=bool)
models={'thru':lambda f:np.ones_like(f), 'delay':lambda f:np.exp(-2j*np.pi*f*.25), 'lowpass':lambda f:1/(1+1j*f/.75), 'reflection':lambda f:.65+.22*np.exp(-2j*np.pi*f*.5)-.12*np.exp(-2j*np.pi*f), 'ac':lambda f:1j*f/(.02+1j*f), 'lossy':lambda f:.7/(1+1j*f/1.5)**2}
# Frequency expressed in cycles/UI. Continuous zero-order-hold spectrum with
# optional centered rectangular convolution (linear ramps, 10-90 = .8*rise).
def continuous(spp, rise, fn):
    f=np.fft.rfftfreq(NBIT*spp,1/spp)
    b=np.fft.fft(np.where(bits,SWING/2,-SWING/2))
    k=np.arange(len(f)); X=b[k%NBIT]*spp*np.sinc(f)*np.exp(-1j*np.pi*f)*np.sinc(f*rise)
    Y=X*fn(f); Y[-1]=Y[-1].real
    return np.fft.irfft(Y,n=NBIT*spp)
def metrics(y,spp,delay):
    a=np.roll(y,-int(round(delay*spp))).reshape(NBIT,spp)
    hi=a[bits].min(0); lo=a[~bits].max(0); op=(hi>0)&(lo<0)
    run=best=0
    for ok in np.tile(op,2):
        run=min(run+1,spp) if ok else 0; best=max(best,run)
    return float(np.max(hi-lo)),best/spp
rows=[]; conv=[]
for name,fn in models.items():
    delay=.25 if name=='delay' else 0
    for rise in [.1,.3]:
        # Reference 1024 and 2048 samples/UI, compare at common grid.
        ref=continuous(2048,rise,fn); r0=continuous(1024,rise,fn)
        h,w=metrics(ref,2048,delay); h0,w0=metrics(r0,1024,delay)
        delta=float(np.max(np.abs(ref[::2]-r0))/SWING)
        conv.append(dict(channel=name,ramp_ui=rise,max_delta=delta,height_delta=abs(h-h0),width_delta=abs(w-w0)))
        # All candidate frequencies evaluated on exact analytical H, no interpolation.
        spp=128; f=np.fft.rfftfreq(NBIT*spp,1/spp); k=np.arange(len(f)); b=np.fft.fft(np.where(bits,SWING/2,-SWING/2))
        X=b[k%NBIT]*spp*np.sinc(f)*np.exp(-1j*np.pi*f)*np.sinc(f*rise)
        target=ref[::16]
        for cap in [1,2,4,8]:
            for taper in [0,.05,.1,.15,.2]:
                W=(f<=cap).astype(float)
                if taper:
                    m=(f>cap*(1-taper))&(f<=cap); W[m]=.5*(1+np.cos(np.pi*(f[m]-cap*(1-taper))/(cap*taper)))
                Y=X*fn(f)*W; y=np.fft.irfft(Y,n=NBIT*spp)
                eh,ew=metrics(y,spp,delay)
                rows.append(dict(channel=name,ramp_ui=rise,cap_ratio=cap,cap_GHz=cap*RATE/1e9,taper=taper,nrmse=float(np.sqrt(np.mean((y-target)**2))/SWING),max_error=float(np.max(abs(y-target))/SWING),height_error=abs(eh-h)/SWING,width_error=abs(ew-w)))
with (OUT/'comparison.csv').open('w') as f:
    wr=csv.DictWriter(f,fieldnames=rows[0]);wr.writeheader();wr.writerows(rows)
with (OUT/'convergence.json').open('w') as f: json.dump(conv,f,indent=2)
base={(r['channel'],r['ramp_ui'],r['cap_ratio']):r for r in rows if r['taper']==0}
for taper in [0,.05,.1,.15,.2]:
    rr=[r for r in rows if r['taper']==taper]; bb=[base[(r['channel'],r['ramp_ui'],r['cap_ratio'])] for r in rr]; limited=[i for i,r in enumerate(rr) if r['cap_ratio']<=4]
    print(taper,'median limited NRMSE',np.median([rr[i]['nrmse'] for i in limited]),'max deltas NRMSE/height/width',*[max(r[m]-b[m] for r,b in zip(rr,bb)) for m in ['nrmse','height_error','width_error']])
print('convergence',max(r['max_delta'] for r in conv),max(r['height_delta'] for r in conv),max(r['width_delta'] for r in conv))
