"""Executable oracle for v1.4.3: independent circuit, matrix and time models."""
from pathlib import Path
from tempfile import TemporaryDirectory
import csv, math, os, subprocess, sys, json, warnings
import numpy as np
from scipy.integrate import cumulative_trapezoid, quad
from scipy.special import i0
try:
    import skrf
except ImportError:
    skrf = None
here=Path(__file__).resolve().parent
fixture=here/'fixtures'
fixture.mkdir(exist_ok=True)
tmp=TemporaryDirectory()
records=[]
logs=[]
curr=''
area=''
def cmd(mode, file, *args):
    proc=subprocess.run([os.getenv('PROBE','/tmp/sparamview_019_netprobe'),mode,str(file),tmp.name,*map(str,args)],capture_output=True,text=True)
    if proc.returncode not in [0,3]:raise RuntimeError(proc.stderr)
    logs.append({'test':curr,'file':file.name,'mode':mode,'args':list(map(str,args)),'rc':proc.returncode,'result':proc.stdout})
    return proc.stdout
def record(test, expected, actual, tol=None, reference='', note=''):
    if tol is None:
        err='' if expected==actual else 'mismatch'
        verdict='PASS' if expected==actual else 'FAIL'
        criterion='exact'
    else:
        x,y=np.asarray(expected),np.asarray(actual)
        if x.shape!=y.shape:err=math.inf
        else:
            with np.errstate(invalid='ignore'):
                z=np.where((x==y)|(np.isnan(x)&np.isnan(y)),0,abs(x-y))
            err=float(np.max(z,initial=0))
        verdict='PASS' if err<=tol else 'FAIL'
        criterion=f'max abs error <= {tol:g}'
    def rep(a):
        if isinstance(a,(list,np.ndarray)):
            v=np.asarray(a)
            if v.size>5: return f'{v.shape} samples; first={v.flat[0]}; last={v.flat[-1]}'
            return str(v.tolist())
        return str(a)
    records.append(dict(area=area,test_id=test,input=curr,reference=reference,expected=rep(expected),actual=rep(actual),error=err,criterion=criterion,verdict=verdict,note=note))
def mkdirfile(name,txt):
    global curr
    p=fixture/name;p.write_text(txt);curr=p.name
    return p
