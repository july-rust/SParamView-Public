"""Read-only paired native GUI performance comparison on synthetic fixtures."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
import zipfile

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / 'scripts'))
from publish_release import verify_windows_candidate
from qt_release_runtime import verify_zip

BASE_COMMIT = '7c67adf4dd8e124ae27b109a91ba4338c111be7f'
HARNESS_BLOB = 'bc5dc0b8be44a09f94f78ff069b395be9d106542'
TRUE_FIELDS = ('benchmark_font_registered', 'catalog_lookup_parity', 'settings_validation',
               'latest_range_retained', 'y_range_retained', 'selection_preserved',
               'selected_overlay_bounded', 'statistics_unchanged', 'trackpad_fractional_zoom',
               'overlay_cap_order_preserved', 'large_result_table_presentation_preserved',
               'column_width_invalidation_preserved')


def sha(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def finite(value):
    if type(value) not in (float, int) or not math.isfinite(value) or value < 0:
        raise ValueError('Invalid benchmark measurement: ' + repr(value))
    return value


def validate(r, qpa):
    if (r.get('qt_platform') != qpa or any(r.get(k) is not True for k in TRUE_FIELDS)
            or r.get('disabled_during_zoom') is not False or r.get('cursor_graph_renders') != 0):
        raise ValueError('Native GUI behavior, font or platform mismatch')
    expected = {'fixture_ports': 4, 'fixture_frequency_points': 8193,
                'fixture_revisions': 32, 'large_result_table_rows': 1000}
    if any(r.get(k) != v for k, v in expected.items()) or r['results'] <= 0 or r['overlays'] <= 0:
        raise ValueError('Wrong GUI workload')
    if len(r['zoom_ms']) != 3 or r['large_result_table_locales'] != ['ko', 'ja', 'en']:
        raise ValueError('Incomplete native zoom or language test')
    metrics = {k: finite(r[k]) for k in ('analysis_ms', 'cache_open_ms', 'window_construct_and_show_ms',
                 'cursor_30_moves_ms', 'heartbeat_max_gap_ms')}
    metrics['zoom_median_ms'] = statistics.median(map(finite, r['zoom_ms']))
    for field, count in (('result_table_refresh', 10), ('cursor_move_and_paint', 30),
                         ('large_result_table_refresh', 9), ('changed_result_table_refresh', 2)):
        values = r[field]
        if values['samples'] != count:
            raise ValueError('Wrong native timing sample count: ' + field)
        for k in ('median_ms', 'p95_ms', 'max_ms'):
            metrics[field+'_'+k] = finite(values[k])
        if not values['median_ms'] <= values['p95_ms'] <= values['max_ms']:
            raise ValueError('Inconsistent timing quantiles')
    inputs = r['independent_cache_inputs']
    if [(x['ports'], x['points']) for x in inputs] != [(2,8193),(4,8193),(12,1025),(36,1025)]:
        raise ValueError('Wrong synthetic cache workloads')
    for x in inputs:
        for key in ('empty_cache_open_ms', 'reused_cache_open_ms'):
            metrics[f"{x['ports']}p_{x['points']}_{key}"] = finite(x[key])
    return metrics


def run_windows_measured(command, work, env, log, timeout):
    """Capture Windows OS-reported peak working set, not Python RSS.

    Sample the child process's high-water counter while alive. A final
    post-exit query is attempted but is not assumed to be supported.
    A sampled high-water value may miss allocations after the last sample.
    """
    import ctypes
    import ctypes.wintypes as wintypes

    class Counters(ctypes.Structure):
        _fields_ = [('cb', wintypes.DWORD), ('PageFaultCount', wintypes.DWORD),
                    *[(name, ctypes.c_size_t) for name in
                      ('PeakWorkingSetSize', 'WorkingSetSize', 'QuotaPeakPagedPoolUsage',
                       'QuotaPagedPoolUsage', 'QuotaPeakNonPagedPoolUsage',
                       'QuotaNonPagedPoolUsage', 'PagefileUsage', 'PeakPagefileUsage')]]

    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    psapi = ctypes.WinDLL('psapi', use_last_error=True)
    kernel.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
    kernel.OpenProcess.restype = wintypes.HANDLE
    kernel.CloseHandle.argtypes = (wintypes.HANDLE,)
    kernel.CloseHandle.restype = wintypes.BOOL
    psapi.GetProcessMemoryInfo.argtypes = (wintypes.HANDLE, ctypes.POINTER(Counters), wintypes.DWORD)
    psapi.GetProcessMemoryInfo.restype = wintypes.BOOL

    handle = None
    peak = samples = 0
    final_query = False
    deadline = time.monotonic() + timeout
    with subprocess.Popen(command, cwd=work, env=env, stdout=log,
                          stderr=subprocess.STDOUT) as proc:
        try:
            handle = kernel.OpenProcess(0x1000, False, proc.pid)  # PROCESS_QUERY_LIMITED_INFORMATION
            if not handle:
                raise ctypes.WinError(ctypes.get_last_error())

            def sample(required):
                nonlocal peak, samples
                pmc = Counters()
                pmc.cb = ctypes.sizeof(pmc)
                if not psapi.GetProcessMemoryInfo(handle, ctypes.byref(pmc), pmc.cb):
                    if required:
                        raise ctypes.WinError(ctypes.get_last_error())
                    return False
                if not pmc.PeakWorkingSetSize:
                    if required:
                        raise ValueError('Empty Windows peak working set')
                    return False
                peak = max(peak, int(pmc.PeakWorkingSetSize))
                samples += 1
                return True

            while proc.poll() is None:
                if not sample(False) and proc.poll() is None:
                    # Fail closed rather than silently skip an unavailable counter.
                    sample(True)
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise subprocess.TimeoutExpired(command, timeout)
                try:
                    proc.wait(timeout=min(0.02, remaining))
                except subprocess.TimeoutExpired:
                    # The bounded polling interval expired; continue sampling the child.
                    continue
            final_query = sample(False)
            if not samples or peak <= 0:
                raise ValueError('No valid Windows child-process memory samples')
            return proc.returncode, dict(
                observed_peak_working_set_bytes=peak, successful_queries=samples,
                post_exit_query_succeeded=final_query, target_pid=proc.pid,
                counter='PROCESS_MEMORY_COUNTERS.PeakWorkingSetSize',
                scope='observed OS high-water counter for the benchmark child only; '
                      'not exact lifetime maximum if final query unavailable')
        finally:
            if handle:
                kernel.CloseHandle(handle)
            if proc.poll() is None:
                proc.kill()
                proc.wait()


def run_native(exe, bundle, output, qpa):
    # SDK search paths must not contaminate comparison of portable packages.
    env = {k:v for k,v in os.environ.items() if not k.upper().startswith(('QT_', 'QML', 'SPARAMVIEW_', 'DYLD_'))}
    env['QT_QPA_PLATFORM'] = qpa
    output.mkdir(parents=True)
    with tempfile.TemporaryDirectory(prefix='022-nav-profile-') as temp:
        work = Path(temp)
        for key, name in (('HOME','home'),('LOCALAPPDATA','local'),('APPDATA','roaming'),('USERPROFILE','profile'),('XDG_CONFIG_HOME','config'),('XDG_CACHE_HOME','cache')):
            p = work/name
            p.mkdir()
            env[key] = str(p)
        if qpa == 'windows':
            sysroot = Path(os.environ['SystemRoot'])
            env['PATH'] = os.pathsep.join(map(str,(bundle, exe.parent, sysroot/'System32',sysroot)))
            env['QT_PLUGIN_PATH'] = str(bundle)
        else:
            env['PATH'] = '/usr/bin:/bin:/usr/sbin:/sbin'
        command = [str(exe), str(output)]
        if qpa == 'cocoa':
            command = ['/usr/bin/time', '-l', *command]
        start = time.perf_counter()
        memory = None
        with (output/'process.log').open('wb') as log:
            if qpa == 'windows':
                code, memory = run_windows_measured(command, work, env, log, 240)
            else:
                code = subprocess.run(command, cwd=work, env=env, stdout=log,
                                      stderr=subprocess.STDOUT, timeout=240).returncode
        wall = (time.perf_counter()-start)*1000
    if code:
        raise RuntimeError(f'Native benchmark exited {code}: {output}')
    raw = json.loads((output/'benchmark.json').read_text(encoding='utf-8-sig'))
    metrics = validate(raw, qpa)
    metrics['process_wall_ms'] = finite(wall)
    if qpa == 'windows':
        if memory is None:
            raise ValueError('Windows memory evidence missing')
        metrics['observed_peak_working_set_bytes'] = finite(memory['observed_peak_working_set_bytes'])
        (output/'process-memory.json').write_text(json.dumps(memory, indent=2)+'\n', encoding='utf-8')
    if qpa == 'cocoa':
        match = re.search(r'^\s*(\d+)\s+maximum resident set size\s*$', (output/'process.log').read_text(errors='replace'),re.M)
        if not match:
            raise ValueError('macOS time -l peak RSS not available')
        metrics['peak_rss_bytes'] = int(match[1])
    identity = {'input_sha256': sha(output/'input.s4p'), 'results':raw['results'], 'overlays':raw['overlays'],
                'cache_fixture_bytes':[x['source_bytes'] for x in raw['independent_cache_inputs']]}
    return metrics, identity


def compare(base, head, base_root, head_root, out, qpa, provenance):
    if out.exists():
        raise ValueError('Use a new native performance evidence directory')
    for name in ('NanumGothic-Regular.ttf', 'NotoSansJP-Variable.ttf'):
        b,h = (p.parent/'fonts'/name for p in (base,head))
        if sha(b) != sha(h):
            raise ValueError('Font bytes differ: '+name)
    out.mkdir(parents=True)
    results = []
    identity = None
    for trial in range(1,4):
        order = [('baseline',base,base_root),('candidate',head,head_root)]
        if trial % 2 == 0:
            order.reverse()
        for variant,exe,root in order:
            metrics, now = run_native(exe,root,out/f'{variant}-{trial}',qpa)
            if identity is None:
                identity = now
            if identity != now:
                raise ValueError('Fixture bytes or result/overlay counts differ')
            results.extend(dict(trial=trial,variant=variant,metric=k,value=v) for k,v in sorted(metrics.items()))
    with (out/'measurements.csv').open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=('trial','variant','metric','value'))
        writer.writeheader();writer.writerows(results)
    comparisons={}
    for key in sorted({r['metric'] for r in results}):
        a,b=[statistics.median(r['value'] for r in results if r['metric']==key and r['variant']==v)
             for v in ('baseline','candidate')]
        comparisons[key]={'baseline_median':a,'candidate_median':b,'ratio':b/a if a else None}
    receipt=dict(status='PASS',scope='three paired trials of identical synthetic native GUI workload; descriptive timing, no SLA or private-file qualification',
                 baseline_commit=BASE_COMMIT,candidate_commit=os.environ.get('GITHUB_SHA'),machine=platform.machine(),qpa=qpa,
                 benchmark_harness_blob=HARNESS_BLOB,identity=identity,provenance=provenance,comparisons=comparisons)
    (out/'comparison.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(receipt,indent=2))


def safe_extract(archive, dest):
    with zipfile.ZipFile(archive) as z:
        seen=set()
        for info in z.infolist():
            name=info.filename
            path=dest/name
            if (not name or '\\' in name or ':' in name or not path.resolve().is_relative_to(dest.resolve())
                    or name.casefold() in seen or (info.external_attr >> 16) & 0o170000 == 0o120000):
                raise ValueError('Unsafe ZIP member: '+name)
            seen.add(name.casefold())
        z.extractall(dest)


def controlled_bundle(baseline, candidate, dest):
    """Use the released benchmark executable with the candidate runtime.

    Never modify either extracted original package. This controls runtime
    bytes, not the compiler or headers used to build the old executable.
    The hybrid is a disposable test fixture, never a release asset.
    """
    relative = Path('tests/si_navigation_tests.exe')
    old_exe = baseline / relative
    new_exe = candidate / relative
    if not old_exe.is_file() or not new_exe.is_file() or dest.exists():
        raise ValueError('Invalid controlled comparison input')
    for name in ('NanumGothic-Regular.ttf', 'NotoSansJP-Variable.ttf'):
        if sha(old_exe.parent/'fonts'/name) != sha(new_exe.parent/'fonts'/name):
            raise ValueError('Font bytes differ: '+name)
    # SParamView's benchmark links application components statically.
    # Reject unexpected application DLLs in either package rather than
    # accidentally replacing a baseline application dependency.
    def dlls(root):
        paths = sorted(root.rglob('*.dll'))
        if not paths or any(p.name.lower().startswith(('si_', 'sparamview')) for p in paths):
            raise ValueError('Unexpected application DLL or empty runtime')
        return {p.relative_to(root).as_posix(): sha(p) for p in paths}
    old_dlls, new_dlls = dlls(baseline), dlls(candidate)
    shutil.copytree(candidate, dest)
    shutil.copy2(old_exe, dest / relative)
    if dlls(dest) != new_dlls or dlls(baseline) != old_dlls or sha(dest / relative) != sha(old_exe):
        raise ValueError('Controlled runtime or baseline executable changed')
    return dict(baseline_executable_sha256=sha(old_exe), candidate_executable_sha256=sha(new_exe),
                baseline_original_dll_hashes=old_dlls, common_runtime_dll_hashes=new_dlls,
                comparison='released baseline benchmark executable with identical candidate DLLs/fonts versus candidate benchmark; compiler and headers can differ; disposable hybrid only')


def windows(candidate, version, arch, out):
    if os.name != 'nt' or platform.machine().lower() not in {'x64':('amd64','x86_64'),'ARM64':('arm64','aarch64')}[arch]:
        raise ValueError('Native Windows architecture required')
    _, qa=verify_windows_candidate(candidate,version,os.environ['GITHUB_SHA'],arch)
    name=f'SParamView_Windows_{arch}_QA_v1.4.4.zip'
    baseline=json.loads((REPO/'docs/qualification/022_predecessor_releases.json').read_text())
    entry=next(x for x in baseline['releases'] if x['tag']=='v1.4.4')
    expected=next(a for a in entry['assets'] if a['name']==name)
    with tempfile.TemporaryDirectory(prefix='022-native-paired-') as temp:
        root=Path(temp)
        subprocess.run(['gh','release','download','v1.4.4','--repo','july-rust/SParamView-Public','--pattern',name,'--dir',temp],check=True,timeout=240)
        old=root/name
        if old.stat().st_size!=expected['size'] or 'sha256:'+sha(old)!=expected['digest']:
            raise ValueError('Official predecessor QA bytes differ')
        b,h=root/'baseline',root/'candidate'
        safe_extract(old,b);safe_extract(qa,h)
        deps={}
        for path in ('Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll','platforms/qwindows.dll'):
            deps[path]={'baseline':sha(b/path),'candidate':sha(h/path)}
        package_identity = dict(baseline_qa_sha256=sha(old), candidate_qa_sha256=sha(qa), qt_module_hashes=deps)
        if all(row['baseline'] == row['candidate'] for row in deps.values()):
            compare(b/'tests/si_navigation_tests.exe',h/'tests/si_navigation_tests.exe',b,h,out,'windows',
                    dict(**package_identity, comparison='actual released QA versus candidate QA; compiler/CRT build versions can differ'))
        else:
            # Different Qt is expected only for a verified patched package.
            # Preserve same-runtime control and separately measure packages
            # as shipped; never treat the latter as a same-Qt comparison.
            verify_zip(qa, 'windows-'+arch.lower(), os.environ['GITHUB_SHA'], os.environ['GITHUB_RUN_ID'])
            controlled = root/'controlled-baseline'
            control_identity = controlled_bundle(b, h, controlled)
            compare(controlled/'tests/si_navigation_tests.exe', h/'tests/si_navigation_tests.exe',
                    controlled, h, out, 'windows', dict(**package_identity, **control_identity))
            compare(b/'tests/si_navigation_tests.exe', h/'tests/si_navigation_tests.exe', b, h,
                    out/'as-shipped', 'windows', dict(**package_identity,
                        comparison='actual predecessor and patched candidate packages; Qt, CRT and compiler can differ; descriptive whole-package timings, not isolated application effect'))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest='mode',required=True)
    w=sub.add_parser('windows');w.add_argument('candidate',type=Path);w.add_argument('version');w.add_argument('arch',choices=('x64','ARM64'));w.add_argument('out',type=Path)
    m=sub.add_parser('mac');m.add_argument('base',type=Path);m.add_argument('head',type=Path);m.add_argument('out',type=Path)
    a=p.parse_args()
    if subprocess.check_output(['git','hash-object',str(REPO/'tests/navigation_tests.cpp')],text=True).strip()!=HARNESS_BLOB:
        raise ValueError('Native comparison harness differs from v1.4.4')
    if a.mode=='windows':
        windows(a.candidate.resolve(),a.version,a.arch,a.out.resolve())
    else:
        if sys.platform!='darwin' or platform.machine()!='arm64':
            raise ValueError('Native Apple Silicon required')
        compare(a.base.resolve(),a.head.resolve(),None,None,a.out.resolve(),'cocoa',
                dict(baseline_executable_sha256=sha(a.base),candidate_executable_sha256=sha(a.head),
                     comparison='same-runner Release source builds using same Qt kit'))


if __name__=='__main__':
    main()
