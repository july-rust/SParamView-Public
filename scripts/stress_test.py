"""Generate actual S-parameter ASCII bytes, import/cache-read, and record RSS."""

import argparse
import ctypes
import json
import math
import os
import pathlib
import platform
import subprocess
import sys
import tempfile
import time

import psutil


def _record_rss_failure(failure_reasons, exc, stage=None):
    """Count a failed RSS sample and retain its exception type and example."""
    name = type(exc).__name__
    entry = failure_reasons.setdefault(name, {"count": 0, "example": str(exc)})
    entry["count"] += 1
    if stage:
        entry.setdefault("stage", stage)


def _rss_sample_error(value):
    """Return a diagnostic for an invalid RSS byte count, or None."""
    if isinstance(value, bool) or not isinstance(value, int):
        return ValueError(f"RSS sample must be a positive integer byte count, got {type(value).__name__}")
    if value <= 0:
        return ValueError("RSS sample is zero" if value == 0 else "RSS sample is negative")
    return None


def _linux_exiting_child(stat, pid):
    # /proc/PID/stat fields 1, 4, 9 and 20. comm may contain spaces and ')'.
    # PF_EXITING is per task, so an exiting leader alone is insufficient.
    prefix, sep, tail = stat.rpartition(b") ")
    fields = tail.split()
    if (not sep or not prefix.startswith(f"{pid} (".encode()) or len(fields) < 18
            or not fields[6].isdigit()):
        return False
    return (fields[1] == str(os.getpid()).encode() and fields[17] == b"1"
            and bool(int(fields[6]) & 0x00000004))  # linux/sched.h PF_EXITING


# Darwin <sys/proc_info.h>, proc_bsdshortinfo. XNU proc_pidshortbsdinfo
# reports P_LEXIT independently of p_stat, which can still be SRUN.
_PROC_PIDT_SHORTBSDINFO = 13
_PROC_FLAG_INEXIT = 0x4


class _DarwinShortInfo(ctypes.Structure):
    _fields_ = [
        ("pid", ctypes.c_uint32), ("ppid", ctypes.c_uint32),
        ("pgid", ctypes.c_uint32), ("status", ctypes.c_uint32),
        ("comm", ctypes.c_char * 16), ("flags", ctypes.c_uint32),
        ("credentials_and_reserved", ctypes.c_uint32 * 7),
    ]


def _darwin_child_exiting(pid):
    """Take one snapshot before reap. A missing or short record proves nothing."""
    try:
        query = ctypes.CDLL("/usr/lib/libproc.dylib").proc_pidinfo
        query.argtypes = (ctypes.c_int, ctypes.c_int, ctypes.c_uint64,
                          ctypes.c_void_p, ctypes.c_int)
        query.restype = ctypes.c_int
        info = _DarwinShortInfo()
        size = ctypes.sizeof(info)
        # Nonzero arg includes unreaped zombies (XNU proc_pidinfo findzomb).
        count = query(pid, _PROC_PIDT_SHORTBSDINFO, 1, ctypes.byref(info), size)
    except (OSError, AttributeError):
        return False
    return (count == size and info.pid == pid and info.ppid == os.getpid()
            and bool(info.flags & _PROC_FLAG_INEXIT))


def _kernel_exit_witness(pid):
    """One immediate OS observation while the direct child is still unreaped."""
    if sys.platform.startswith("linux"):
        try:
            stat = pathlib.Path(f"/proc/{pid}/stat").read_bytes()
            if _linux_exiting_child(stat, pid):
                return "linux_pf_exiting"
        except (OSError, ValueError):
            return None  # Missing or unreadable procfs cannot prove exit.
    elif sys.platform == "darwin":
        try:
            os.getpgid(pid)
        except ProcessLookupError:
            # ESRCH is independent of psutil's task/memory lookup. The child
            # PID is reserved until this sampler (the sole waiter) reaps it.
            return "darwin_esrch"
        except OSError:
            return None  # Permission errors are not evidence of disappearance.
    return None


