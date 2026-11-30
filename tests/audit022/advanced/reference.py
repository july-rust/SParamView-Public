"""Run against unchanged C++ tag. Rebuild fixture inputs each time. See criteria.md."""
import csv
import json
import os
import subprocess
from pathlib import Path
import numpy as np
from scipy.integrate import quad
from scipy.special import ndtri
from scipy.linalg import lstsq

work = Path(__file__).resolve().parent
exe = os.environ.get("ADVANCED_EXE", "/tmp/sparam-advanced-audit-driver")
rows, observations = [], {}
def send(name, lines):
    inp = "\n".join(lines)+"\n"
    p = subprocess.run([exe], input=inp, capture_output=True, text=True, check=True)
    parts = p.stdout.split()
    observations[name] = p.stdout.strip()
    if name in {"coarse", "ild_outlier", "icn_mixed"}:
        (work / (name+".fixture")).write_text(inp)
    if parts[0] == "REJECT":
        return p.stdout.strip()
    return np.array([float(v) for v in parts[1:]])

def record(id_, case, field, ref, actual, limit, units, formula):
    err = float(abs(actual-ref))
    rows.append([id_,case,field,format(ref,'.16g'),format(actual,'.16g'),format(err,'.7g'),format(limit,'.7g'),
                 units,"PASS" if err<=limit else "FAIL",formula,"python3 reference.py"])
def state(id_, case, got, expected):
    rows.append([id_,case,"response",expected,str(got),"0" if got==expected else "1","exact","","PASS" if got==expected else "FAIL","validation contract","python3 reference.py"])
def trace(f,h,zout=50):
    return [f"{len(f)} 50 {zout}"]+[f"{fi:.17g} {v.real:.17g} {v.imag:.17g}" for fi,v in zip(f,h)]
def ild(name,f,db,model=1,start=0,stop=12e9,auto=False,override=None,expect_err=False):
    h=(10**(-db/20))*np.exp(-2j*np.pi*f*23e-12) if override is None else override
    ans=send(name,[f"ILD {int(auto)}",f"{model} {start} {stop}"]+trace(f,h))
    if expect_err:
        state("ILD-"+name,name,"reject" if isinstance(ans,str) else "ok","reject")
        return
    lo=(10e6 if name=="auto_ac" else f[0]) if auto else start
    hi=f[-1] if auto else stop
    mask=(f>=lo)&(f<=hi)
    x=f[mask]; y=-20*np.log10(np.abs(h[mask]))
    u=x/x[-1]
    X=np.column_stack([np.ones_like(u), *([] if model==0 else [np.sqrt(u)]), u, *([u*u] if model==2 else [])])
    edges=np.r_[x[0],(x[1:]+x[:-1])/2,x[-1]]
    w=np.sqrt(np.diff(edges)/(x[-1]-x[0]))
    coefficients=lstsq(X*w[:,None],y*w,lapack_driver="gelsd")[0]
    residual=y-X@coefficients
    q,wq=np.polynomial.legendre.leggauss(2)
    local=(residual[:-1,None]*(1-q)/2+residual[1:,None]*(1+q)/2)**2
    rms=np.sqrt(np.sum((local@(wq/2))*np.diff(x))/(x[-1]-x[0]))
    for key,ref,act,tol,unit in [
        ("fmin",x[0],ans[0],max(1e-12,5e-12*x[0]),"Hz"),("fmax",x[-1],ans[1],max(1e-12,5e-12*x[-1]),"Hz"),
        ("RMS",rms,ans[3],1e-9,"dB"),("peak",np.max(np.abs(residual)),ans[4],1e-9,"dB"),
        ("max coefficient difference",0,np.max(np.abs(ans[5:5+len(coefficients)]-coefficients)),1e-8,"dB"),
        ("max residual difference",0,np.max(np.abs(ans[9:]-residual)),1e-9,"dB")]:
        record("ILD-"+name+"-"+key,name,key,ref,act,tol,unit,"LAPACK SVD weighted least squares, Gauss-Legendre residual RMS")
    if name=="auto_ac":
        record("ILD-auto_ac-pole",name,"RC pole",1e6,ans[2],5e-6,"Hz","analytic complex RC high pass")

fu=12e9*np.linspace(0,1,61)
fn=12e9*np.linspace(0,1,79)**2
for m in range(3):
    u=fn/fn[-1]
    db=1.25+3*u+(1.875*np.sqrt(u) if m else 0)+(2.125*u*u if m==2 else 0)
    ild(f"exact_model{m}",fn,db,m)
y=1.2+4.5*np.sqrt(fn/fn[-1])+0.31*np.sin(17*fn/fn[-1])
ild("nonuniform",fn,y)
y2=y.copy();y2[40]+=2.9
ild("ild_outlier",fn,y2)
ild("narrow_band",fn,y,start=2.712e9,stop=8.989e9)
ild("automatic",fn,y,auto=True)
f=np.geomspace(1.01e4,1.01e9,121); z=1j*f/1e6; h=.7*z/(1+z)
ild("auto_ac",f,np.zeros_like(f),auto=True,override=h)
ild("zero_magnitude",fu,fu*0,override=np.zeros_like(fu,dtype=complex),expect_err=True)
ild("outside",fn,y,start=13e9,stop=14e9,expect_err=True)
ild("too_few",fn,y,start=0,stop=fn[2],expect_err=True)
f=10e9+np.arange(35)
ild("conditioning",f,0*f,model=2,start=9e9,stop=11e9,expect_err=True)

