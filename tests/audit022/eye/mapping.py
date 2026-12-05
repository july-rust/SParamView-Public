import csv
from pathlib import Path
import sys
import tempfile
import subprocess
import numpy as np
out=Path(sys.argv[2] if len(sys.argv)>2 else Path(__file__).parent)
s=np.zeros((4,4)); s[1,0]=.9; s[0,1]=.75; s[3,2]=.4; s[2,3]=.25
row=' '.join(str(a)+' 0' for a in s.flat)
fixture=out/'distinct-nets.s4p'
fixture.write_text('# Hz S RI R 50\n'+''.join(f'{f} {row}\n' for f in (0,1000,2000,3000,4e9)))
with tempfile.TemporaryDirectory() as cache:
    raw=subprocess.check_output([sys.argv[1],str(fixture),cache],text=True)
(out/'mapping.log').write_text(raw)
lines=raw.splitlines()
rows=[["EYE-map-duplicate-name","Eye Diagram","two identical channel names","explicit duplicate-name rejection","unique non-empty"," ".join(lines[0].split()[1:]),int("unique non-empty" not in lines[0]),"exact","PASS" if "unique non-empty" in lines[0] else "FAIL","python3 mapping.py MAPPING_PROBE"]]
for line,gain in zip(lines[1:],(.9,.75,.4,.25),strict=True):
    channel,rev,param,*numbers=line.split()
    for name,obs,expected in zip(['height','minV','maxV'],map(float,numbers),np.array([.4,-.2,.2])*gain):
        err=abs(obs-expected)
        rows.append([f'EYE-map-{channel}-{rev}-{name}','Eye Diagram',f'{channel} reverse={rev} {param}',
                     'incident NRZ voltage multiplied by explicit Sij',expected,obs,err,1e-9,'PASS' if err<=1e-9 else 'FAIL',
                     'python3 mapping.py MAPPING_PROBE'])
with (out/'mapping-results.csv').open('w',newline='') as g:
    w=csv.writer(g);w.writerow('Test ID,Area,Input,Reference formula,Expected,Actual,Error,Criterion,Verdict,Reproduction'.split(','));w.writerows(rows)