def _reap_witnessed_child(proc, deadline):
    """Only after terminal evidence, allow waitability to catch up."""
    limit = 0.25 if deadline is None else min(0.25, max(0, deadline - time.monotonic()))
    if limit <= 0:
        return False
    try:
        proc.wait(timeout=limit)
    except subprocess.TimeoutExpired:
        return proc.poll() is not None
    return proc.returncode is not None


def _missing_child_exit(proc, exc, deadline):
    if exc.pid != proc.pid:
        return None
    if proc.poll() is not None:
        return "no_such_process"
    witness = _kernel_exit_witness(proc.pid)
    if witness and _reap_witnessed_child(proc, deadline):
        return "no_such_process_" + witness
    return None


def _darwin_confirm_task_loss(process, pid, deadline):
    """After two empty snapshots, require both task loss and kernel ESRCH."""
    if process.pid != pid or (deadline is not None and time.monotonic() >= deadline):
        return None
    time.sleep(0)
    if deadline is not None and time.monotonic() >= deadline:
        return None
    try:
        process.memory_info()
    except psutil.NoSuchProcess as exc:
        if exc.pid == pid and _kernel_exit_witness(pid) == "darwin_esrch":
            return "darwin_double_empty_task_gone_esrch"
    except psutil.Error:
        return None
    return None  # Even another empty sample cannot prove exit.


def _darwin_disappeared_task(process, pid, deadline):
    """Check a running, identity-checked empty snapshot at the task boundary.

    Both 033_18 failures showed memory_info disappearance on the next
    scheduler turn. Do not poll/reap here or use a later return code as
    evidence. A second empty snapshot still requires independent exit proof.
    """
    if deadline is not None and time.monotonic() >= deadline:
        return None
    time.sleep(0)  # Same yield as the dense sampler, independent of its interval.
    if deadline is not None and time.monotonic() >= deadline:
        return None
    try:
        adjacent = process.memory_info()
    except psutil.NoSuchProcess as exc:
        if exc.pid == pid and _kernel_exit_witness(pid) == "darwin_esrch":
            return "darwin_task_gone_esrch"
        if exc.pid == pid and _darwin_child_exiting(pid):
            return "darwin_task_gone_inexit"
    except psutil.Error:
        return None  # The caller records the unresolved zero as a failure.
    else:
        # INEXIT can become visible during the existing scheduler yield.
        # Never retry a live or malformed sample, or infer exit from zeros.
        if (type(adjacent.rss) is int and adjacent.rss == 0
                and type(getattr(adjacent, "vms", None)) is int and adjacent.vms == 0):
            if _darwin_child_exiting(pid):
                return "darwin_empty_inexit"
            # The BSD record can become a zombie or disappear between the
            # two task reads. Check its status before confirming task loss.
            # The caller still requires a successful reap.
            if process.pid != pid or (deadline is not None and time.monotonic() >= deadline):
                return None
            try:
                status = process.status()
                if status == psutil.STATUS_ZOMBIE:
                    return "darwin_empty_zombie"
                if status == psutil.STATUS_RUNNING:
                    return _darwin_confirm_task_loss(process, pid, deadline)
            except psutil.NoSuchProcess as exc:
                if exc.pid == pid and _kernel_exit_witness(pid) == "darwin_esrch":
                    return "darwin_empty_gone_esrch"
            except psutil.Error:
                return None
    return None


