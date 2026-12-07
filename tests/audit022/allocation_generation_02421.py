"""024_21 native macOS address-indexed allocation-generation control.

This is a method control only. It does not inspect SParamView and cannot
qualify MEM-05, NQ-06, allocator boundedness, or object ownership.
"""
import hashlib
import json
import os
import pathlib
import platform
import re
import select
import shutil
import subprocess
import sys
import time
import zipfile
import zlib

EXPECTED_BRANCH = "qualification/02421-address-indexed-allocation"
EXPECTED_PARENT = "9c8bd52e5120593bdc64d14ed97664c8f2c2ff5b"
EXPECTED_FILES = {
    ".github/workflows/qualification-02421-address-indexed-allocation.yml",
    "tests/audit022/allocation_generation_control_02421.c",
    "tests/audit022/allocation_generation_02421.py",
    "docs/qualification/024_21_Address_Indexed_Live_Allocation_Control_Qualification.md",
    "docs/qualification/024_21_Control_Results.csv",
}
EVENT_RE = re.compile(r"(?m)^[ \t]*(ALLOC|FREE)[ \t]+(0x[0-9a-fA-F]+)(?:-|[ \t])")
MARKER_FUNCTIONS = {
    "retained": ("retained_marker", "retained_release"),
    "released": ("released_marker", "released_release"),
    "generation": (
        "generation1_marker", "generation1_release",
        "generation2_marker", "generation2_release",
    ),
}

def sha256(path):
    h = hashlib.sha256()
    with pathlib.Path(path).open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()

