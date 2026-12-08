"""Independent, bounded malloc_history replay. No native or owner claim."""
import hashlib, io, json, re, sys, zipfile
from pathlib import Path
HEADER = re.compile(r'^(ALLOC|FREE)\s+(0x[0-9a-f]+)-(0x[0-9a-f]+) \[size=(\d+)\]:\s*(.*)$')

def parse(raw, address):
    lines = raw.splitlines()
    if not lines or lines[0].strip() != 'malloc_history Report Version:  2.0':
        raise ValueError('header')
    events = []
    for line in lines[1:]:
        if not line.strip() or line.strip() == '----':
            continue
        m = HEADER.fullmatch(line)
        if not m:
            raise ValueError('unparsed event')
        kind, start, end, size, stack = m.groups()
        size = int(size)
        if int(start, 16) != address or int(end, 16)-address+1 != size or size <= 0:
            raise ValueError('range')
        events.append((kind, size, stack.strip()))
    return events

def target(event, allocated=None):
    kind, size, stack = event
    if kind != 'ALLOC' or size != 40 or (allocated is not None and allocated != 48):
        return 'NO'
    frames = stack.split(' | ')
    qt = [f for f in frames if '(org.qt-project.QtWidgets)' in f]
    if all(any(s in f for f in qt) for s in ('QHash', 'QRenderRule', 'QStyleSheetStyle::renderRule')):
        return 'TARGET' if allocated == 48 else 'PATH_ONLY'
    # A missing symbol cannot disprove the path.
    return 'UNKNOWN' if not qt or any(re.search(r'\)\s*(?:0x[0-9a-f]+|\?\?\?|<unknown>)\s*$',f) for f in frames) else 'NO_OBSERVED_MATCH'

def replay(events, complete=True):
    """Return current ordinal and last allocation; only local to a history prefix."""
    if not complete:
        return None, None, 'UNKNOWN'
    live = None
    ordinal = 0
    for event in events:
        kind, size, _ = event
        if kind == 'ALLOC' and live is None:
            ordinal += 1
            live = event
        elif kind == 'FREE' and live is not None and size == live[1]:
            live = None
        else:
            return None, None, 'UNKNOWN'
    return ordinal, live, 'LIVE' if live else 'ABSENT'

def transition(key1, key2, a, b, complete=True):
    if key1 != key2 or not complete or b[:len(a)] != a:
        return 'UNKNOWN'
    i, live1, s1 = replay(a)
    j, live2, s2 = replay(b)
    if 'UNKNOWN' in (s1,s2): return 'UNKNOWN'
    if live1 and live2: return 'RETAINED' if i == j else 'REUSED'
    if live1: return 'FREED'
    return 'NEW' if live2 else 'ABSENT'

def verify(z):
    names=z.namelist(); manifest=json.loads(z.read('manifest.json'))
    if len(set(names)) != len(names) or z.testzip() or set(names)-{'manifest.json'} != set(manifest):
        raise ValueError('archive coverage')
    if any(hashlib.sha256(z.read(n)).hexdigest()!=h for n,h in manifest.items()): raise ValueError('member hash')
    return len(manifest)

def analyze(path):
    digest=hashlib.sha256(Path(path).read_bytes()).hexdigest()
    rows=[]
    with zipfile.ZipFile(path) as z:
        count=verify(z)
        nested=next(n for n in z.namelist() if n.startswith('generation-control/') and n.endswith('.zip'))
        with zipfile.ZipFile(io.BytesIO(z.read(nested))) as nz: nested_count=verify(nz)
        for n in sorted(z.namelist()):
            if '/history/' not in n or not n.endswith('.stdout.txt') or n.startswith('generation-control/'): continue
            mode, _, file=n.split('/')
            phase, addr=file.removesuffix('.stdout.txt').rsplit('-',1)
            address=int(addr,16)
            pid=json.loads(z.read(mode+'/identity.json'))['pid']
            receipt=json.loads(z.read(f'{mode}/{phase}.json'))
            info=(receipt.get('discovery',{}) | receipt.get('histories',{}))[str(address)]
            events=parse(z.read(n).decode(), address)
            ranges={int(x.split(',')[1],16):int(x.split(',')[2]) for x in z.read(f'{mode}/{phase}.ranges').decode().splitlines() if x.startswith('R,')}
            allocated=ranges.get(address)
            good=info['status']=='CAPTURED' and not z.read(n.replace('.stdout.','.stderr.')).strip()
            ordinal,live,status=replay(events,good)
            if (status=='LIVE') != (allocated is not None) or (live and (allocated is None or live[1]>allocated)): status='UNKNOWN'
            paths=sum(target(e)=='PATH_ONLY' for e in events)
            # Historical occurrences are per query; never count repeated queries as unique generations.
            rows.append(dict(key=(digest,pid,address),mode=mode,phase=phase,address=hex(address),pid=pid,requested=live[1] if live else None,allocated=allocated,ordinal=ordinal,status=status,paths=paths,current=target(live,allocated) if live and status=='LIVE' else status,events=events))
    return digest,count,nested_count,rows

if __name__=='__main__':
    for path in sys.argv[1:]:
        digest,count,nested,rows=analyze(path)
        print(digest,count,nested,len(rows),sum(len(r['events']) for r in rows),sum(r['paths'] for r in rows))
        for mode in sorted({r['mode'] for r in rows}):
            cohort=[r for r in rows if r['mode']==mode]
            print(mode,'histories',len(cohort),'paths',sum(r['paths'] for r in cohort),'current',[(r['phase'],r['address'],r['ordinal']) for r in cohort if r['current']=='TARGET'],'unknown',sum(r['status']=='UNKNOWN' for r in cohort))
        groups={}
        for r in rows: groups.setdefault(r['key'],[]).append(r)
        for rs in groups.values():
            rs.sort(key=lambda r:int(r['phase'].split('-')[1]))
            if rs[0]['current']=='TARGET': print('P1 target',rs[0]['key'][1:],[(r['phase'],r['current']) for r in rs], [transition(a['key'],b['key'],a['events'],b['events'],a['status']!='UNKNOWN' and b['status']!='UNKNOWN') for a,b in zip(rs,rs[1:])])
