"""Run isolated production-entry-point probes; fatal exits are never GUI PASSes."""
import argparse, hashlib, json, os, pathlib, platform, subprocess, time
p = argparse.ArgumentParser()
p.add_argument('probe', type=pathlib.Path)
p.add_argument('output', type=pathlib.Path)
p.add_argument('--platform', default='offscreen')
a = p.parse_args()
a.probe = a.probe.resolve(); a.output = a.output.resolve()
a.output.mkdir(parents=True, exist_ok=True)
results = []

def dismiss_windows_platform_error(child, folder):
    # Qt may show a Win32 MessageBox before QApplication exists. Match only
    # this child's known platform-plugin error; never interact with other apps.
    import ctypes
    import ctypes.wintypes as wintypes
    user = ctypes.windll.user32
    user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
    user.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    seen = []
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user.EnumWindows.argtypes = [callback_type, wintypes.LPARAM]
    user.EnumChildWindows.argtypes = [wintypes.HWND, callback_type, wintypes.LPARAM]
    @callback_type
    def visit(hwnd, _):
        pid = wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value != child.pid: return True
        texts = []
        @callback_type
        def collect(control, unused):
            text = ctypes.create_unicode_buffer(4096)
            user.GetWindowTextW(control, text, len(text))
            texts.append(text.value)
            return True
        user.EnumChildWindows(hwnd, collect, 0)
        if any('Qt platform plugin' in text for text in texts):
            user.GetDlgItem.restype = wintypes.HWND
            button = user.GetDlgItem(hwnd, 1)
            if button:
                seen.append(texts)
                user.SendMessageW(button, 0x00F5, 0, 0) # BM_CLICK, this dialog's IDOK
        return True
    deadline = time.monotonic() + 15
    while child.poll() is None and time.monotonic() < deadline:
        user.EnumWindows(visit, 0)
        time.sleep(.05)
    if seen:
        (folder/'native-platform-dialog.json').write_text(json.dumps(seen,indent=2))


def run(mode, *, native=False, reuse=None):
    folder = reuse or a.output / mode
    folder.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.update(SPARAMVIEW_QA_SCENARIO=mode, SPARAMVIEW_QA_ROOT=str(folder),
               QT_QPA_PLATFORM=a.platform if native else 'offscreen')
    env.pop('SPARAMVIEW_QA_CLICK', None)
    if native: env['SPARAMVIEW_QA_CLICK'] = '1'
    if mode == 'qt-init': env['QT_QPA_PLATFORM'] = 'sparamview-nonexistent-qa'
    command = [str(a.probe)] + (['QA-invalid-file'] if mode == 'file-open' else [])
    print("RUN", mode, "native=", native, flush=True)
    started = time.monotonic()
    timed_out = False
    with (folder / (mode + '.log')).open('wb') as log:
        # A service runner can have an attached console without a console HWND.
        # Give the invalid-platform child its own console, as required by Qt's
        # pre-QApplication fatal path; never change the shipping executable.
        flags = subprocess.CREATE_NEW_CONSOLE if os.name == 'nt' and mode == 'qt-init' else 0
        child = subprocess.Popen(command, env=env, stdout=log, stderr=subprocess.STDOUT,
                                 creationflags=flags)
        try:
            if mode == 'qt-init' and os.name == 'nt': dismiss_windows_platform_error(child, folder)
            if mode == 'hold':
                deadline = time.monotonic() + 20
                while not (folder / 'ready').exists() and child.poll() is None and time.monotonic() < deadline:
                    time.sleep(.05)
                if not (folder / 'ready').exists(): raise RuntimeError('No readiness handshake')
                child.kill()
            code = child.wait(timeout=30)
        except (subprocess.TimeoutExpired, RuntimeError):
            timed_out = True
            child.kill(); child.wait()
            code = child.returncode
    text = (folder / (mode + '.log')).read_text(errors='replace')
    qt_log = folder / 'qt-messages.log'
    if qt_log.exists(): text += qt_log.read_text(errors='replace')
    runtime_path = folder / 'runtime.json'
    runtime = json.loads(runtime_path.read_text()) if runtime_path.exists() else {}
    cache = pathlib.Path(runtime['cache']) / 'v3' if runtime else None
    remaining = sorted(str(x.relative_to(cache)) for x in cache.rglob('*')) if cache and cache.is_dir() else []
    if mode == 'normal': ok = code == 0 and not remaining
    elif mode == 'pre-app': ok = code == 1 and 'before GUI was available' in text
    elif mode == 'qt-init': ok = code != 0 and 'platform plugin' in text
    elif mode == 'fatal': ok = code != 0 and 'QA deliberate Qt fatal' in text and bool(remaining)
    elif mode == 'timer-unhandled': ok = code != 0 and 'QA deliberate unguarded timer exception' in text
    elif mode == 'hold': ok = code != 0 and bool(remaining)
    else: ok = code == 1 and 'SParamView startup failed:' in text and not remaining
    if mode == 'cache-block': ok = ok and cache.read_bytes() == b'QA SENTINEL'
    if native and mode not in ('normal',):
        dialog_path = folder / 'dialog.json'
        dialog = json.loads(dialog_path.read_text()) if dialog_path.exists() else {}
        ok = ok and dialog.get('valid', False) and runtime.get('platform') == a.platform
    ok = ok and not timed_out
    results.append(dict(case=mode, timed_out=timed_out, status='PASS' if ok else 'FAIL', exit=code,
                        command=command, platform=runtime.get('platform'), native=native,
                        elapsed=time.monotonic()-started, remaining=remaining,
                        expected=('nonzero fatal/kill; recover next launch' if mode in ('fatal','timer-unhandled','hold','qt-init')
                                  else 'exit 0 and cleanup' if mode == 'normal' else 'exit 1; guarded failure'),
                        log=str(folder / (mode+'.log'))))
    if cache and cache.is_file(): cache.unlink() # remove only the exact fixture checked above
    return folder

try:
    for case in ['pre-app','qt-init','initialization','bad-alloc','cache-block','file-open','normal']:
        run(case)
    for case in ['fatal','timer-unhandled','hold']:
        folder = run(case)
        run('normal', reuse=folder)
    if a.platform not in ('offscreen','minimal'):
        for case in ['initialization','bad-alloc','cache-block','file-open','normal']:
            run(case, native=True, reuse=a.output / ('native-'+case))
finally:
    manifest = dict(os=platform.platform(), machine=platform.machine(),
                    source_commit=os.environ.get('GITHUB_SHA','local-working-tree'),
                    executable=str(a.probe), sha256=hashlib.sha256(a.probe.read_bytes()).hexdigest(),
                    limits=['fault-injected bad_alloc, not actual OOM',
                            'timer-unhandled intentionally demonstrates unguarded callback abort',
                            'native Qt event injection, not physical desktop input'], results=results)
    (a.output/'results.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
for row in results: print(row['case'], row['native'], row['status'], row['exit'])
raise SystemExit(0 if results and all(r['status']=='PASS' for r in results) else 1)
