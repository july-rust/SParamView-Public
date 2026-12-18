"""Ordinary-launch qualification for extracted native Windows user ZIPs.

No test-only application flags, no SDK plugin paths, no user-data deletion.
This checks native HWND visibility and responsiveness, not a physical display.
"""
import ctypes
import ctypes.wintypes as wintypes
import json
from pathlib import Path
import subprocess
import time


def qualify(exe, env, evidence, version, trials):
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def api(name, args, result):
        fn = getattr(user32, name)
        fn.argtypes, fn.restype = args, result
        return fn

    enum = api("EnumWindows", [callback, wintypes.LPARAM], wintypes.BOOL)
    pid_of = api("GetWindowThreadProcessId", [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)], wintypes.DWORD)
    title_of = api("GetWindowTextW", [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int], ctypes.c_int)
    visible = api("IsWindowVisible", [wintypes.HWND], wintypes.BOOL)
    iconic = api("IsIconic", [wintypes.HWND], wintypes.BOOL)
    rect_of = api("GetWindowRect", [wintypes.HWND, ctypes.POINTER(wintypes.RECT)], wintypes.BOOL)
    monitor = api("MonitorFromWindow", [wintypes.HWND, wintypes.DWORD], wintypes.HANDLE)
    ping = api("SendMessageTimeoutW", [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM,
                                      wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t)], wintypes.LPARAM)
    post = api("PostMessageW", [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM], wintypes.BOOL)

    def find(pid):
        matches = []
        @callback
        def visit(hwnd, _):
            owner = wintypes.DWORD()
            pid_of(hwnd, ctypes.byref(owner))
            if owner.value == pid and visible(hwnd) and not iconic(hwnd):
                title = ctypes.create_unicode_buffer(512)
                title_of(hwnd, title, len(title))
                rect = wintypes.RECT()
                if (title.value.startswith("SParamView") and version in title.value
                        and rect_of(hwnd, ctypes.byref(rect))
                        and rect.right > rect.left and rect.bottom > rect.top and monitor(hwnd, 0)):
                    result = ctypes.c_size_t()
                    # WM_NULL with SMTO_ABORTIFHUNG: verify the GUI message loop responds.
                    if ping(hwnd, 0, 0, 0, 2, 1000, ctypes.byref(result)):
                        matches.append((hwnd, title.value))
            return True
        enum(visit, 0)
        return matches[0] if matches else None

    rows = []
    evidence = Path(evidence)
    for trial in range(1, trials+1):
        start = time.monotonic()
        row = dict(trial=trial, visible_responsive=False, exit=None)
        rows.append(row)
        with (evidence/f"interactive-startup-{trial}.log").open("wb") as log:
            proc = subprocess.Popen([str(exe)], cwd=exe.parent, env=env, stdout=log, stderr=subprocess.STDOUT)
            try:
                deadline = start + 30
                match = None
                while time.monotonic() < deadline and proc.poll() is None:
                    match = find(proc.pid)
                    if match:
                        break
                    time.sleep(.1)
                if not match:
                    raise RuntimeError("Ordinary launch did not expose a responsive native main window")
                hwnd, title = match
                row.update(visible_responsive=True, title=title, startup_ms=round((time.monotonic()-start)*1000))
                closing = time.monotonic()
                if not post(hwnd, 0x10, 0, 0):  # WM_CLOSE: normal application close path
                    raise RuntimeError("Cannot request normal window close")
                row["exit"] = proc.wait(timeout=30)
                row["shutdown_ms"] = round((time.monotonic()-closing)*1000)
                if row["exit"] != 0:
                    raise RuntimeError("Ordinary launch did not close normally")
            finally:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait(timeout=10)
                (evidence/"interactive-startup.json").write_text(json.dumps(rows, indent=2)+"\n", encoding="utf-8")
    return rows