def _terminal_zero_sample(proc, process, memory, deadline):
    """Never count zero bytes. Require both terminal evidence and child reap."""
    vms = getattr(memory, "vms", None)
    if type(memory.rss) is not int or memory.rss != 0:
        return None, ""
    if type(vms) is not int or vms != 0:
        detail = str(vms) if type(vms) is int else type(vms).__name__
        return None, "VMS=" + detail + "; empty address space not established"
    try:
        if process.pid != proc.pid or not process.is_running():
            return None, "VMS=0; same process identity not established"
        status = process.status()
    except psutil.NoSuchProcess:
        return None, "VMS=0; zombie identity not established"
    reason = "terminal_zero"
    if status != psutil.STATUS_ZOMBIE:
        # 033_18: an empty task can still have a process group. Check the
        # exit flag first, then the existing disappearance witness. Never
        # wait for a live zero to become explainable by a later normal exit.
        if sys.platform == "darwin" and _darwin_child_exiting(proc.pid):
            witness = "darwin_inexit"
        else:
            witness = _kernel_exit_witness(proc.pid)
        if not witness and sys.platform == "darwin" and status == psutil.STATUS_RUNNING:
            witness = _darwin_disappeared_task(process, proc.pid, deadline)
        if not witness:
            return None, "VMS=0; nonterminal status=" + str(status)
        reason += "_" + witness
    if proc.poll() is not None or _reap_witnessed_child(proc, deadline):
        return reason, ""
    return None, "VMS=0; " + reason + "; child not reaped within limit"


def _terminate_and_reap(proc):
    """Stop and reap a still-running child without reading output."""
    if proc.poll() is None:
        try:
            proc.terminate()
        except OSError:
            # The child may have exited between poll() and terminate().
            if proc.poll() is None:
                raise
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            try:
                proc.kill()
            except OSError:
                # The child may have exited between the timeout and kill().
                if proc.poll() is None:
                    raise
            proc.wait()
    proc.wait()


def _measure_linux(cmd):
    """Keep the legacy Linux getrusage(RUSAGE_CHILDREN) measurement path."""
    helper = (
        "import subprocess,resource,json,sys; "
        "r=subprocess.run(sys.argv[1:],capture_output=True,text=True); "
        "print(json.dumps(dict(returncode=r.returncode,stdout=r.stdout,"
        "stderr=r.stderr,peak_rss_bytes="
        "resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss*1024)))"
    )
    child = subprocess.run(
        [sys.executable, "-c", helper, *cmd],
        capture_output=True,
        text=True,
        check=True,
    )
    result = json.loads(child.stdout)
    peak = result.get("peak_rss_bytes")
    error = _rss_sample_error(peak)
    valid = error is None
    failure_reasons = {}
    if error is not None:
        _record_rss_failure(failure_reasons, error)
    result.update(
        peak_rss_bytes=peak if valid else None,
        rss_valid_sample_count=1 if valid else 0,
        rss_failed_sample_count=0 if valid else 1,
        rss_failure_reasons=failure_reasons,
        rss_exit_race_count=0,
        rss_exit_race_reasons={},
        rss_exit_race_stage=None,
        rss_measurement_status="success" if valid else "failed",
        rss_measurement_success=valid,
        rss_measurement_note="" if valid else "Linux getrusage returned an invalid RSS value",
    )
    result["process_success"] = result["returncode"] == 0
    result["overall_success"] = result["process_success"] and result["rss_measurement_success"]
    return result


def _measure_with_psutil(cmd, sample_interval, timeout=None):
    """Sample RSS while the child writes to disk-backed output streams.

    Timeout is optional; production stress tests retain their unlimited runtime.
    """
    deadline = None if timeout is None else time.monotonic() + timeout
    with (
        tempfile.TemporaryFile(mode="w+t") as stdout_file,
        tempfile.TemporaryFile(mode="w+t") as stderr_file,
    ):
        proc = subprocess.Popen(cmd, stdout=stdout_file, stderr=stderr_file, text=True)
        return _sample_child(proc, cmd, sample_interval, deadline, timeout,
                             stdout_file, stderr_file)


def _read_child_output(stream):
    stream.seek(0)
    return stream.read()


