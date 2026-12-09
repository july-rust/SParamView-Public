"""Independent two-net analytic oracle through production SParamView --validate-project."""
import argparse,csv,hashlib,json,math,os,pathlib,subprocess
import openpyxl
from PIL import Image
P=argparse.ArgumentParser()
P.add_argument('program',type=pathlib.Path); P.add_argument('evidence',type=pathlib.Path);P.add_argument('--locale',default='C')
a=P.parse_args();d=a.evidence.resolve();d.mkdir(parents=True,exist_ok=True)
src=d/'asymmetric.s4p'
network=[[.0625,.010,.125,.030],[.020,.125,.025,.25],[.25,.040,.1875,.050],[.015,.50,.035,.25]]
freq=[0,1e9,2e9,3e9,4e9,5e9,6e9,7e9,8e9]
with src.open('w') as f:
    f.write('# Hz S RI R 50\n')
    for hz in freq:
        for i,row in enumerate(network):
            f.write((str(hz)+' ' if i==0 else ' ')+' '.join(str(x)+' 0' for x in row)+'\n')
channels=[dict(name=name,id=name,group='LAB',nearP=i,farP=i+2,nearN=-1,farN=-1) for i,name in enumerate(['Alpha','Beta'])]
rev=dict(name='Lab',source=src.name,confirmed=True,channels=channels)
settings=dict(startHz=1e9,stopHz=8e9,quick=[0,1,2,3],limits=[dict(enabled=True,constant=x,points=[]) for x in [-12,-10,-30,-30]])
project=d/'lab.siproject'
project.write_text(json.dumps(dict(format='SIAnalyzerProject',schema=1,name='Analytic export audit',revisions=[rev],settings=settings,ui=dict(revision=0,selected=['Alpha','Beta'],directionMode=2,metric=0))))
env=dict(os.environ,LC_ALL=a.locale,QT_QPA_PLATFORM='offscreen')
out=d/'outputs'
with (d/'launch.log').open('w') as log: subprocess.run([str(a.program.resolve()),'--validate-project',str(project),str(out)],check=True,stdout=log,stderr=log,env=env,timeout=100)
record=json.loads((out/'Validation.json').read_text())
wb=openpyxl.load_workbook(out/'Analysis.xlsx',read_only=True,data_only=True)
rows=[]
def cmp(id,area,desc,exp,act,tol=0):
    ok=abs(exp-act)<=tol if isinstance(exp,float) else exp==act
    rows.append([id,area,desc,exp,act,tol,'PASS' if ok else 'FAIL'])
cmp('APP-G01','GUI','Distinct metric/channel/direction results requested',16,len(record['analysis']))
expected={}
for i,ch in enumerate(['Alpha','Beta']):
    for rev in [False,True]:
        near,far=(i+2,i) if rev else (i,i+2)
        ag=1-i+(2 if rev else 0)
        for metric,z,lim,tab in [('RL',network[near][near],-12,'Return_Loss'),('IL',network[far][near],-10,'Insertion_Loss'),('NEXT',network[near][ag],-30,'NEXT'),('FEXT',network[far][ag],-30,'FEXT')]:
            ix=i*8+int(rev)*4+['RL','IL','NEXT','FEXT'].index(metric)
            v=20*math.log10(z);result='OK' if (v>=lim if metric=='IL' else v<=lim) else 'NG'
            r,=[r for r in record['analysis'] if r['channel']==ch and r['metric']=={'RL':'Return Loss','IL':'Insertion Loss'}.get(metric,metric) and r['reverse']==rev]
            desc=f'{ch} {metric} {"reverse" if rev else "forward"}'
            cmp(f'APP-G02.{ix:02d}','GUI',desc+' model dB',v,r['worst'],2e-13)
            cmp(f'APP-G03.{ix:02d}','GUI',desc+' decision',result,r['status'])
            body=list(wb[tab].values)[1:];x,=[x for x in body if x[0]==ch and x[10]==r['direction']]
            cmp(f'APP-X09.{ix:02d}','Export',desc+' workbook dB',v,x[4],2e-13)
            cmp(f'APP-X10.{ix:02d}','Export',desc+' workbook unit/status',('dB',result),(x[22],x[9]))
cfg=list(wb['Configuration'].values)
h=hashlib.sha256(src.read_bytes()).hexdigest()
cmp('APP-X11','Export','Workbook SHA-256 vs hashlib',[h],[r[1] for r in cfg if r[0]=='Source SHA-256'])
rt=json.loads((out/'roundtrip.siproject').read_text())
cmp('APP-F08','File / Cache','Project reload verified by returned validator',True,record['project_roundtrip'])
cmp('APP-F09','File / Cache','Saved project SHA versus original bytes',h,rt['revisions'][0]['sourceSha256'])
cmp('APP-F10','File / Cache','Project relative path resolves input bytes',src,(out/rt['revisions'][0]['source']).resolve())
cmp('APP-F11','File / Cache','Stable channel identities/mapping saved and loaded',[(c['id'],c['nearP'],c['farP']) for c in channels],[(c['id'],c['nearP'],c['farP']) for c in rt['revisions'][0]['channels']])
for k,path in enumerate(sorted(out.glob('*.png'))):
    im=Image.open(path);im.load()
    cmp('APP-X12.'+str(k),'Export',path.name+' decodes with nonconstant image',True,im.width>100 and im.height>100 and any(lo<hi for lo,hi in im.convert('RGB').getextrema()))
for path in sorted(out.glob('*.csv')):
    metric,dir=path.stem.split('_')
    metric={'Return Loss':'RL','Insertion Loss':'IL'}.get(metric,metric)
    reverse=dir=='reverse'
    i=0
    near,far=(2,0) if reverse else (0,2)
    ag=1+(2 if reverse else 0)
    z={'IL':network[far][near],'RL':network[near][near],'NEXT':network[near][ag],'FEXT':network[far][ag]}[metric]
    with path.open(encoding='utf-8-sig',newline='') as f:
        records=list(csv.DictReader(f))
    cmp('APP-X13.'+path.stem,'Export','Raw frequency bound/order '+path.name,freq[1:],[float(r['Frequency_Hz']) for r in records])
    cmp('APP-X14.'+path.stem,'Export','Raw real values '+path.name,[z]*8,[float(r['Real']) for r in records])
with (d/'gui-results.csv').open('w',newline='') as f:
    wr=csv.writer(f);wr.writerow(['test_id','area','test','expected','actual','tolerance','verdict']);wr.writerows(rows)
for row in rows: print(row[0],row[-1],row[2],row[4])
