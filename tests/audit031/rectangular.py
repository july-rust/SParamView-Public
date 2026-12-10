"""031_01 independent sampled rectangular NRZ screen; optional unchanged C++ probe."""
import argparse, csv, json, subprocess, time, tracemalloc
from pathlib import Path
import numpy as np
from scipy.signal import fftconvolve
from scipy.fft import rfft, irfft, rfftfreq

MODELS = {'thru':lambda f:np.ones_like(f), 'delay':lambda f:np.exp(-2j*np.pi*f*.25),
 'lowpass':lambda f:1/(1+1j*f/.75), 'reflection':lambda f:.65+.22*np.exp(-2j*np.pi*f*.5)-.12*np.exp(-2j*np.pi*f),
 'ac':lambda f:1j*f/(.02+1j*f), 'lossy':lambda f:.7/(1+1j*f/1.5)**2}
RATE=5e9; S=32; B=256; A=.4

def prbs(n):
    reg=127; out=[]
    for _ in range(n):
        out.append(reg&1); reg=((reg<<1)|(((reg>>6)^(reg>>5))&1))&127
    return np.array(out,dtype=bool)

def wave(bits,s,H):
    x=np.repeat(np.where(bits,A/2,-A/2),s)
    return irfft(rfft(x)*H,n=len(x))

def window(f,cap,taper):
    w=(f<=cap).astype(float)
    if taper:
        m=(f>cap*(1-taper))&(f<=cap)
        w[m]=.5*(1+np.cos(np.pi*(f[m]-cap*(1-taper))/(cap*taper)))
    return w

def eye(y,b,s,h):
    d=int(np.argmax(abs(h))); v=np.roll(y,-d).reshape(len(b),s)
    hi=v[b].min(0); lo=v[~b].max(0); valid=(hi>0)&(lo<0)
    e=np.diff(np.r_[False,np.tile(valid,2),False].astype(int))
    width=min(s,max(np.where(e==-1)[0]-np.where(e==1)[0],default=0))/s
    p=int(np.argmax(hi-lo))
    return dict(height=float((hi-lo)[p]),width=width,delay=d/s,isi=float(max(np.ptp(v[b,p]),np.ptp(v[~b,p]))),center=p/s)

def step_stats(y,s):
    # Edge at half-frame; explicitly report missing monotonic crossing as null.
    mid=len(y)//2; z=y[mid-4*s:mid+8*s]; lo=float(y[mid-16*s]); hi=float(y[mid+16*s]); gain=hi-lo
    def cross(level):
        idx=np.flatnonzero((z[:-1]<level)&(z[1:]>=level))
        if not len(idx): return None
        i=idx[0]; return (i+(level-z[i])/(z[i+1]-z[i]))/s-4
    t10,t90=(cross(lo+q*gain) if gain>1e-6 else None for q in [.1,.9])
    return dict(rise_ui=None if t10 is None or t90 is None else float(t90-t10),pre_peak=float(max(abs(z[:4*s]-lo))),post_peak=float(max(0,z[4*s:].max()-hi)),settled_gain=gain)

