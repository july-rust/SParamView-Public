"""Compare identical synthetic Eye/ICN harnesses in separate processes.
Wall time and peak RSS from GNU time; no platform-wide speed claim.
"""
import csv,math,pathlib,statistics,subprocess,sys,tempfile,time
base,head,out=map(pathlib.Path,sys.argv[1:])
rows=[]
for kind,settings in [('eye',[(2048,5),(8192,5),(32768,5),(65536,5)]),
                      ('icn',[(2,1,5),(1677,8,5),(12000,8,5),(65536,8,3)])]:
    for args in settings:
        for repeat in range(3):
            order=[('baseline',base),('candidate',head)]
            if repeat%2:order.reverse()
            for variant,folder in order:
                with tempfile.TemporaryDirectory() as d:
                    rss=pathlib.Path(d)/'rss'
                    start=time.perf_counter()
                    p=subprocess.run(['/usr/bin/time','-f','%M','-o',str(rss),
                        str((folder/('perf-'+kind)).resolve()),*map(str,args)],
                        text=True,capture_output=True,timeout=180,check=True)
                    ms=(time.perf_counter()-start)*1000
                    value=float(p.stdout.split()[0])
                    assert math.isfinite(value) and value>=0
                    if kind=='eye':
                        assert abs(value-.32)<1e-10,(kind,value)
                    elif variant=='candidate':
                        paths=args[1]
                        expected=.038540107673562055*math.sqrt(sum(1/(1+.1*p)**2 for p in range(paths)))
                        assert abs(value-expected)<1e-10,(kind,args,value,expected)
                    rows.append(dict(kind=kind,settings=' '.join(map(str,args)),variant=variant,
                        repetition=repeat,elapsed_ms=round(ms,4),peak_rss_kib=int(rss.read_text()),result_v=value))
out.mkdir(parents=True,exist_ok=True)
with (out/'advanced-performance.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
for key in sorted({(r['kind'],r['settings']) for r in rows}):
    a,b=[statistics.median(r['elapsed_ms'] for r in rows if (r['kind'],r['settings'])==key and r['variant']==v) for v in ('baseline','candidate')]
    print(key,'baseline ms',a,'candidate ms',b,'ratio',b/a)