def _sample_child(proc, cmd, sample_interval, deadline, timeout, stdout_file, stderr_file):
    peak = None
    valid_sample_count = 0
    failed_sample_count = 0
    failure_reasons = {}
    exit_race_count = 0
    exit_race_reasons = {}
    exit_stage = None
    process = None

    try:
        try:
            process = psutil.Process(proc.pid)
        except psutil.NoSuchProcess as exc:
            reason = _missing_child_exit(proc, exc, deadline)
            if reason:
                exit_race_count += 1
                exit_race_reasons[reason] = 1
                exit_stage = "open"
            else:
                _record_rss_failure(failure_reasons, exc, "open")
                failed_sample_count += 1
        except psutil.AccessDenied as exc:
            _record_rss_failure(failure_reasons, exc)
            failed_sample_count += 1
        except psutil.Error as exc:
            _record_rss_failure(failure_reasons, exc)
            failed_sample_count += 1

        while proc.poll() is None:
            if deadline is not None and time.monotonic() >= deadline:
                raise subprocess.TimeoutExpired(cmd, timeout)
            if process is not None:
                try:
                    stage = "identity"
                    if process.pid != proc.pid or not process.is_running():
                        # Distinguish a vanished process from an observable
                        # replacement; PID reuse must not become an exit race.
                        if process.pid == proc.pid:
                            stage = "identity recheck"
                            psutil.Process(proc.pid)  # May raise NoSuchProcess.
                        _record_rss_failure(failure_reasons, ValueError("RSS process identity changed"))
                        failed_sample_count += 1
                        process = None
                        continue
                    stage = "memory_info"
                    memory = process.memory_info()
                    rss = memory.rss
                    error = _rss_sample_error(rss)
                    if error is None:
                        peak = rss if peak is None else max(peak, rss)
                        valid_sample_count += 1
                    else:
                        stage = "terminal zero"
                        reason, detail = _terminal_zero_sample(proc, process, memory, deadline)
                        if reason:
                            exit_race_count += 1
                            exit_race_reasons[reason] = 1
                            exit_stage = stage
                            break
                        if detail:
                            error = ValueError(f"{error}; {detail}")
                        _record_rss_failure(failure_reasons, error)
                        failed_sample_count += 1
                except psutil.NoSuchProcess as exc:
                    reason = _missing_child_exit(proc, exc, deadline)
                    if reason:
                        exit_race_count += 1
                        exit_race_reasons[reason] = 1
                        exit_stage = stage
                        break
                    _record_rss_failure(failure_reasons, exc, stage)
                    failed_sample_count += 1
                    process = None
                except psutil.AccessDenied as exc:
                    _record_rss_failure(failure_reasons, exc, stage)
                    failed_sample_count += 1
                except psutil.Error as exc:
                    _record_rss_failure(failure_reasons, exc, stage)
                    failed_sample_count += 1
            delay = sample_interval
            if deadline is not None:
                delay = min(delay, max(0, deadline - time.monotonic()))
            time.sleep(delay)

        stdout = _read_child_output(stdout_file)
        stderr = _read_child_output(stderr_file)
    except BaseException:
        # Do not leak a stress-test child if sampling or output handling raises.
        _terminate_and_reap(proc)
        raise

    if valid_sample_count == 0:
        status = "failed" if failed_sample_count else "unavailable"
        note = (
            "all RSS sample attempts failed"
            if failed_sample_count
            else "process exited before a valid RSS sample was collected"
        )
    elif failed_sample_count:
        status = "partial"
        note = "one or more RSS sample attempts failed; peak may be incomplete"
    else:
        status = "success"
        note = ""

    result = {
        "peak_rss_bytes": peak if valid_sample_count else None,
        "returncode": proc.returncode,
        "stdout": stdout,
        "stderr": stderr,
        "rss_valid_sample_count": valid_sample_count,
        "rss_failed_sample_count": failed_sample_count,
        "rss_failure_reasons": failure_reasons,
        "rss_exit_race_count": exit_race_count,
        "rss_exit_race_reasons": exit_race_reasons,
        "rss_exit_race_stage": exit_stage,
        "rss_measurement_status": status,
        "rss_measurement_success": status == "success",
        "rss_measurement_note": note,
    }
    result["process_success"] = result["returncode"] == 0
    result["overall_success"] = result["process_success"] and result["rss_measurement_success"]
    return result


