"""021 external CLI oracle: independent hashlib, CSV and fault fixtures."""
import csv
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

cli = Path(sys.argv[1]).resolve()

def run(*args, ok=True):
    result = subprocess.run([str(cli), *map(str,args)], capture_output=True,
                            text=True, timeout=40)
    if (result.returncode == 0) != ok:
        raise AssertionError((args, result.returncode, result.stdout, result.stderr))
    return result.stdout

def info(source, cache):
    return dict(line.split('=',1) for line in run('inspect',source,cache).splitlines()
                if '=' in line)

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def value(source, cache, output, row):
    run('trace',source,1,1,output,cache)
    with output.open(newline='',encoding='utf-8-sig') as f:
        return float(list(csv.DictReader(f))[row]['Real'])

def change(file, offset, data):
    with file.open('r+b') as stream:
        stream.seek(offset)
        stream.write(data)

with tempfile.TemporaryDirectory(prefix='sparamview-021-') as d:
    root=Path(d); src=root/'source.s1p'; cache=root/'cache'; out=root/'trace.csv'
    src.write_bytes(b'# Hz S RI R 50\n'+b''.join(
        f'{i:06d} .25 0\n'.encode() for i in range(1,50001)))
    original=src.read_bytes()
    old=src.stat()
    first=info(src,cache)
    assert first['sha256']==hashlib.sha256(original).hexdigest()
    assert first['cache_reused']=='0'
    assert info(src,cache)['cache_reused']=='1'
    assert value(src,cache,out,10000)==.25
    index=original.index(b'010001 .25')+8
    assert 65536<index<len(original)//2 and index<len(original)-65536
    changed=original[:index]+b'75'+original[index+2:]
    assert len(changed)==len(original)
    src.write_bytes(changed)
    os.utime(src,ns=(old.st_atime_ns,old.st_mtime_ns))
    assert src.stat().st_size==old.st_size and src.stat().st_mtime_ns==old.st_mtime_ns
    newer=info(src,cache)
    assert newer['sha256']==hashlib.sha256(changed).hexdigest()
    assert newer['cache_reused']=='0'
    assert value(src,cache,out,10000)==.75
    print(json.dumps({'case':'APP-03','before':first['sha256'],'after':newer['sha256'],'value':.75}))
    file,=cache.glob('*.sicache')
    for name,offset,payload in [
        ('finite sample',512+64*8,struct.pack('<d',.125)),
        ('header',0,b'X'),
        ('metadata',file.stat().st_size-1,b'\xff'),
    ]:
        before=digest(file)
        change(file,offset,payload)
        assert digest(file)!=before
        rebuilt=info(src,cache)
        assert rebuilt['cache_reused']=='0' and rebuilt['sha256']==digest(src)
        assert value(src,cache,out,0)==.25
        print(json.dumps({'case':'APP-04 '+name,'rebuilt':True,'value':.25}))
    with file.open('r+b') as stream: stream.truncate(512)
    assert info(src,cache)['cache_reused']=='0'
    assert value(src,cache,out,0)==.25
    before=digest(out)
    change(file,512+64*8,struct.pack('<d',.125))
    src.unlink()
    run('trace',src,1,1,out,cache,ok=False)
    assert digest(out)==before
    src.write_bytes(b'# Hz S RI R 50\n1 nan 0\n')
    run('trace',src,1,1,out,cache,ok=False)
    assert digest(out)==before
    print(json.dumps({'case':'fail closed','previous_output_sha256':before}))
print('PASS 021 independent CLI oracle')
