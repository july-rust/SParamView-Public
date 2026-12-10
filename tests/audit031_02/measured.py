"""Pinned public measured S4P: independent row-major MA reader + original product probe.
No above-band extrapolation; full supplied DC..40 GHz model is a conditional reference.
"""
import argparse, csv, hashlib, json, subprocess, tempfile, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "audit031"))
import numpy as np
from scipy.fft import rfftfreq, irfft
from scipy.signal import fftconvolve
from rectangular import prbs, wave, window, eye, RATE, S, B, A

BLOB="ee8327b857fae150a91c11d6045de20b6c8d7348"
def read_source(path):
    data=path.read_bytes()
    assert hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()==BLOB
    words=[]; header=None
    for line in data.decode('ascii',errors='strict').splitlines():
        text=line.split('!',1)[0].strip()
        if not text: continue
        if text.startswith('#'): header=text.lower().split(); continue
        words.extend(text.split())
    assert header==['#','hz','s','ma','r','50'],header
    a=np.asarray(words,dtype=float).reshape(-1,33); freq=a[:,0]
    assert len(freq)==4001 and np.array_equal(freq,np.arange(4001)*1e7)
    p=a[:,1:].reshape(-1,4,4,2); s=p[...,0]*np.exp(1j*np.deg2rad(p[...,1]))
    # Near 1+,3-; Far 2+,4-. Equal 50-ohm single-ended reference.
    h=(s[:,1,0]-s[:,1,2]-s[:,3,0]+s[:,3,2])/2
    assert abs(h[0].imag)<1e-9 and np.isfinite(h).all()
    return freq,h,hashlib.sha256(data).hexdigest()