def compare_probe(exe,name,fn,cap,b,f,H,y,h,metrics):
    # Source grid contains every analysis bin; low-band points identify AC pole.
    grid=np.unique(np.r_[f*RATE,np.geomspace(1e3,1e9,161)])
    v=fn(grid/RATE); pat=''.join('1' if bit else '0' for bit in b)
    fields=['S21','manual',pat,len(y),S,RATE,cap*RATE,50,50,-.2,.2,0,-2,2,0,0,0,len(grid)]
    raw=subprocess.check_output([str(exe)],input=(' '.join(map(str,fields))+'\n'+''.join(f'{a:.17g} {z.real:.17g} {z.imag:.17g}\n' for a,z in zip(grid,v))).encode(),timeout=30).decode().splitlines()
    if not raw[0].startswith('OK '): raise AssertionError((name,cap,raw[0]))
    a=list(map(float,raw[0].split()[1:])); arrays={l.split(' ',1)[0]:np.fromstring(l.split(' ',1)[1],sep=' ') for l in raw[3:] if l.startswith(('rx ','tx ','impulse ','pulse '))}
    err=max(float(np.max(abs(arrays['rx']-y))),float(np.max(abs(arrays['impulse']-h))))
    assert err<1e-8,(name,cap,err)
    assert abs(a[0]-metrics['height'])<1e-8 and abs(a[1]-metrics['width'])<=1/S+1e-12,(name,cap,a[:2],metrics)
    assert abs(a[3]*RATE-metrics['delay'])<=1/S+1e-12,(name,cap,a[3],metrics)
    return err

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--out',type=Path,default=Path(__file__).parent); ap.add_argument('--probe',type=Path); args=ap.parse_args(); args.out.mkdir(parents=True,exist_ok=True)
    b=prbs(B); n=B*S; f=rfftfreq(n,1/S); x=np.repeat(np.where(b,A/2,-A/2),S); step=np.arange(B)>=B//2
    rows=[]; probe_errors=[]; checks=[]
    for name,fn in MODELS.items():
        full=np.asarray(fn(f),dtype=complex); full[-1]=full[-1].real # discrete reference only
        ref=wave(b,S,full); h0=irfft(full,n); e0=eye(ref,b,S,h0); st0=step_stats(wave(step,S,full),S)
        # Independent ordinary linear convolution of two frames, second frame.
        lin=fftconvolve(np.tile(x,2),h0)[n:2*n]; err=float(max(abs(lin-ref))); assert err<1e-12; checks.append(err)
        for cap in [1,2,4,8]:
            for t in [0,.05,.1,.15,.2]:
                H=full*window(f,cap,t); tracemalloc.start(); start=time.perf_counter(); y=wave(b,S,H); h=irfft(H,n); elapsed=time.perf_counter()-start; peak=tracemalloc.get_traced_memory()[1]; tracemalloc.stop()
                e=eye(y,b,S,h); st=step_stats(wave(step,S,H),S); assert np.isfinite(y).all()
                r=dict(channel=name,cap_GHz=cap*RATE/1e9,taper=t,nrmse=float(np.sqrt(np.mean((y-ref)**2))/A),max_error=float(max(abs(y-ref))/A),height_error=abs(e['height']-e0['height'])/A,width_error=abs(e['width']-e0['width']),delay_error_ui=abs(e['delay']-e0['delay']),isi_error_v=abs(e['isi']-e0['isi']),dc_gain_error=abs(H[0]-full[0]),rise_error_ui=None if st['rise_ui'] is None or st0['rise_ui'] is None else abs(st['rise_ui']-st0['rise_ui']),pre_peak_error_v=abs(st['pre_peak']-st0['pre_peak']),post_peak_error_v=abs(st['post_peak']-st0['post_peak']),kernel_ms=elapsed*1000,python_traced_peak_bytes=peak)
                r['dc_gain_error']=float(r['dc_gain_error']); rows.append(r)
                if args.probe and t==0: probe_errors.append(compare_probe(args.probe.resolve(),name,fn,cap,b,f,H,y,h,e))
    # Duration sensitivity of isolated block transitions, fixed discrete grid.
    dur=[]
    for name,fn in MODELS.items():
        waves=[]
        for count in [256,512,1024]:
            ff=rfftfreq(count*S,1/S); H=np.asarray(fn(ff),dtype=complex)*window(ff,4,0); H[-1]=H[-1].real
            yy=wave(np.arange(count)>=count//2,S,H); mid=len(yy)//2; waves.append(yy[mid-4*S:mid+8*S])
        dur.append(dict(channel=name,delta_256_512=float(max(abs(waves[0]-waves[1]))/A),delta_512_1024=float(max(abs(waves[1]-waves[2]))/A)))
    base={(r['channel'],r['cap_GHz']):r for r in rows if r['taper']==0}; summary=[]
    for t in [0,.05,.1,.15,.2]:
        rr=[r for r in rows if r['taper']==t]; d={'taper':t,'median_limited_nrmse':float(np.median([r['nrmse'] for r in rr if r['cap_GHz']<=20]))}
        for metric in ['nrmse','height_error','width_error','delay_error_ui','isi_error_v','rise_error_ui','pre_peak_error_v','post_peak_error_v']:
            vals=[r[metric]-base[r['channel'],r['cap_GHz']][metric] for r in rr if r[metric] is not None and base[r['channel'],r['cap_GHz']][metric] is not None]; d['max_increase_'+metric]=max(vals,default=None)
        d['rise_unavailable']=sum(r['rise_error_ui'] is None for r in rr); summary.append(d)
    result=dict(rows=len(rows),summary=summary,duration=dur,linear_convolution_max_v=max(checks),cpp_probe_count=len(probe_errors),cpp_max_error_v=max(probe_errors,default=None))
    with (args.out/'rectangular.csv').open('w') as file:
        w=csv.DictWriter(file,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
    (args.out/'rectangular_summary.json').write_text(json.dumps(result,indent=2)); print(json.dumps(result,indent=2))
if __name__=='__main__': main()
