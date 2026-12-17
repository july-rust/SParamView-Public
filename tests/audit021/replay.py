"""Targeted replay of 019 original application/probe.py and network DB-BOUND cases.
All files are synthetic and disposable. The two C++ drivers are the original
019 audit probes; results are compared independently with the original criteria.
"""
import csv
import hashlib
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

app, net, output = (Path(x).resolve() for x in sys.argv[1:4])
rows=[]
def stamp(i, area, description, expected, actual, tol=0):
    verdict='PASS' if ((abs(expected-actual)<=tol) if isinstance(expected,float) else expected==actual) else 'FAIL'
    rows.append([i,area,description,str(expected),str(actual),tol,verdict])
def run(m, *args, check=True):
    obj=subprocess.run([str(app),m,str(d),*map(str,args)],text=True,capture_output=True,check=check,timeout=30)
    return obj.stdout.strip() if check else (obj.returncode,obj.stderr.strip())
def fresh(short=False):
    with source.open('w') as f:
        f.write('# Hz S RI R 50\n')
        for k in range(2 if short else 28000): f.write(f'{k+1:05d} 0.250 0\n')
def status(verify=False,index=0):
    reuse,h,s,f,path=run('cache','verify' if verify else 'quick',index).split('\t')
    return int(reuse),h,float(s),float(f),d/'cache'/path

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp); source=d/'network.s1p'
    fresh()
    reused,h,s,freq,cache=status()
    stamp('APP-F01','File / Cache','New import SHA-256 equals hashlib',hashlib.sha256(source.read_bytes()).hexdigest(),h)
    stamp('APP-F02','File / Cache','Identical source reuses its cache',1,status()[0])
    old=source.stat();raw=bytearray(source.read_bytes());i=6500
    offset=raw.index(f'{i+1:05d} 0.250'.encode())+6
    raw[offset:offset+5]=b'0.750'
    assert 65536<offset<len(raw)//2-10
    source.write_bytes(raw);os.utime(source,ns=(old.st_atime_ns,old.st_mtime_ns))
    stamp('APP-F03','File / Cache','Normal reimport resolves updated S sample after same-size same-timestamp midpoint-region edit',0.75,status(False,i)[2])
    stamp('APP-F04','File / Cache','Explicit fullVerify reimport after same edit',0.75,status(True,i)[2])
    cache.write_bytes(cache.read_bytes()[:74])
    stamp('APP-F05','File / Cache','Truncated cache rebuild',0,status()[0])
    with cache.open('r+b') as f:
        f.seek(32);tile=struct.unpack('<Q',f.read(8))[0]
        f.seek(512+tile*8);assert struct.unpack('<d',f.read(8))[0]==0.25
        f.seek(512+tile*8);f.write(struct.pack('<d',0.125))
    stamp('APP-F06','File / Cache','Full source verification returns correct cached sample despite silent finite cache corruption',0.25,status(True,0)[2])
    fresh(True)
    before_pin = source.read_bytes()
    stamp('APP-F07','File / Cache','Old and new snapshots retain original data after same source path replaced','0.25 0.75',run('pin'))
    if source.read_bytes() != before_pin:
        raise AssertionError('pin probe modified caller input')
    src=source.read_bytes();tmpfile=d/'trace.csv.tmp';sentinel=b'preexisting user work\n';tmpfile.write_bytes(sentinel)
    run('raw')
    stamp('APP-X01','Export','Export preserves unrelated preexisting sibling trace.csv.tmp',True,tmpfile.exists() and tmpfile.read_bytes()==sentinel)
    stamp('APP-X02','Export','Source Touchstone unchanged by raw export',src,source.read_bytes())
    with (d/'trace.csv').open(encoding='utf-8-sig',newline='') as f: data=list(csv.DictReader(f))
    stamp('APP-X03','Export','CSV frequency, RI, row order exact',[(1,0.25,-0.5),(2,0.125,0.125)],[(float(r['Frequency_Hz']),float(r['Real']),float(r['Imaginary'])) for r in data])
    for j,r in enumerate(data):
        x,y=[(.25,-.5),(.125,.125)][j]
        stamp(f'APP-X04.{j}','Export','CSV signed S dB',20*math.log10(math.hypot(x,y)),float(r['LogMagnitude_dB']),2e-13)
        stamp(f'APP-X05.{j}','Export','CSV phase in degrees',math.degrees(math.atan2(y,x)),float(r['Phase_deg']),2e-13)
    run('mapping')
    with (d/'mapping.csv').open(encoding='utf-8-sig',newline='') as f: mapping=list(csv.DictReader(f))
    stamp('APP-X06','Export','Mapping identifier text escaped','text:=LAB',mapping[0]['Channel'])
    old=(d/'mapping.csv').read_bytes()
    rc,msg=run('mapping-short',check=False)
    stamp('APP-X07','Export','OS short write reports failure',(10,'CSV write failed'),(rc,msg))
    stamp('APP-X08','Export','Mapping save preserves previous export on short write',old,(d/'mapping.csv').read_bytes())
    for metric,limit,offset in [(0,-1,0),(1,-6,0),(1,-3,0),(0,-1,1e-8),(1,-6,-1e-8)]:
        p=d/f'limit_{metric}_{limit}_{offset}.s2p'
        p.write_text('# Hz S DB R 50\n1 '+' '.join([f'{limit+offset:.12f} 0']*4)+'\n')
        out=subprocess.check_output([str(net),'analyze',str(p),str(d/'netcache'),
                                    '0',str(metric),'0','-1','1','-1','2','-1','3','-1','0',str(limit)],
                                    text=True,timeout=30)
        a=out.splitlines()[0].split()
        ident=f'DB-BOUND-{metric}-{limit}-{offset}'
        stamp(ident,'RL/IL','Original inclusive decimal DB case','OK' if offset==0 else 'NG',a[1])
        if offset==0:stamp(ident+'-MARGIN','RL/IL','Exact boundary margin',0.,float(a[4]))
with output.open('w',newline='') as f:
    writer=csv.writer(f);writer.writerow(['test_id','area','test','expected','actual','tolerance','verdict']);writer.writerows(rows)
for row in rows: print(row[0],row[-1],row[2],row[4])
if any(row[-1]!='PASS' for row in rows): raise SystemExit(1)
