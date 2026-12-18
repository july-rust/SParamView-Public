"""Independent periodic NRZ verification. python3 reference.py /tmp/sparam-eye-audit-probe [outdir]."""
import csv
import gzip
import hashlib
from pathlib import Path
import subprocess
import sys
import numpy as np
from scipy import fft

N, M, R = 2048, 8, 1e9
FS = M*R
F = np.arange(N//2+1)*(FS/N)
rng = np.random.default_rng(190143)
bits = rng.integers(0, 2, N//M)
bits[80:119] = 0
bits[79] = bits[119] = 1
bits[0] = bits[-1] = 1
grid = np.unique(np.r_[0.,np.geomspace(1e3,3e6,161), F])
rows, logs = [], []
raw_hashes = []
def run(tag, fun, *, f=grid, first=0, corrupt=0, param='S21', auto=False, pattern=bits, n=N, m=M,
        rate=R, cap=FS/2, zin=50, zout=50, low=-.2, high=.2, threshold=0, rmin=-1, rmax=1,
        ack=False, cancel=False, diff=False, save=False):
    f=np.unique(np.r_[first, f[f>first]])
    h=np.asarray(fun(f),dtype=complex)+np.zeros(f.shape,complex)
    if corrupt: h[0] += corrupt
    pat=pattern if isinstance(pattern,str) else ''.join(str(int(b)) for b in pattern)
    fields=[param,'auto' if auto else 'manual',pat,n,m,rate,cap,zin,zout,low,high,threshold,rmin,rmax,int(ack),int(cancel),int(diff),len(f)]
    file=' '.join(map(str,fields))+'\n'+''.join(f'{x:.17g} {y.real:.17g} {y.imag:.17g}\n' for x,y in zip(f,h))
    raw=subprocess.check_output([probe],input=file.encode())
    raw_hashes.append((tag,hashlib.sha256(file.encode()).hexdigest(),hashlib.sha256(raw).hexdigest()))
    if save:
        (out/(tag+'.in.gz')).write_bytes(gzip.compress(file.encode(),mtime=0))
        (out/(tag+'.out.gz')).write_bytes(gzip.compress(raw,mtime=0))
    lines=raw.decode().splitlines()
    logs.append(tag+' '+lines[0])
    if lines[0].startswith('REJECT '): return {'reject':lines[0][7:],'raw':raw}
    keys='height width phase delay dt dc pole run ack limited reverse rate cap ref acmodel'.split()
    d=dict(zip(keys,map(float,lines[0].split()[1:])))
    d['status']=lines[1].split(maxsplit=1)[1]
    d['diag']=set(lines[2].split()[1:])
    d['overlay']=[]
    for line in lines[3:]:
        name, numbers=line.split(maxsplit=1)
        a=np.fromstring(numbers,sep=' ')
        if name=='overlay': d[name].append(a)
        else: d[name]=a
    d['raw']=raw
    return d
def put(tid,metric,expected,actual,error,tol,ok,formula):
    rows.append([f'EYE-{tid}-{metric}','Eye Diagram',tid,formula,str(expected),str(actual),error,tol,
                 'PASS' if ok else 'FAIL',f'python3 reference.py PROBE ({tid})'])
def check(tid,metric,target,obs,tol,formula):
    err=abs(float(obs)-target)
    put(tid,metric,target,obs,err,tol,err<=tol,formula)
def logical(tid,metric,value,formula):
    put(tid,metric,True,bool(value),int(not value),'exact',bool(value),formula)
def eqword(tid,metric,target,obs,why):
    put(tid,metric,target,obs,int(target!=obs),'exact',target==obs,why)
def metrics(y,b,h,th,m):
    delay=int(np.argmax(np.abs(h)))
    arr=np.roll(y,-delay).reshape(len(b),m)
    hi=arr[b==1].min(0)
    lo=arr[b==0].max(0)
    valid=(hi>th)&(lo<th)
    if valid.all(): w=1.
    elif not valid.any(): w=0.
    else:
        ring=np.concatenate((valid,valid)).astype(int)
        edges=np.where(np.diff(np.r_[0,ring,0]))[0].reshape(-1,2)
        w=min(1,max(np.diff(edges,axis=1).ravel())/m)
    return max(hi-lo),w,delay
def cyc(x,h):
    # ordinary linear convolution of a two-frame signal; take second period.
    n=len(x)
    return np.convolve(np.tile(x,2),h)[n:2*n]
def verify(tag,fun,d,cap, *, taps=None,lo=-.2,hi=.2,th=0,nonuniform=False,pattern=bits):
    if 'reject' in d:
        eqword(tag,'run','accepted',d['reject'],'valid synthetic input')
        return None
    x=np.repeat(np.where(pattern,hi,lo),M)
    hspec=np.array(fun(F),dtype=complex)+np.zeros(F.shape,complex)
    hspec[F>cap]=0
    if taps is None: h=fft.irfft(hspec,N)
    else:
        h=np.zeros(N)
        for i,a in taps: h[i]+=a
    delta=np.r_[np.ones(M),np.zeros(N-M)]
    y=cyc(x,h)
    pulse=cyc(delta,h)
    y2=fft.irfft(hspec*fft.rfft(x),N)
    high,width,delay=metrics(y,pattern,h,th,M)
    msg='analytic tapped NRZ shift and sum' if taps is not None else 'analytic H(jf); SciPy irfft then direct linear convolution of two frames'
    for name,a,b,tol in [('TX',x,d['tx'],0),('RX',y,d['rx'],.001 if nonuniform else 3e-10),
                         ('impulse',h,d['impulse'],.005 if nonuniform else 3e-10),
                         ('pulse',pulse,d['pulse'],.005 if nonuniform else 3e-10),
                         ('directFFT',y,y2,1e-11)]:
        i=int(np.argmax(np.abs(a-b)))
        put(tag,name,float(a[i]),float(b[i]),float(abs(a[i]-b[i])),tol,abs(a[i]-b[i])<=tol,msg+f'; max over N, worst index {i}')
    for name,a,b,t in [('height',high,d['height'],.002 if nonuniform else 6e-10),
                       ('widthUI',width,d['width'],1/M),
                       ('delaySamples',delay,d['delay']/d['dt'],1)]:
        check(tag,name,a,b,t,msg+'; conditional discrete envelope and longest circular open phase')
    return y
unit = np.ones_like
phase=lambda f,k: np.exp(-2j*np.pi*f*k/FS)
tap=lambda coeff: (lambda f:sum(v*phase(f,k) for k,v in coeff))
hp=lambda f: 1j*f/(40e3+1j*f)
lp=lambda f: 1/(1+1j*f/400e6)

def main():
    global out, probe
    rows.clear()
    logs.clear()
    raw_hashes.clear()
    out = Path(sys.argv[2] if len(sys.argv) > 2 else Path(__file__).parent)
    out.mkdir(exist_ok=True,parents=True)
    probe = sys.argv[1]
    specs=[('unity',[(0,1)]),('pure-delay',[(13,1)]),('half',[(0,.5)]),
           ('severe',[(0,.001)]),('known-ISI',[(0,.65),(8,.22),(16,-.12)]),
           ('closed-ISI',[(0,.45),(8,.39),(16,.12),(24,.04)])]
    data={}
    for name,taps in specs:
        fn=tap(taps);d=run(name,fn,save=(name in ['known-ISI','closed-ISI']))
        data[name]=d;verify(name,fn,d,FS/2,taps=taps)
    for name,fn,cap in [('limited',unit,800e6),('lowpass',lp,3e9),('AC-HP',hp,3e9)]:
        d=run(name,fn,cap=cap,save=name=='AC-HP')
        data[name]=d;verify(name,fn,d,cap)
    nonuniform=np.unique(np.r_[np.geomspace(1e3,4e6,80),np.linspace(0,1,7000)**1.3*4e9])
    d=run('nonuniform',lp,f=nonuniform,cap=3e9)
    verify('nonuniform',lp,d,3e9,nonuniform=True)
    check('AC-HP','knownPoleHz',40e3,data['AC-HP']['pole'],1e-7,'one-pole ground truth')
    longest=max(len(x) for x in ''.join(str(b) for b in np.tile(bits,2)).split('1'))
    check('AC-HP','zeroRun',longest,data['AC-HP']['run'],0,'longest circular run in synthetic input, 1-runs shorter')
    for name,d in [('closed-ISI',data['closed-ISI']),('closed-threshold',run('closed-threshold',unit,threshold=.3))]:
        logical(name,'closedDiagnostic',d['width']==0 and 'CLOSED_EYE' in d['diag'],'zero threshold-open width must have CLOSED_EYE')
    check('netA-netB','maxRXdifference',.1,np.max(np.abs(data['half']['rx']-data['unity']['rx'])),3e-10,'core unity and half-gain independent transfers, same TX')
    for param,diff,z in [('S12',False,50),('Sdd21',True,100),('Sdd12',True,100)]:
        d=run(param,unit,param=param,diff=diff,zin=z,zout=z)
        logical(param,'direction',bool(d['reverse'])==param.endswith('12') and abs(d['height']-.4)<6e-10,'equal-Zref accepted signed direction/identity transfer')
    for tag,opts,reason in [
        ('unequal-Z',{'zout':75},'equal real'),('wrong-mode',{'diff':True},'THRU'),
        ('clipping',{'rmax':.15},'outside declared'),('cancel',{'cancel':True},'Cancelled'),
        ('zero-transfer',{},'zero energy'),('invalid-M',{'m':7},'radix-2'),
        ('invalid-pattern',{'pattern':'0000000000000001'},'8 high')]:
        if tag=='invalid-pattern': opts['pattern']='0000000000000000'
        d=run(tag,(lambda f:0*f) if tag=='zero-transfer' else unit,**opts)
        logical(tag,'reject',reason in d.get('reject',''),'expected rejection contains '+reason)
    for start in [0,1e3,1e4,5e4,1e5,1e6,1e7]:
        for cname,fn in [('flat',unit),('ac',hp)]:
            # AC classification for 50 kHz start > corner/2 cannot satisfy observed one-pole predicate;
            # without good low-frequency fit, rejection is expected. For 10 kHz first < fc/2 accepted.
            label=f'{cname}-start-{int(start)}'
            d=run(label,fn,first=start,cap=3e9,ack=start==5e4)
            accept=(start<1e5 and (cname=='flat' or start<=1e4))
            logical(label,'policy',(not ('reject' in d))==accept,'frequency + model-quality eligibility')
            if accept and 'reject' not in d:
                check(label,'DC',0 if cname=='ac' else 1,d['dc'],3e-10,'known analog DC value')
                check(label,'rxDelta',0,np.max(np.abs(d['rx']-(data['AC-HP']['rx'] if cname=='ac' else run(label+'-control',unit,cap=3e9)['rx']))),3e-10,'identical known H on FFT bins')
    d=run('ack-required',unit,first=5e4)
    logical('ack-required','reject','acknowledgement' in d.get('reject',''),'missing DC >10 kHz and <100 kHz requires consent')
    d=run('nonreal-DC',unit,corrupt=.03j)
    eqword('nonreal-DC','status','CORRECTED DC',d.get('status','rejected'),'locally constant positive samples permit repair')
    d=run('conflict-real-DC',unit,corrupt=-.5)
    logical('conflict-real-DC','reject','conflicts' in d.get('reject',''),'real inconsistent DC is ambiguous')
    d=run('auto',unit,auto=True,save=True)
    manual=run('resolved-manual',unit,pattern='PRBS',n=8192,m=32,cap=4e9,rate=4e9/1.5)
    for field,val in [('rate',4e9/1.5),('cap',4e9),('ref',4e9/3)]:
        check('auto',field,val,d[field],abs(val)*1e-12,'documented engineering cap, rate and reference')
    logical('auto','manual',d['raw']==manual['raw'],'exact same resolved settings and all outputs in engine; GUI input transport separately assessed')
    pr=(d['tx'][::32]>.0).astype(int)
    logical('PRBS7','period',np.array_equal(pr[:-127],pr[127:]),'127-bit sequence before finite-frame reset')
    logical('PRBS7','sequence',pr[:127].sum()==64 and len({tuple(np.roll(pr[:127],-i)[:7]) for i in range(127)})==127,'maximal seven-bit sequence cycle')
    logical('PRBS7','recurrence',np.all(pr[7:]==(pr[:-7]^pr[1:-6])),'recurrence u[n+7]=u[n] xor u[n+1] (shift register ordering)')
    d=data['AC-HP']
    def segments(a):
        shift = int(round(a['delay']/a['dt']))
        return np.array([np.take(a['rx'], np.arange(2*M)+i*M+shift, mode='wrap')
                         for i in range(len(bits))])
    segs=segments(d); o=np.array(d['overlay'])
    matches=np.all(o[:,None,:]==segs[None,:,:],axis=2)
    ix=np.flatnonzero(matches.any(0));phase_index=int(round(d['phase']*M))
    hi=np.min(segs[bits==1,phase_index]);lo=np.max(segs[bits==0,phase_index])
    logical('overlay','raw',bool(np.all(matches.any(1)) and len(o)==64 and np.array_equal(d['phases'],np.arange(2*M)/M)),'every sample equal to a real two-UI RX window; modulo frame')
    logical('overlay','classes',len(set(zip(bits[ix],bits[(ix+1)%len(bits)])))==4,'present circular 00/01/10/11')
    logical('overlay','envelope',hi in o[:,phase_index] and lo in o[:,phase_index],'exact full-frame minimum high and maximum low at reported phase')
    logical('overlay','deterministic',run('AC-HP-repeat',hp,cap=3e9)['raw']==d['raw'],'two runs byte-identical')
    # Evaluate selection of longest-run terminal edge as requested; this is supplementary to marketed guarantees.
    end=118
    put('overlay','longestEdgePresent',True,bool(matches[:,end].any()),int(not matches[:,end].any()),'exact',bool(matches[:,end].any()),'specific 39 zero-run terminal 0→1 at symbol 118, as distinct from at least one 01')
    # Circular boundary with a unique 10 transition occurring only at frame end.
    boundary=np.r_[np.zeros(160,dtype=int),np.ones(96,dtype=int)]
    db=run('circular-boundary',hp,cap=3e9,pattern=boundary)
    last=segments(db)[-1]
    logical('overlay','circular',any(np.array_equal(row,last) for row in db['overlay']),'sole 10 transition straddles final symbol and frame start')
    check('circular-boundary','longrun',160,db['run'],0,'160 zeros and 96 ones')
    with (out/'results.csv').open('w',newline='') as g:
        w=csv.writer(g);w.writerow('Test ID,Area,Input,Reference formula,Expected,Actual,Error,Criterion,Verdict,Reproduction'.split(','));w.writerows(rows)
    with (out/'fingerprints.csv').open('w',newline='') as g:
        w=csv.writer(g);w.writerow(['case','stdin_sha256','stdout_sha256']);w.writerows(raw_hashes)
    (out/'runs.log').write_text('\n'.join(logs)+'\n')
    print('Test assertions',len(rows),'failures',sum(r[-2]=='FAIL' for r in rows))
    for r in rows:
        if r[-2]=='FAIL':print(r)


if __name__ == '__main__':
    main()