def measure(label, cmd, sample_interval=0.05):
    """Run one stress-test command and report process and RSS status separately."""
    started = time.perf_counter()
    if platform.system() == "Linux":
        result = _measure_linux(cmd)
    else:
        result = _measure_with_psutil(cmd, sample_interval)
    result.update(test=label, seconds=time.perf_counter() - started)
    return result


def _ensure_success(result):
    """Reject either process failure or incomplete/failed required RSS measurement."""
    if not result["overall_success"]:
        raise RuntimeError(
            f"{result.get('test', 'stress test')} failed: "
            f"process_success={result['process_success']}, "
            f"rss_measurement_status={result['rss_measurement_status']}, "
            f"valid_samples={result['rss_valid_sample_count']}, "
            f"failed_samples={result['rss_failed_sample_count']}"
        )


def _generate_source(root, gib, reuse_source):
    n = 128
    src = root / "stress.s128p"
    zero = "0.000000000000e+00 0.000000000000e+00 "
    rows = []
    for i in range(n):
        values = [zero] * n
        values[i] = "5.000000000000e-02 0.000000000000e+00 "
        values[(i + n // 2) % n] = "9.000000000000e-01 0.000000000000e+00 "
        rows.append((" ".join(values) + "\n").encode())
    frame = b"".join(rows)
    points = math.ceil(gib * (1024**3) / len(frame))
    started = time.perf_counter()
    if not (reuse_source and src.exists()):
        with src.open("wb") as out:
            out.write(
                f"[Version] 2.1\n# Hz S RI R 50\n[Number of Ports] {n}\n"
                f"[Number of Frequencies] {points}\n[Network Data]\n".encode()
            )
            for k in range(points):
                out.write(f"{k * 1000000} ".encode())
                out.write(frame)
            out.write(b"[End]\n")
    print(
        json.dumps(
            dict(
                stage="generated",
                bytes=src.stat().st_size,
                points=points,
                seconds=time.perf_counter() - started,
            )
        ),
        flush=True,
    )
    return src, n, points


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--cli", required=True)
    parser.add_argument("--gib", type=float, default=5)
    parser.add_argument("--workdir", default="stress-work")
    parser.add_argument("--reuse-source", action="store_true")
    args = parser.parse_args(argv)

    root = pathlib.Path(args.workdir).resolve()
    root.mkdir(parents=True, exist_ok=True)
    cli = str(pathlib.Path(args.cli).resolve())
    results = []
    src, ports, points = _generate_source(root, args.gib, args.reuse_source)
    cases = [
        ("Initial import", [cli, "inspect", str(src), str(root / "cache")]),
        ("Valid cache reopen", [cli, "inspect", str(src), str(root / "cache")]),
        (
            "Single trace read with process startup",
            [cli, "trace", str(src), "65", "1", str(root / "trace.csv"), str(root / "cache")],
        ),
    ]

    try:
        for label, command in cases:
            try:
                result = measure(label, command)
            except Exception as exc:
                result = {
                    "test": label,
                    "process_success": None,
                    "rss_measurement_success": False,
                    "rss_measurement_status": "exception",
                    "error": f"{type(exc).__name__}: {exc}",
                }
                results.append(result)
                print(json.dumps(result), flush=True)
                raise
            results.append(result)
            print(json.dumps(result), flush=True)
            _ensure_success(result)
    finally:
        report = dict(
            platform=platform.platform(),
            cpu_count=psutil.cpu_count(),
            source_bytes=src.stat().st_size,
            ports=ports,
            points=points,
            results=results,
        )
        (root / "stress_result.json").write_text(json.dumps(report, indent=2), encoding="utf-8")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