def emit(name,f,arr,version='2.0',fmt='RI',unit='Hz',order='21_12',matrix='Full',ref=None,extra='',multiline=False):
    arr=np.asarray(arr,dtype=complex)
    n=arr.shape[-1];freq=np.asarray(f)
    oline=f'# {unit} S {fmt} R '+(' '.join(map(str,ref)) if version=='1.1' else '50')
    labels='! Port [1] = FIRST\n'
    if version.startswith('2'):
        t=f'[Version] {version}\n{oline}\n[Number of Ports] {n}\n[Number of Frequencies] {len(f)}\n'
        if n==2:t+=f'[Two-Port Data Order] {order}\n'
        t+=f'[Matrix Format] {matrix}\n'
        if ref is not None:t+='[Reference]\n'+' '.join(map(str,ref))+'\n'
        t+=extra+labels+'[Network Data]\n'
    else:t=oline+'\n'+labels
    for h,s in zip(freq,arr):
        if matrix=='Lower': v=s[np.tril_indices(n)]
        elif matrix=='Upper': v=s[np.triu_indices(n)]
        else:v=(s.T if n==2 and order=='21_12' else s).ravel()
        if fmt=='RI': b=np.column_stack([v.real,v.imag])
        else:
            amp=np.abs(v)
            b=np.column_stack([20*np.log10(amp) if fmt=='DB' else amp,np.angle(v,deg=True)])
        pairs=[' '.join(format(w,'.17g') for w in pair) for pair in b]
        if multiline:
            split=max(1,len(pairs)//2);t+=format(h,'.17g')+' '+' '.join(pairs[:split])+' ! first part\n'+' '.join(pairs[split:])+'\n'
        elif n>2 and version[0]=='1':
            for row in range(n):
                for j in range(0,n,4):
                    prefix=format(h,'.17g')+' ' if row==0 and j==0 else ''
                    t+=prefix+' '.join(pairs[row*n+j:row*n+min(n,j+4)])+'\n'
        else:t+=format(h,'.17g')+' '+' '.join(pairs)+'\n'
    if version.startswith('2'):t+='[End]\n'
    return mkdirfile(name,t)
def matrix(file):
    out=cmd('matrix',file)
    if out.startswith('ERROR'): raise ValueError(out)
    rows=[s.split() for s in out.splitlines()]
    meta=rows[0];z0=np.array(rows[1][1:],float);hz=np.array(rows[2][1:],float)
    n=int(meta[2]);s=np.zeros((len(hz),n,n),complex)
    for row in rows:
        if row and row[0]=='S':
            v=np.asarray(row[3:],float);s[:,int(row[1]),int(row[2])]=v[::2]+1j*v[1::2]
    return meta[1],z0,hz,s,'LABEL FIRST' in out
def scikit_parse(id,file,expected):
    if skrf is None: return
    try:
        with warnings.catch_warnings():
            warnings.simplefilter('ignore')
            v=skrf.Network(str(file)).s
        record(id,expected,v,2e-12,'scikit-rf on the identical fixture (independent reader)')
    except Exception as e:
        records.append(dict(area=area,test_id=id,input=curr,reference='scikit-rf',expected='read',actual=str(e),error='',criterion='read exact format',verdict='NOT VERIFIED',note='external reader limitation'))
def parse_tests():
    global area
    area='Touchstone Parser'
    for idx,(ver,fmt,unit,scale,order) in enumerate([('1.0','RI','Hz',1,'21_12'),('1.1','MA','kHz',1e3,'21_12'),('2.0','DB','MHz',1e6,'12_21'),('2.1','RI','GHz',1e9,'21_12')]):
        ar=np.array([[[.17+.09j,.4-.25j],[-.24+.51j,-.12-.27j]],[[.52+.08j,.13-.04j],[-.3+.55j,-.26-.11j]]])
        ref=[50,75] if ver=='1.1' else [52,67] if ver[0]=='2' else None
        p=emit('formats_'+str(idx)+'.s2p',[1,3],ar,ver,fmt,unit,order,ref=ref,multiline=ver[0]=='2')
        v,z,h,s,label=matrix(p)
        record('TS-FMT'+str(idx),ar,s,2e-12,'separately assigned nonreciprocal complex entries')
        record('TS-META'+str(idx),(ver,ref or [50,50],[scale,3*scale],True),(v,list(z),list(h),label),None,'IBIS option/keyword units; original label comment')
        if ver in ['1.0','2.0']:scikit_parse('TS-SKRF'+str(idx),p,ar)
    for form in ['Upper','Lower']:
        x=np.array([[.1+.03j,.42-.3j,-.1+.09j],[.42-.3j,-.12+.12j,.26-.08j],[-.1+.09j,.26-.08j,-.07-.04j]])
        p=emit('tri_'+form+'.ts',[2],[x],'2.1',matrix=form)
        record('TS-'+form,x,matrix(p)[3][0],2e-12,'symmetric, non-Hermitian matrix known a priori')
    for ident,body in {'nan':'1 nan 0','inf':'1 inf 0','truncated':'1 .2','duplicate':'1 .2 0\n1 .1 0','descending':'2 .1 0\n1 .2 0','negativefreq':'-1 .1 0','no_option':'1 .2 0','unsupported-Y':'1 .1 0','missing_end':'','overframe':'','legacy_record_shift':'1 .2\n0 2 .3 0','empty_mixed':'','legacy_bracket':'1 .1 0\n[End]','multi_R_not_last':'','two_units':'1 .1 0'}.items():
        txt='# Hz S RI R 50\n'+body+'\n';suffix='.s1p'
        if ident=='no_option':txt=body
        if ident=='unsupported-Y':txt=txt.replace(' S ',' Y ')
        if ident=='missing_end':txt='[Version] 2.1\n# Hz S RI\n[Number of Ports] 1\n[Number of Frequencies] 1\n[Network Data]\n1 .1 0\n'
        if ident=='overframe':suffix='.s100000p';txt='# Hz S RI\n1 .1 0\n'
        if ident=='empty_mixed':txt='[Version] 2.1\n# Hz S RI\n[Number of Ports] 1\n[Number of Frequencies] 1\n[Mixed-Mode Order]\n[Network Data]\n1 .1 0\n[End]\n'
        if ident=='multi_R_not_last':suffix='.s2p';txt='# R 50 75 Hz S RI\n1 0 0 1 0 1 0 0 0\n'
        if ident=='two_units':txt=txt.replace('# Hz','# GHz Hz')
        p=mkdirfile('invalid_'+ident+suffix,txt)
        ans=cmd('matrix',p);record('TS-REJECT-'+ident,'REJECT','REJECT' if ans.startswith('ERROR') else 'ACCEPT',None,'IBIS 2.1 normative syntax; S-only input policy for Y',ans.splitlines()[0])
def an(file,metric,v=(0,-1,1,-1),g=(2,-1,3,-1),rev=0,term=0,lim=-10,extra=()):
    out=cmd('analyze',file,rev,metric,*v,*g,term,lim,*extra)
    if out.startswith('ERROR'):return out,None,None
    rows=out.splitlines();a=rows[0].split()
    tr=np.array([complex(float(x.split()[2]),float(x.split()[3])) for x in rows if x.startswith('TR ')])
    plot=np.array([[float(k) for k in x.split()[1:]] for x in rows if x.startswith('P ')])
    return a,tr,plot
def mixed_tests():
    global area,curr
    area='Port Mapping'
    rng=np.random.default_rng(20261129)
    s=(rng.normal(size=(8,8))+1j*rng.normal(size=(8,8)))/30
    b=np.kron(np.eye(4),np.array([[1,-1],[1,1]])/np.sqrt(2))
    mixed=b@s@b.T
    orders=' '.join(f'{kind}{i+1},{i+2}' for i in range(0,8,2) for kind in ['D','C'])
    single=emit('se8.ts',[1,2],[s,s]);mm=emit('mixed8.ts',[1,2],[mixed,mixed],'2.1',extra=f'[Mixed-Mode Order] {orders}\n')
    curr=mm.name
    back=matrix(mm)[3][0]
    record('MM-ALL-ENTRIES',s,back,2e-12,'Mᵀ Smm M; all physical Sij independently assigned')
    for kind,(row,col) in {'Sdd':(2,0),'Sdc':(2,1),'Scd':(3,0),'Scc':(3,1)}.items():
        # Sij returned by physical-basis API projected back onto the indicated mode.
        record('MM-'+kind,mixed[row,col],(b@back@b.T)[row,col],2e-12,'M Sse Mᵀ; verifies importer, not a GUI mixed-mode metric')
    for differential in [False,True]:
        v=(0,1,2,3) if differential else (0,-1,2,-1)
        g=(4,5,6,7) if differential else (4,-1,6,-1)
        source=b@s@b.T if differential else s
        for rev in [0,1]:
            for metric in range(4):
                curr=single.name
                a,tr,_=an(single,metric,v,g,rev)
                r=2*rev if metric in [0,2] else 2*(1-rev)
                c=(4 if metric>=2 else 0)+2*rev
                record(f'MAP-{int(differential)}-{rev}-{metric}',source[r,c],tr[0],2e-12,'M S Mᵀ or unit selector; stimulus column, response row')
    v=(0,1,3,2)
    a,tr,_=an(single,1,v)
    record('MAP-POLARITY',-mixed[2,0],tr[0],2e-12,'opposite differential endpoint reversed')
    unequal=emit('uneq.ts',[1,2],[s,s],ref=[50,60]+[50]*6)
    a,*_=an(unequal,1,(0,1,2,3));record('MAP-UNSUPPORTED-Z','REJECT','REJECT' if isinstance(a,str) else 'ACCEPT',None,'unequal pair not supported')
    a,*_=an(unequal,0,(0,-1,1,-1));record('MAP-UNEQUAL-SE',50.,float(a[6]),0,'single-ended input retains individual reference')
    for ix,vs,gs in [('reuse',(0,1,2,3),(2,3,6,7)),('broken',(0,1,2,-1),(4,5,6,7))]:
        a,*_=an(single,2,vs,gs);curr=single.name;record('MAP-'+ix,'REJECT','REJECT' if isinstance(a,str) else 'ACCEPT',None,'one physical pin per mapped endpoint; complete P/N')
    for term,gamma in [(1,0),(3,1),(4,-1)]:
        # 2-port network with nonzero forward/reverse, load denominator.
        sp=np.array([[.1,.4],[.6,-.2]],complex);p=emit('loaded2.ts',[1,2],[sp,sp])
        a,tr,_=an(p,4,term=term)
        record('LOAD-'+str(term),sp[0,0]+sp[0,1]*sp[1,0]*gamma/(1-sp[1,1]*gamma),tr[0],2e-12,'two-port input reflection with opposite-port load')
def metric_tests():
    global area,curr
    area='RL / IL / NEXT / FEXT'
    for ident,metric,x,d,verdict in [('ideal-through',1,1.,-3,'OK'),('reflection',0,.1,-15,'OK'),('attenuation',1,.5,-5,'NG'),('tiny',0,1e-150,-200,'OK'),('isolated',2,0.,-20,'OK'),('zero-il',1,0.,-10,'NG'),('known-fext',3,.03,-40,'NG')]:
        s=np.full((4,4),complex(x));p=emit(ident+'.ts',[1,2],[s,s]);a,_,_=an(p,metric,v=(0,-1,1,-1),g=(2,-1,3,-1),lim=d)
        db=-math.inf if x==0 else 20*math.log10(x)
        record('BASIC-'+ident,db,float(a[2]),2e-12,'signed 20 log10 |S|')
        record('LIMIT-'+ident,verdict,a[1],None,'IL lower bound; RL/NEXT/FEXT upper bound')
    for metric,d,offset in [(0,-1,0),(1,-6,0),(1,-3,0),(0,-1,1e-8),(1,-6,-1e-8)]:
        p=mkdirfile(f'limit_{metric}_{d}_{offset}.s2p',f'# Hz S DB R 50\n1 '+' '.join([f'{d+offset:.12f} 0']*4)+'\n')
        a,_,_=an(p,metric,lim=d)
        record(f'DB-BOUND-{metric}-{d}-{offset}','OK' if offset==0 else 'NG',a[1],None,'inclusive exact decimal DB file versus same numeric limit',f'actual margin={a[4]} dB')
    def arr(v):return np.full((2,2),complex(v))
    p=emit('linear.ts',[10,30],[arr(.2),arr(.6)])
    a,_,plot=an(p,1,lim=-20,extra=(15,25))
    record('INTERP-CROP',[20*math.log10(.3),20*math.log10(.5)],plot[:,1],2e-12,'affine complex data at cropped endpoints')
    a,_,plot=an(p,1,lim=-20,extra=(10,30,10,-20,20,-7,30,-20))
    record('LIMIT-KINK','NG',a[1],None,'at f=20, H=.4; -7.9588 dB < -7 dB')
    a,*_=an(p,1,lim=-20,extra=(5,30));record('LIMIT-COVERAGE','N/A',a[1],None,'requested positive start before coverage')
    q=emit('candidate.ts',[15,25],[arr(.6),arr(1.)]);curr=p.name+' + '+q.name
    for metric,sign in [(0,-1),(1,1)]:
        vals=np.array([[float(y) for y in r.split()[1:]] for r in cmd('compare',p,q,metric).splitlines()])
        record('REVISION-'+str(metric),[sign*20*math.log10(2)]*2,vals[:,2],2e-12,'20 log10(|candidate|/|baseline|) with improvement direction by metric')
def tdr_tests():
    global area
    area='TDR'
    n=256;df=1e7
    f=df*np.arange(n//2+1);dt=1/(n*df)
    for ident,taps,beta in [('matched',[],0),('step',[(0,.2)],0),('open',[(0,1.)],0),('short',[(0,-1.)],0),('delay',[(14,.3)],0),('lossy-line',[(14,.2*.7**2)],0),('two-reflections',[(8,.24),(36,-.09)],0),('kaiser',[(14,.4),(22,-.1)],6)]:
        h=np.zeros(n); 
        for i,x in taps:h[i]=x
        # S(f) from travelling-wave roundtrip propagation delay of impulse taps.
        spec=sum((r*np.exp(-1j*2*np.pi*f*i*dt) for i,r in taps),np.zeros(f.shape,complex))
        p=emit('tdr_'+ident+'.s1p',f,spec[:,None,None],version='1.0')
        out=cmd('tdr',p,beta,40e-9)
        data=np.array([[float(x) for x in line.split()[1:]] for line in out.splitlines() if line.startswith('T ')])
        idx=np.arange(len(data));expected_times=idx*dt
        if not len(data):raise ValueError(out)
        if beta==0:
            rho=sum((r*((idx>i)+.5*(idx==i)) for i,r in taps),np.zeros(idx.shape))
        else:
            wf=i0(beta*np.sqrt(1-(f/f[-1])**2))/i0(beta)
            step=cumulative_trapezoid(np.fft.fftshift(np.fft.irfft(spec*wf,n=n)),initial=0)
            rho=step[n//2:n//2+len(data)]
        z=np.divide(50*(1+rho),1-rho,out=np.full(len(rho),np.nan),where=abs(1-rho)>1e-8)
        record('TDR-TIME-'+ident,expected_times,data[:,0],1e-20,'dt=1/(2Fmax)')
        record('TDR-RHO-'+ident,rho,data[:,1],2e-12,'analytic delayed steps; Kaiser test uses SciPy/NumPy discretized transformed step')
        record('TDR-Z-'+ident,z,data[:,2],2e-9,'50(1+rho)/(1-rho); ideal open singular -> nonfinite')
    # Fast-decaying impulse from a passive low-pass RC reflection; highly nonuniform f-grid forces fine integration.
    f=np.r_[np.linspace(0,1e6,101),np.geomspace(1.01e6,1e9,100)]
    fc=1e5
    h=.75/(1+1j*f/fc)
    p=emit('tdr_nonuniform.s1p',f,h[:,None,None],version='1.0');out=cmd('tdr',p,0,4e-9)
    rows=np.array([[float(x) for x in line.split()[1:]] for line in out.splitlines() if line.startswith('T ')])
    if len(rows):
        ans=[]
        for t in rows[:,0]:
            def integrand(v):
                if v==0:return (.75*2*np.pi*t + h[1].imag/f[1])/np.pi
                re=np.interp(v,f,h.real);im=np.interp(v,f,h.imag)
                return (re*np.sin(2*np.pi*v*t)+im*np.cos(2*np.pi*v*t))/(np.pi*v)
            integral=sum(quad(integrand,a,b,epsabs=1e-12)[0] for a,b in zip(f[:-1],f[1:]))
            ans.append(h[0].real/2+integral)
        record('TDR-NONUNIFORM-INTEGRAL',ans,rows[:,1],2e-5,'SciPy QUADPACK over original piecewise linear spectrum',out.splitlines()[1])
    else:record('TDR-NONUNIFORM-INTEGRAL','sampled direct transform',out.splitlines()[0],None,'independent finite-band step',out.splitlines()[1])
    for ident,fs in [('missing-DC',np.arange(1,130)*df),('large-gap',np.arange(120,249)*df)]:
        p=emit('tdr_'+ident+'.s1p',fs,np.zeros((len(fs),1,1)),version='1.0')
        o=cmd('tdr',p,0,20e-9).splitlines()
        record('TDR-'+ident,'LIMITED' if ident=='missing-DC' else 'UNSUITABLE',o[0].split()[1],None,'DC extrapolation and stated 10% coverage policy')
if __name__=='__main__':
    parse_tests();mixed_tests();metric_tests();tdr_tests()
    with (here/'tests.csv').open('w',newline='') as f:
        writer=csv.DictWriter(f,records[0].keys());writer.writeheader();writer.writerows(records)
    (here/'runlog.jsonl').write_text(''.join(json.dumps(x)+'\n' for x in logs))
    from collections import Counter
    print('NumPy',np.__version__,'scikit-rf',getattr(skrf,'__version__','unavailable'))
    print(Counter((v['area'],v['verdict']) for v in records))
    for row in records:
        if row['verdict']!='PASS':print(row)