def dump(path, value):
    pathlib.Path(path).write_text(
        json.dumps(value, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
        newline="\n",
    )

def run_capture(args, timeout=30, env=None):
    p = subprocess.run(
        list(map(str, args)), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        timeout=timeout, env=env, check=False,
    )
    if p.returncode != 0:
        raise RuntimeError(
            f"Command failed ({p.returncode}): {' '.join(map(str,args))}\n"
            + p.stderr.decode("utf-8", "replace")[-4000:]
        )
    return p.stdout.decode("utf-8", "replace").strip()

def git(*args):
    p = subprocess.run(
        ["git", *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True, check=True, timeout=30,
    )
    return p.stdout.strip()

def check_repository(evidence):
    head = os.environ.get("GITHUB_SHA", "")
    branch = os.environ.get("GITHUB_REF_NAME", "")
    actual_head = git("rev-parse", "HEAD")
    parent = git("rev-parse", "HEAD^")
    changed = set(git("diff-tree", "--no-commit-id", "--name-only", "-r", "HEAD").splitlines())
    result = {
        "github_sha": head,
        "checkout_sha": actual_head,
        "branch": branch,
        "parent": parent,
        "changed_files": sorted(changed),
    }
    dump(evidence / "git_provenance.json", result)
    if actual_head != head or branch != EXPECTED_BRANCH or parent != EXPECTED_PARENT:
        raise RuntimeError("Unexpected checkout, branch, or parent")
    if changed != EXPECTED_FILES:
        raise RuntimeError("Unexpected diagnostic file scope")

def preflight(evidence):
    evidence.mkdir(parents=True, exist_ok=True)
    checks = {}
    if sys.platform != "darwin" or platform.machine().lower() not in ("arm64", "aarch64"):
        raise RuntimeError("Native macOS ARM64 runner required")

    required = ("clang", "malloc_history", "sw_vers", "xcodebuild",
                "xcrun", "dsymutil", "dwarfdump", "nm", "lipo")
    for name in required:
        path = shutil.which(name)
        if not path:
            raise RuntimeError("Missing required tool: " + name)
        checks[name] = path

    sdk_path = run_capture(["xcrun", "--sdk", "macosx", "--show-sdk-path"])
    sdk_version = run_capture(["xcrun", "--sdk", "macosx", "--show-sdk-version"])
    header = pathlib.Path(sdk_path) / "usr" / "include" / "malloc" / "malloc.h"
    if not header.is_file():
        raise RuntimeError("Apple SDK malloc/malloc.h is unavailable")

    receipt = {
        "status": "PREFLIGHT_PASS",
        "platform": sys.platform,
        "machine": platform.machine(),
        "python": sys.version,
        "uname": run_capture(["uname", "-a"]),
        "sw_vers": run_capture(["sw_vers"]),
        "xcodebuild": run_capture(["xcodebuild", "-version"]),
        "clang": run_capture([checks["clang"], "--version"]),
        "sdk_version": sdk_version,
        "sdk_path": sdk_path,
        "malloc_header": str(header),
        "malloc_header_sha256": sha256(header),
        "tools": checks,
        "malloc_history_note": "Address-specific queries use MallocStackLoggingNoCompact=1 only.",
        "not_required": ["mach_vm_read_overwrite"],
    }
    dump(evidence / "toolchain.json", receipt)
    return receipt

def parse_event_blocks(text, address):
    matches = list(EVENT_RE.finditer(text))
    blocks = []
    for index, match in enumerate(matches):
        start = match.start()
        end = matches[index + 1].start() if index + 1 < len(matches) else len(text)
        if int(match.group(2), 16) == address:
            blocks.append({
                "kind": match.group(1),
                "block": text[start:end],
            })
    if not blocks:
        raise RuntimeError(f"No ALLOC/FREE event blocks for 0x{address:x}")
    return blocks

def history_query(pid, address, stage, label, evidence, tool):
    directory = evidence / "history"
    directory.mkdir(parents=True, exist_ok=True)
    stem = f"{stage}-{label}"
    p = subprocess.run(
        [tool, str(pid), f"0x{address:x}"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        timeout=30, check=False,
    )
    (directory / f"{stem}.stdout.txt").write_bytes(p.stdout)
    (directory / f"{stem}.stderr.txt").write_bytes(p.stderr)
    if p.returncode != 0:
        raise RuntimeError(
            f"malloc_history failed for {stem}: "
            + p.stderr.decode("utf-8", "replace")[-2000:]
        )
    text = p.stdout.decode("utf-8", "replace")
    blocks = parse_event_blocks(text, address)
    return blocks

def marker_events(blocks, label):
    symbols = MARKER_FUNCTIONS[label]
    result = []
    for event in blocks:
        hits = [symbol for symbol in symbols if symbol in event["block"]]
        if hits:
            result.append((event["kind"], hits[0]))
    return result

def expect_events(blocks, label, expected, stage):
    actual = marker_events(blocks, label)
    if actual != expected:
        raise RuntimeError(
            f"{stage}/{label} marker event mismatch: "
            f"expected={expected!r}, actual={actual!r}"
        )

def read_until_ready(proc, log, phase, timeout=30):
    deadline = time.monotonic() + timeout
    lines = []
    target = f"READY|{phase}"
    while time.monotonic() < deadline:
        ready, _, _ = select.select([proc.stdout], [], [], 0.5)
        if not ready:
            if proc.poll() is not None:
                break
            continue
        raw = proc.stdout.readline()
        if not raw:
            break
        log.write(raw)
        log.flush()
        line = raw.decode("utf-8", "replace").strip()
        lines.append(line)
        if line == target:
            return lines
    raise RuntimeError(
        f"Control process did not reach {target}; "
        f"exit={proc.poll()}, lines={lines[-20:]}"
    )

def parse_stage(lines, phase):
    markers = {}
    zones = []
    snapshot = None
    reuse_attempts = None
    for line in lines:
        fields = line.split("|")
        if fields[0] == "M" and len(fields) == 5:
            markers[fields[1]] = {
                "address": int(fields[2], 16),
                "requested": int(fields[3]),
                "usable": int(fields[4]),
            }
        elif fields[0] == "R" and len(fields) == 2:
            reuse_attempts = int(fields[1])
        elif fields[0] == "Z" and len(fields) == 7:
            zones.append({
                "phase": fields[1], "index": int(fields[2]),
                "address": int(fields[3], 16), "status": int(fields[4]),
                "ranges": int(fields[5]), "bytes": int(fields[6]),
            })
        elif fields[0] == "S" and len(fields) == 14:
            snapshot = {
                "phase": fields[1],
                "total_ranges": int(fields[2]),
                "total_bytes": int(fields[3]),
                "retained_hits": int(fields[4]),
                "retained_size": int(fields[5]),
                "retained_zone": int(fields[6]),
                "released_hits": int(fields[7]),
                "released_size": int(fields[8]),
                "released_zone": int(fields[9]),
                "generation_hits": int(fields[10]),
                "generation_size": int(fields[11]),
                "generation_zone": int(fields[12]),
                "zone_count": int(fields[13]),
            }
    if snapshot is None or snapshot["phase"] != phase:
        raise RuntimeError("Missing or malformed zone snapshot")
    if len(zones) != snapshot["zone_count"] or not zones:
        raise RuntimeError("Incomplete zone inventory")
    if [z["index"] for z in zones] != list(range(len(zones))):
        raise RuntimeError("Zone indices are not contiguous")
    if any(z["phase"] != phase or z["status"] != 0 for z in zones):
        raise RuntimeError("A malloc zone failed enumeration")
    if sum(z["ranges"] for z in zones) != snapshot["total_ranges"]:
        raise RuntimeError("Per-zone range totals do not reconcile")
    if sum(z["bytes"] for z in zones) != snapshot["total_bytes"]:
        raise RuntimeError("Per-zone byte totals do not reconcile")
    return markers, zones, snapshot, reuse_attempts

def validate_live_snapshot(snapshot, phase):
    if phase == "first":
        expected = (1, 0, 1)
        actual = (
            snapshot["retained_hits"],
            snapshot["released_hits"],
            snapshot["generation_hits"],
        )
        if actual != expected:
            raise RuntimeError(f"First live-range state mismatch: {actual}")
        if snapshot["retained_size"] < 131072 or snapshot["generation_size"] < 65536:
            raise RuntimeError("Live range size smaller than requested allocation")
    else:
        actual = (
            snapshot["retained_hits"],
            snapshot["released_hits"],
            snapshot["generation_hits"],
        )
        if actual != (0, 0, 0):
            raise RuntimeError(f"Released addresses still appear in live ranges: {actual}")

def control(evidence):
    evidence.mkdir(parents=True, exist_ok=True)
    validation = {
        "status": "NOT_QUALIFIED",
        "checks": {},
        "limitations": [
            "This is a standalone allocator-method control, not SParamView measurement.",
            "Allocation stack identifies the allocating call path, not the current retaining object.",
            "Allocator internals and diagnostic logging can affect address reuse and timing.",
            "A method-control PASS does not qualify MEM-05 or NQ-06.",
        ],
    }
    proc = None
    try:
        check_repository(evidence)
        tools = preflight(evidence)
        validation["checks"]["02421-01"] = "PASS"
        validation["checks"]["02421-02"] = "PASS"

        source = pathlib.Path(__file__).with_name("allocation_generation_control_02421.c")
        executable = evidence / "allocation_generation_control"
        dsym = evidence / "allocation_generation_control.dSYM"
        compile_args = [
            tools["tools"]["clang"], "-std=c11", "-arch", "arm64",
            "-mmacosx-version-min=12.0", "-g", "-O0",
            "-fno-omit-frame-pointer", "-Wall", "-Wextra", "-Werror",
            "-Wno-deprecated-declarations", str(source), "-o", str(executable),
        ]
        p = subprocess.run(compile_args, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=90, check=False)
        (evidence / "compile.log").write_bytes(p.stdout)
        if p.returncode != 0:
            raise RuntimeError("Native C control compilation failed")
        run_capture([tools["tools"]["dsymutil"], executable, "-o", dsym], timeout=60)
        archs = run_capture([tools["tools"]["lipo"], "-archs", executable])
        if archs.strip() != "arm64":
            raise RuntimeError("Control executable is not arm64")
        nm = run_capture([tools["tools"]["nm"], "-gU", executable])
        required_symbols = (
            "_retained_marker", "_retained_release",
            "_released_marker", "_released_release",
            "_generation1_marker", "_generation1_release",
            "_generation2_marker", "_generation2_release",
        )
        if any(symbol not in nm for symbol in required_symbols):
            raise RuntimeError("Required noinline control symbols are absent")
        exe_uuid = run_capture([tools["tools"]["dwarfdump"], "--uuid", executable])
        dsym_uuid = run_capture([tools["tools"]["dwarfdump"], "--uuid", dsym])
        uuid_re = re.compile(r"UUID:\s*([0-9A-Fa-f-]+)")
        exe_ids = uuid_re.findall(exe_uuid)
        dsym_ids = uuid_re.findall(dsym_uuid)
        if not exe_ids or exe_ids != dsym_ids:
            raise RuntimeError("Executable/dSYM UUID mismatch")
        validation["checks"]["compile_arm64_debug_symbols"] = "PASS"
        dump(evidence / "binary_receipt.json", {
            "compile_command": compile_args,
            "architecture": archs,
            "executable_sha256": sha256(executable),
            "executable_uuid": exe_ids,
            "dsym_uuid": dsym_ids,
            "source_sha256": sha256(source),
            "symbols": list(required_symbols),
        })

        env = dict(os.environ)
        env.pop("MallocStackLogging", None)
        env.pop("MallocStackLoggingNoCompact", None)
        env["MallocStackLoggingNoCompact"] = "1"
        if "MallocStackLogging" in env:
            raise RuntimeError("Conflicting MallocStackLogging remains set")
        stderr_path = evidence / "control-stderr.log"
        with stderr_path.open("wb") as err, (evidence / "control-stdout.log").open("wb") as log:
            proc = subprocess.Popen(
                [str(executable)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                stderr=err, env=env, bufsize=0,
            )
            first_lines = read_until_ready(proc, log, "first", timeout=30)
            markers, zones, first, attempts = parse_stage(first_lines, "first")
            if set(markers) != {"retained", "released", "generation"}:
                raise RuntimeError("Incomplete marker address receipt")
            addresses = [markers[k]["address"] for k in ("retained", "released", "generation")]
            if len(set(addresses)) != 3:
                raise RuntimeError("Control marker addresses are not distinct")
            if attempts is None or not 1 <= attempts <= 256:
                raise RuntimeError("Invalid generation reuse attempt count")
            if markers["retained"]["usable"] < markers["retained"]["requested"]:
                raise RuntimeError("Retained malloc_size is too small")
            if markers["generation"]["usable"] < markers["generation"]["requested"]:
                raise RuntimeError("Generation malloc_size is too small")
            validate_live_snapshot(first, "first")
            validation["checks"]["02421-03"] = "PASS"
            validation["checks"]["02421-04"] = "PASS"
            validation["reuse_attempts"] = attempts
            dump(evidence / "addresses.json", markers)
            dump(evidence / "first-zone-enumeration.json", {
                "snapshot": first, "zones": zones,
            })

            pid = proc.pid
            first_history = {}
            first_history["retained"] = history_query(
                pid, markers["retained"]["address"], "first", "retained",
                evidence, tools["tools"]["malloc_history"])
            first_history["released"] = history_query(
                pid, markers["released"]["address"], "first", "released",
                evidence, tools["tools"]["malloc_history"])
            first_history["generation"] = history_query(
                pid, markers["generation"]["address"], "first", "generation",
                evidence, tools["tools"]["malloc_history"])

            expect_events(first_history["retained"], "retained",
                          [("ALLOC", "retained_marker")], "first")
            expect_events(first_history["released"], "released",
                          [("ALLOC", "released_marker"),
                           ("FREE", "released_release")], "first")
            expect_events(first_history["generation"], "generation",
                          [("ALLOC", "generation1_marker"),
                           ("FREE", "generation1_release"),
                           ("ALLOC", "generation2_marker")], "first")
            validation["checks"]["02421-05"] = "PASS"
            validation["checks"]["02421-06"] = "PASS"
            validation["checks"]["02421-07"] = "PASS"
            validation["checks"]["02421-08"] = "PASS"
            dump(evidence / "first-history-validation.json", {
                key: marker_events(value, key)
                for key, value in first_history.items()
            })

            proc.stdin.write(b"1")
            proc.stdin.flush()
            final_lines = read_until_ready(proc, log, "final", timeout=30)
            final_markers, final_zones, final, final_attempts = parse_stage(final_lines, "final")
            if final_markers or final_attempts is not None:
                raise RuntimeError("Unexpected marker/reuse records in final snapshot")
            validate_live_snapshot(final, "final")
            dump(evidence / "final-zone-enumeration.json", {
                "snapshot": final, "zones": final_zones,
            })

            final_history = {}
            for label in ("retained", "released", "generation"):
                final_history[label] = history_query(
                    pid, markers[label]["address"], "final", label,
                    evidence, tools["tools"]["malloc_history"])
            expect_events(final_history["retained"], "retained",
                          [("ALLOC", "retained_marker"),
                           ("FREE", "retained_release")], "final")
            expect_events(final_history["released"], "released",
                          [("ALLOC", "released_marker"),
                           ("FREE", "released_release")], "final")
            expect_events(final_history["generation"], "generation",
                          [("ALLOC", "generation1_marker"),
                           ("FREE", "generation1_release"),
                           ("ALLOC", "generation2_marker"),
                           ("FREE", "generation2_release")], "final")
            dump(evidence / "final-history-validation.json", {
                key: marker_events(value, key)
                for key, value in final_history.items()
            })

            proc.stdin.write(b"1")
            proc.stdin.flush()
            if proc.wait(timeout=20) != 0:
                raise RuntimeError(f"Control process exited {proc.returncode}")
            proc = None

        validation["checks"]["02421-09"] = "PENDING_FINALIZE"
        validation["checks"]["02421-10"] = "PASS"
        validation["status"] = "CONTROL_QUALIFIED"
        validation["pid"] = pid
        validation["first_snapshot"] = first
        validation["final_snapshot"] = final
        validation["zone_count"] = first["zone_count"]
        validation["reuse_attempts"] = attempts
        dump(evidence / "validation.json", validation)
    except Exception as exc:
        validation["status"] = "METHOD_NOT_QUALIFIED"
        validation["failure"] = f"{type(exc).__name__}: {exc}"
        dump(evidence / "validation.json", validation)
        if proc is not None and proc.poll() is None:
            proc.kill()
            proc.wait(timeout=10)
        raise

def finalize(evidence):
    evidence.mkdir(parents=True, exist_ok=True)
    validation_path = evidence / "validation.json"
    if not validation_path.exists():
        dump(validation_path, {
            "status": "BLOCKED_OR_NOT_RUN",
            "failure": "Control stage did not produce a validation receipt.",
            "checks": {},
        })
    validation = json.loads(validation_path.read_text(encoding="utf-8"))
    validation.setdefault("checks", {})["02421-09"] = "PENDING_FINALIZE"
    dump(validation_path, validation)

    archive = evidence / "024_21_Native_Allocation_Generation_Evidence.zip"
    manifest_path = evidence / "manifest.json"

    def build_manifest():
        manifest = {}
        for path in sorted(evidence.rglob("*")):
            if path.is_file() and path.name not in (
                "manifest.json", archive.name, "artifact_receipt.json",
            ):
                manifest[path.relative_to(evidence).as_posix()] = sha256(path)
        dump(manifest_path, manifest)

    def build_archive():
        with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED,
                             compresslevel=6) as zf:
            for path in sorted(evidence.rglob("*")):
                if path.is_file() and path != archive and path.name != "artifact_receipt.json":
                    zf.write(path, path.relative_to(evidence).as_posix())

    build_manifest()
    build_archive()
    with zipfile.ZipFile(archive, "r") as zf:
        bad = zf.testzip()
        if bad is not None:
            validation["checks"]["02421-09"] = "FAIL"
            validation["status"] = "METHOD_NOT_QUALIFIED"
            validation["failure"] = "Evidence ZIP CRC failure: " + bad
        else:
            validation["checks"]["02421-09"] = "PASS"
    dump(validation_path, validation)

    # Rebuild both manifest and ZIP after recording the integrity verdict so
    # the final manifest hashes the final validation receipt.
    build_manifest()
    build_archive()
    with zipfile.ZipFile(archive, "r") as zf:
        bad = zf.testzip()
        names = zf.namelist()
    if bad is not None:
        validation["checks"]["02421-09"] = "FAIL"
        validation["status"] = "METHOD_NOT_QUALIFIED"
        validation["failure"] = "Final evidence ZIP CRC failure: " + bad
        dump(validation_path, validation)
        build_manifest()
        build_archive()
        with zipfile.ZipFile(archive, "r") as zf:
            names = zf.namelist()
            if zf.testzip() is not None:
                raise RuntimeError("Evidence ZIP remains corrupt after rebuild")

    receipt = {
        "zip": archive.name,
        "bytes": archive.stat().st_size,
        "sha256": sha256(archive),
        "crc_test": "PASS",
        "members": len(names),
        "manifest_sha256": sha256(manifest_path),
        "validation_status": json.loads(validation_path.read_text(encoding="utf-8"))["status"],
    }
    dump(evidence / "artifact_receipt.json", receipt)
    print(json.dumps(receipt, sort_keys=True), flush=True)

if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("preflight|control|finalize OUTPUT_DIR")
    command = sys.argv[1]
    output = pathlib.Path(sys.argv[2]).resolve()
    if command == "preflight":
        preflight(output)
        check_repository(output)
    elif command == "control":
        control(output)
    elif command == "finalize":
        finalize(output)
    else:
        raise SystemExit("Unknown command: " + command)
