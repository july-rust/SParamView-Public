"""Replay original 019 five cache workloads, paired against v1.4.4 on Linux.

Usage: python benchmark_original_cache.py BASE_CLI CANDIDATE_CLI OUTPUT_CSV
Both executables must come from the same runner/toolchain Release builds.
"""
import csv
import hashlib
import math
import os
from pathlib import Path
import statistics
import sys
import tempfile
import time

CASES = ((2, 1001), (2, 20001), (8, 1001), (36, 501), (64, 1001))
FIELDS = ('ports', 'points', 'trial', 'variant', 'operation', 'source_sha256',
          'source_bytes', 'cache_bytes', 'elapsed_ms', 'user_s', 'system_s',
          'cpu_percent', 'peak_rss_kib', 'trace_1_ms', 'trace_32_ms',
          'trace_64_ms', 'trace_sha256', 'exit')


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def run(exe, args, log):
    # wait4 reports per-process peak RSS, unlike cumulative RUSAGE_CHILDREN.
    with log.open('wb') as f:
        fd = f.fileno()
        start = time.perf_counter()
        pid = os.posix_spawn(str(exe), [str(exe), *map(str, args)], os.environ,
                             file_actions=[(os.POSIX_SPAWN_DUP2, fd, 1),
                                           (os.POSIX_SPAWN_DUP2, fd, 2)])
        _, status, usage = os.wait4(pid, 0)
        dt = time.perf_counter() - start
    rc = os.waitstatus_to_exitcode(status)
    text = log.read_text(errors='replace')
    if rc or not math.isfinite(dt) or dt <= 0:
        raise RuntimeError(f'CLI failed: {exe} {args}: {rc}: {text}')
    values = dict(line.split('=', 1) for line in text.splitlines() if '=' in line)
    return values, dict(elapsed_ms=round(dt*1000, 6), user_s=usage.ru_utime,
                        system_s=usage.ru_stime,
                        cpu_percent=round((usage.ru_utime+usage.ru_stime)*100/dt, 3),
                        peak_rss_kib=usage.ru_maxrss, exit=rc)


def verify_trace(path, points):
    with path.open(newline='') as f:
        rows = csv.reader(f)
        if next(rows) != ['Frequency_Hz', 'Real', 'Imaginary']:
            raise ValueError('Unexpected trace CSV schema')
        count = 0
        for count, row in enumerate(rows, 1):
            if len(row) != 3 or tuple(map(float, row)) != ((count-1)*1000000, .8, 0.):
                raise ValueError(f'Trace differs from analytical fixture at row {count}')
        if count != points:
            raise ValueError(f'Wrong trace count: {count} vs {points}')
    return digest(path)


def benchmark(base, head, output):
    if output.exists():
        raise ValueError('Use a new benchmark output CSV')
    output.parent.mkdir(parents=True, exist_ok=True)
    rows = []
    with tempfile.TemporaryDirectory(prefix='022-original-cache-') as tmp:
        root = Path(tmp)
        for ports, points in CASES:
            source = root / f'original-{ports}-{points}.s{ports}p'
            # Same synthetic input definition as the original 019 oracle.
            row = ' '.join('0.8 0' if (j^1)==i else ('0.02 0' if i==j else '0 0')
                           for i in range(ports) for j in range(ports))
            with source.open('w', encoding='ascii', newline='\n') as f:
                f.write('# Hz S RI R 50\n')
                for k in range(points):
                    f.write(f'{1000000*k} {row}\n')
            sha, size = digest(source), source.stat().st_size
            for trial in range(1, 4):
                order = [('baseline', base), ('candidate', head)]
                if trial % 2 == 0:
                    order.reverse()
                traces = {}
                for variant, exe in order:
                    cache = root / f'{ports}-{points}-{trial}-{variant}'
                    cache.mkdir()
                    block = []
                    for op in ('cold', 'warm', 'traces'):
                        args = ['benchmark' if op == 'traces' else 'inspect', source, cache]
                        fields, timing = run(exe, args, root/'log')
                        item = dict(ports=ports, points=points, trial=trial,
                                    variant=variant, operation=op, source_sha256=sha,
                                    source_bytes=size,
                                    cache_bytes=sum(p.stat().st_size for p in cache.rglob('*') if p.is_file()),
                                    **timing)
                        if item['cache_bytes'] <= 0:
                            raise ValueError('Cache not produced')
                        if op != 'traces':
                            expected = {'sha256': sha, 'ports': str(ports), 'points': str(points),
                                        'cache_reused': '0' if op == 'cold' else '1'}
                            if any(fields.get(k) != v for k, v in expected.items()):
                                raise ValueError(f'Import/cache identity mismatch: {fields} vs {expected}')
                        else:
                            for n in (1, 32, 64):
                                ms = float(fields[f'{n}_trace_read_ms'])
                                if not math.isfinite(ms) or ms < 0:
                                    raise ValueError('Invalid trace timing')
                                item[f'trace_{n}_ms'] = ms
                        block.append(item)
                    target = root / f'{variant}.csv'
                    run(exe, ['trace', source, 2, 1, target, cache], root/'log')
                    traces[variant] = verify_trace(target, points)
                    target.unlink()
                    if digest(source) != sha:
                        raise ValueError('Source changed')
                    for item in block:
                        item['trace_sha256'] = traces[variant]
                    rows.extend(block)
                    import shutil
                    shutil.rmtree(cache)
                if traces['baseline'] != traces['candidate']:
                    raise ValueError('Trace CSV byte mismatch between baseline and candidate')
            source.unlink()
    if len(rows) != 90 or len({(r['ports'],r['points'],r['trial'],r['variant'],r['operation']) for r in rows}) != 90:
        raise ValueError('Missing original paired workload rows')
    # Publish the table only after all cases and identity controls pass.
    with output.open('x', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        writer.writeheader()
        writer.writerows(rows)
    for ports, points in CASES:
        for op in ('cold', 'warm', 'traces'):
            a, b = [statistics.median(r['elapsed_ms'] for r in rows
                    if (r['ports'],r['points'],r['operation'],r['variant']) == (ports,points,op,v))
                    for v in ('baseline','candidate')]
            print(f'{ports}p {points} points {op}: baseline {a:.3f} ms candidate {b:.3f} ms ratio {b/a:.4f}')
    print('PASS: 90 paired rows, 30 analytical trace checks and 15 byte-identical pairs')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    benchmark(*(Path(x).resolve() for x in sys.argv[1:]))
