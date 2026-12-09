"""Independent full-matrix RI/50-ohm parser for two physical S36P, only aggregate outputs travel."""
import argparse,hashlib,json,re,pathlib,subprocess,tempfile,csv
import numpy as np
p=argparse.ArgumentParser()
p.add_argument('probe');p.add_argument('directory',type=pathlib.Path);p.add_argument('out',type=pathlib.Path)
args=p.parse_args();out=args.out
ids={}; checks=[]
for src in sorted(args.directory.rglob('*.S36P')):
 name='B' if 'FMC' in src.name else 'A'
 with tempfile.TemporaryDirectory() as tmp:
  trace=pathlib.Path(tmp)/'trace'
  log=subprocess.check_output([args.probe,str(src),str(pathlib.Path(tmp)/'cache'),str(trace)],text=True)
  (out/(name+'.log')).write_text(log)
  actual=np.loadtxt(trace)
 with src.open('rb') as f:
  hints=[];opt=None
  for line in f:
   if line.startswith(b'!"Diff_Channel'):hints.append(tuple(map(int,re.findall(rb'"(-?\d+)"',line)[-4:])))
   if line.startswith(b'#'):opt=line.upper().split();break
  assert opt==[b'#',b'MHZ',b'S',b'RI',b'R',b'50']
  arr=np.fromstring(f.read().decode('ascii'),sep=' ').reshape(-1,2593)
 f=arr[:,0]*1e6; z=arr[:,1:].copy().view(np.complex128).reshape(-1,36,36)
 assert np.all(np.isfinite(z)) and np.all(np.diff(f)>0)
 sv=np.linalg.svd(z,compute_uv=False); excess=sv[:,0]>1+1e-6
 rr={'sha256':hashlib.file_digest(src.open('rb'),'sha256').hexdigest(),'input_bytes':src.stat().st_size,'points':len(f),'min_Hz':float(f[0]),'max_Hz':float(f[-1]),'step_range_Hz':[float(np.diff(f).min()),float(np.diff(f).max())],'channels':len(hints),'reference_ohm':50,'sigma_max':float(sv[:,0].max()),'sigma_min':float(sv[:,-1].min()),'sigma_gt_1_plus_1ppm':int(excess.sum()),'max_cond':float(np.max(sv[:,0]/sv[:,-1])),'max_reciprocity_residual':float(np.max(np.abs(z-z.transpose(0,2,1))))}
 rows=[]
 def record(k,exp,act,err,tol):
  checks.append([f'PHYS-{name}-{k}',name,k,exp,act,err,tol,'PASS' if err<=tol else 'FAIL'])
 record('hash',rr['sha256'],log.splitlines()[0].split()[1],int(rr['sha256']!=log.splitlines()[0].split()[1]),0)
 got={tuple(map(int,x)) for x in np.unique(actual[:,:4],axis=0)};record('mapping',len(hints),len(got),len(set(hints)^got),0)
 for idx,hint in enumerate(hints):
  for rev in range(2):
   a,b,c,d=hint if not rev else (*hint[2:],*hint[:2])
   h=(z[:,c,a]-z[:,c,b]-z[:,d,a]+z[:,d,b])/2
   subset=actual[np.all(actual[:,:5]==(*hint,rev),axis=1)]
   dif=float(np.max(np.abs(h-subset[:,6:].copy().view(complex).ravel())))
   record(f'{idx+1}-{rev}-freq','Hz','max discrepancy',float(np.max(np.abs(f-subset[:,5]))),1e-5)
   record(f'{idx+1}-{rev}-Sdd','full complex Sdd','max discrepancy',dif,2e-12)
   if not rev:
    band=(f>=1e9)&(f<=5e9)
    tg=-np.gradient(np.unwrap(np.angle(h)),f)/(2*np.pi)
    fu=np.linspace(0,f[-1],2049); hu=np.interp(fu,f,h.real)+1j*np.interp(fu,f,h.imag)
    impulse=np.fft.irfft(hu); half=len(impulse)//2
    rows.append(dict(channel=idx+1,first_dB=float(20*np.log10(abs(h[0]))),at10GHz_dB=float(20*np.log10(abs(np.interp(10e9,f,h)))),median_delay_ps_1to5GHz=float(np.median(tg[band])*1e12),wrapped_negative_energy_fraction=float(np.sum(impulse[half:]**2)/np.sum(impulse**2))))
 rr['channels_forward']=rows;ids[name]=rr
(out/'physical-summary.json').write_text(json.dumps(ids,indent=2))
with (out/'numerics.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['test_id','input','metric','expected','actual','error','criterion','verdict']);w.writerows(checks)