def icn(name, f, paths, settings=(0,8e9,2e9,.8,30e-12,5e9),auto=False, mismatch=False, expect_err=False):
    lo,hi,R,v,tr,B=settings
    lines=[f"ICN {int(auto)}",f"{len(paths)} {lo} {hi} {R} {v} {tr} {B}"]
    for ident,end,transfer in paths:
        lines+=[f"{ident} {end}"]+trace(f,transfer(f),75 if mismatch else 50)
    ans=send(name,lines)
    if expect_err:
        state("ICN-"+name,name,"reject" if isinstance(ans,str) else "ok","reject")
        return
    if auto: lo,hi,R,v,tr,B=0,min(1e10,f[-1]),min(4.5e9,min(1e10,f[-1])/1.5),.4,30e-12,min(1e10,f[-1])
    lo=max(lo,f[0]);hi=min(hi,f[-1])
    normal_sigma=tr/(ndtri(.9)-ndtri(.1))
    def psd(f):
        pulse=(v/2)*np.sinc(f/R)
        return 2*pulse*pulse/R * np.exp(-(2*np.pi*f*normal_sigma)**2)/(1+(f/B)**2)
    def power(fun):
        return quad(lambda g: 1e9*float(abs(fun(g*1e9))**2*psd(g*1e9)),lo/1e9,hi/1e9,
                    epsabs=1e-16,epsrel=1e-12,limit=200)[0]
    var=np.array([power(fun) for _,_,fun in paths]); ends=np.array([end for _,end,_ in paths])
    if name=="coarse":
        bound=v/2*.1
        record("ICN-coarse-physical-bound",name,"upper bound exceedance",0,max(0,ans[5]-bound),1e-12,"V","passive flat channel; band RMS <= Vpp * |H| / 2")
        return
    for label,ref,act in [("NEXT RMS",np.sqrt(var[ends==0].sum()),ans[3]),("FEXT RMS",np.sqrt(var[ends==1].sum()),ans[4]),("total RMS",np.sqrt(var.sum()),ans[5])]:
        record("ICN-"+name+"-"+label,name,label,ref,act,(2e-8+2e-6*ref if ref else 0),"V","adaptive quadrature over continuous NRZ PSD")
    state("ICN-"+name+"-status",name,int(ans[2]),int(lo>0 or hi<settings[1] and not auto))
    if auto:
        for i,field,val in [(6,"Vpp",v),(7,"baud",R),(8,"rise",tr),(9,"RX BW",B)]:
            record("ICN-"+name+"-"+field,name,field,val,ans[i],max(1e-12,5e-12*abs(val)),"SI","Auto contract")
    if var.sum()>0:
        for i,a in enumerate(var):
            ref=100*a/var.sum()
            # Contribution uses two squared RMS ratios; propagate each 2e-6 relative RMS tolerance.
            record("ICN-"+name+"-share"+str(i),name,"power contribution",ref,ans[10+i],8e-4,"%","100 * path variance / sum of independent variances")
flat=lambda g:lambda f: g+np.zeros_like(f,dtype=complex)
slope=lambda f: .11*(1+.35j*(f/8e9))/(1+1j*f/2.3e9)
fu=np.linspace(0,8e9,4001);fn=8e9*np.linspace(0,1,4001)**1.4
one=[("A",0,flat(.1))]; both=[("A",0,flat(.1)),("B",1,slope),("C",1,flat(-.22))]
icn("flat",fu,one);icn("fext_only",fu,[("B",1,slope)])
icn("zero",fu,[("A",0,flat(0))]);icn("icn_mixed",fn,both)
icn("clip",fn,both,settings=(.42e9,6.712e9,2e9,.8,60e-12,2.85e9))
icn("auto",fn,both,auto=True)
icn("voltage",fu,one,settings=(0,8e9,2e9,.4,30e-12,5e9))
icn("missing_dc",fn[31:],one);icn("mismatch",fu,one,mismatch=True,expect_err=True)
icn("duplicate",fu,one+one,expect_err=True);icn("outside",fu,one,(9e9,10e9,2e9,.8,0,5e9),expect_err=True)
icn("coarse",np.array([0,8e9]),one)

for name,known,expected in [("known",True,3),("unknown",False,4)]:
    r=send(name,[f"COM {int(known)}"])
    state("COM-"+name,name,(int(r[0]),int(r[1])),(expected,0))

with (work/"results.csv").open("w",newline="") as fp:
    w=csv.writer(fp);w.writerow(["test_id","case","field","expected","actual","absolute_error","criterion","unit","verdict","reference","reproduction"]);w.writerows(rows)
(work/"raw_outputs.json").write_text(json.dumps(observations,indent=2))
print("Product calls:",len(observations),"assertions:",len(rows),"failures:",[r[0] for r in rows if r[8]=="FAIL"])