def continuous_width_reference(samples,bits,samples_per_ui,delay_samples,factor=128):
    n=len(samples); m=n*factor
    source=np.fft.fft(samples)
    expanded=np.zeros(m,dtype=np.complex128)
    expanded[0]=source[0]*factor
    expanded[1:n//2]=source[1:n//2]*factor
    expanded[m-n//2+1:]=source[n//2+1:]*factor
    expanded[n//2]=source[n//2]*(factor/2)
    expanded[m-n//2]=source[n//2]*(factor/2)
    fine=np.fft.ifft(expanded).real
    phase_count=samples_per_ui*factor
    symbol_base=np.arange(len(bits))*phase_count+delay_samples*factor
    margin=np.empty(3*phase_count,dtype=np.float64)
    for q in range(3*phase_count):
        phase=q-phase_count
        values=fine[(symbol_base+phase)%m]
        high=values[bits].min()
        low=values[~bits].max()
        margin[q]=min(high,-low)
    window_size=len(margin)
    margin_min=float(np.min(margin)); margin_max=float(np.max(margin))
    positive_count=int(np.count_nonzero(margin>0))
    intervals=[]
    if np.all(margin>0):
        return 1.0,(margin_min,margin_max,positive_count,[])
    best=0.0
    for start in range(1,window_size):
        if not (margin[start]>0 and margin[start-1]<=0): continue
        count=0
        while start+count<window_size and margin[start+count]>0: count+=1
        if count==0 or start+count>=window_size: continue
        before=margin[start-1]; first=margin[start]
        left_fraction=-before/(first-before)
        last=margin[start+count-1]; after=margin[start+count]
        right_fraction=last/(last-after)
        start_phase=start-phase_count
        left=start_phase-1+left_fraction
        right=start_phase+count-1+right_fraction
        midpoint=0.5*(left+right)
        if 0<=midpoint<phase_count:
            width=right-left
            intervals.append((float(left/phase_count),float(right/phase_count),
                              float(width/phase_count),float(midpoint/phase_count)))
            best=max(best,width)
    return float(min(1.0,max(0.0,best/phase_count))),(
        margin_min,margin_max,positive_count,intervals)

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('source',type=Path);ap.add_argument('probe',type=Path);ap.add_argument('--out',type=Path,required=True);a=ap.parse_args()
    a.out.mkdir(parents=True,exist_ok=True)
    freq,h,sha=read_source(a.source)
    with tempfile.TemporaryDirectory() as tmp:
        raw=subprocess.check_output([str(a.probe.resolve()),str(a.source.resolve()),tmp],text=True,timeout=120).splitlines()
    p=np.array([list(map(float,l.split()[1:])) for l in raw if l.startswith('H ')])
    assert p.shape==(len(freq),3) and np.array_equal(p[:,0],freq)
    map_err=float(max(abs(h-(p[:,1]+1j*p[:,2])))); assert map_err<1e-6,map_err
    es=[list(map(float,l.split()[1:])) for l in raw if l.startswith('E ')]
    ys=[np.fromstring(l[3:],sep=' ') for l in raw if l.startswith('RX ')]
    rss=int(next(l.split()[1] for l in raw if l.startswith('RSS_KIB ')))
    assert len(es)==len(ys)==4
    b=prbs(B); n=B*S; f=rfftfreq(n,1/S)*RATE
    full=np.zeros(len(f),complex); m=f<=freq[-1]
    full[m]=np.interp(f[m],freq,h.real)+1j*np.interp(f[m],freq,h.imag)
    full[0]=full[0].real
    ref=wave(b,S,full); href=irfft(full,n); er=eye(ref,b,S,href)
    x=np.repeat(np.where(b,A/2,-A/2),S)
    lin=fftconvolve(np.tile(x,2),href)[n:2*n]
    assert max(abs(lin-ref))<1e-12
    rows=[]; cpp=[]
    for cap,ce,cy in zip([5e9,10e9,20e9,40e9],es,ys,strict=True):
        assert ce[0]==cap and len(cy)==n
        for taper in [0,.05,.1,.15,.2]:
            H=full*window(f,cap,taper); y=wave(b,S,H); impulse=irfft(H,n); e=eye(y,b,S,impulse)
            row=dict(cap_GHz=cap/1e9,taper=taper,nrmse=float(np.sqrt(np.mean((y-ref)**2))/A),height_v=e['height'],width_ui=e['width'],delay_ui=e['delay'],height_error=abs(e['height']-er['height'])/A,width_error=abs(e['width']-er['width']),isi_error_v=abs(e['isi']-er['isi']))
            rows.append(row)
            if taper==0:
                err=float(max(abs(cy-y))); assert err<1e-6,(cap,err)
                delay_samples=int(np.argmax(np.abs(impulse)))
                cpp_delay_samples=ce[3]*RATE*S
                assert abs(cpp_delay_samples-delay_samples)<=1e-8,(cap,cpp_delay_samples,delay_samples)
                continuous_width,debug=continuous_width_reference(cy,b,S,delay_samples)
                width_error=abs(ce[2]-continuous_width)
                assert abs(ce[1]-e['height'])<2e-6 and width_error<=0.01 and abs(ce[3]*RATE-e['delay'])<=1/S+1e-12,(cap,ce,e,continuous_width,debug)
                cpp.append(dict(cap_GHz=cap/1e9,max_rx_error_v=err,eye_height_v=ce[1],eye_width_ui=ce[2],eye_width_reference_ui=continuous_width,eye_width_abs_error_ui=width_error,sampled_eye_width_reference_ui=e['width'],delay_s=ce[3],calculation_ms=ce[4],phase_aware_interpolation_used=(bool(int(ce[5])) if len(ce)>5 else None)))
    result=dict(source_blob=BLOB,source_sha256=sha,frequency_points=len(freq),dc_model_supplied=True,mapping_max_complex_error=map_err,reference_cap_GHz=40,cpp=cpp,process_peak_rss_KiB=rss,rows=rows)
    (a.out/'measured_summary.json').write_text(json.dumps(result,indent=2)); print(json.dumps(result,indent=2))
    with (a.out/'measured.csv').open('w') as file:
        w=csv.DictWriter(file,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
if __name__=='__main__': main()
