"""Same Linux runner, fixed source bytes, separate caches; no timing claims before execution."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

baseline, candidate = (Path(x).resolve() for x in sys.argv[1:3])
output = Path(sys.argv[3])
rows = []

def invoke(exe, args, label, case, variant, source, cache, repetition):
    with tempfile.TemporaryDirectory() as tmp:
        rss = Path(tmp) / 'rss.txt'
        start = time.perf_counter()
        result = subprocess.run(['/usr/bin/time','-f','%M','-o',str(rss),str(exe),*map(str,args)],
                                text=True,capture_output=True,check=True,timeout=180)
        elapsed = (time.perf_counter()-start)*1000
        fields = dict(line.split('=',1) for line in result.stdout.splitlines() if '=' in line)
        rows.append(dict(case=case,variant=variant,operation=label,repetition=repetition,
                         elapsed_ms=round(elapsed,3),peak_rss_kib=int(rss.read_text().strip()),
                         source_bytes=source.stat().st_size,
                         cache_bytes=sum(p.stat().st_size for p in cache.glob('*.sicache')),
                         trace_1_ms=fields.get('1_trace_read_ms',''),
                         trace_32_ms=fields.get('32_trace_read_ms',''),
                         trace_64_ms=fields.get('64_trace_read_ms','')))
        return fields

with tempfile.TemporaryDirectory(prefix='021-paired-') as tmp:
    root=Path(tmp)
    for case,ports,points in [('small',4,1000),('medium',16,4000),('large',36,12000)]:
        src=root/f'{case}.s{ports}p'
        samples=' .125 0'*(ports*ports)
        with src.open('w',encoding='ascii',newline='\n') as f:
            f.write('# Hz S RI R 50\n')
            for k in range(1,points+1):
                f.write(str(k*1000000)+samples+'\n')
        with src.open('rb') as f:
            sha=hashlib.file_digest(f,'sha256').hexdigest()
        for repetition in range(2):
            order=[('baseline',baseline),('candidate',candidate)]
            if repetition: order.reverse()
            for variant,exe in order:
                cache=root/f'{case}-{variant}-{repetition}'
                fields=invoke(exe,['inspect',src,cache],'import',case,variant,src,cache,repetition)
                assert fields['sha256']==sha and fields['cache_reused']=='0'
                fields=invoke(exe,['inspect',src,cache],'reopen',case,variant,src,cache,repetition)
                assert fields['sha256']==sha and fields['cache_reused']=='1'
                fields=invoke(exe,['benchmark',src,cache],'trace-read',case,variant,src,cache,repetition)
                assert all(float(fields[f'{n}_trace_read_ms'])>=0 for n in (1,32,64))
                for p in cache.glob('*.sicache'): p.unlink()
        src.unlink()
output.parent.mkdir(parents=True,exist_ok=True)
with output.open('w',newline='',encoding='utf-8') as f:
    writer=csv.DictWriter(f,fieldnames=rows[0].keys());writer.writeheader();writer.writerows(rows)
print(output.read_text())
