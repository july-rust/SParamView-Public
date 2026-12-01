"""Diagnostic of public Qt 6.8.5 source; not a security or release receipt.

Preserve the original 6.8.3 trial and exact #748 patch hashes. For the
official LGPL tag, test forward application and reverse-context matching;
never force, discard failed hunks, or claim a vulnerability is fixed from
a textual match. Retain all patch bytes and failed public source contexts.
"""
import csv
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import tempfile

from qt_security_patch_trial import BASE, PATCHES, digest

TAG = "v6.8.5-lts-lgpl"
PATCH_SHA256 = (
    "1e562a9f4a2cded2034e5e719c1e7dbc5cad6c0e3438940081e4b3371949cbb6",
    "d8d74a9e66845a0398fda9b53fc9a332fe7c91b6ca3aaba841aae63f8b780dc6",
    "8a1e820f087f3a667a5e440517996b70cb1bf519ccebcacb41cd71ced455dac8",
    "ae979ef3fc5727f4732b77580be3903168e42fa6aa443df1653c3e39016631b8",
    "ba38f40800208e13abc2fb811b9a660a8ba6c68a30046cc4b5ab53ffbefa3c57",
    "19683125f596b5278ff38461951ab778b1cc24a59065cc0721ff1a52e625f0c8",
    "86c063884e0a274075f29d1aa452001cef7d7dfcee21b21eb9a7165679b4052a",
    "1d1c427f0405d9c658daad11b23ac9570fdb3407d0ed02b54f58129f7433781a",
    "11cc8db5992974c79a0cec0b86c7181921869924d7896ef4005ace46f4e09bb0",
    "45dfe852abebfee03f417c3c905bf90a3ecbe7a1c135e243ff85b693bc7e5cbf",
    "cfb2399cdf094b378c40cfa3faebd2e2b69de1b910b63286986e081cda474a99",
    "7fe9c1a9e20e8919bca677f4cdd791cc0179a31669e8b5f5793dabddb094c727",
    "a1edf7b97643432042446538bf8438ae3d5c1d7cf54d28528c9a8503c3cb9d08",
    "51e249f61dd5f3da75d2f8efae700375ddfa5e7e90d0c384b3dc6afde034d2c1",
    "68f9390029492c1eefe5e0a2c63687b6536c21267c5b55ad590061cac444c42b",
    "73c57e4ff97f96689925d0eea122a8c7c9ac51acad4f853186f8c29e074f0da5",
    "e08ad649fbbc58029ed1922617f9750f5f22a2210188f0c5b3308e0bcbcc18d8",
    "83f5a4fa886284c3871dfbb369d38e51136dcfb539f60ff499e8a15c3f589aa3",
)

def run(args, cwd=None, check=True, timeout=300):
    return subprocess.run(args, cwd=cwd, check=check, timeout=timeout,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

def fetch_source(module, root, out):
    url = f"https://code.qt.io/qt/{module}.git"
    ref = "refs/tags/" + TAG
    listing = run(["git", "ls-remote", "--exit-code", url, ref, ref + "^{}"]).stdout.decode()
    refs = {name: sha for sha, name in (line.split() for line in listing.splitlines())}
    if ref not in refs:
        raise ValueError("Official LGPL source tag unavailable: " + module)
    run(["git", "init", "-q", str(root)])
    run(["git", "fetch", "--depth=1", "--no-tags", url, ref + ":" + ref], cwd=root)
    commit = run(["git", "rev-parse", ref + "^{commit}"], cwd=root).stdout.decode().strip()
    if commit != refs.get(ref + "^{}", refs[ref]):
        raise ValueError("Official source tag changed during fetch")
    run(["git", "checkout", "--detach", commit], cwd=root)
    tree = run(["git", "rev-parse", "HEAD^{tree}"], cwd=root).stdout.decode().strip()
    if run(["git", "status", "--porcelain"], cwd=root).stdout:
        raise ValueError("Initial source checkout not clean")
    (out / (module + "-source.json")).write_text(json.dumps(
        dict(url=url, tag=TAG, commit=commit, tree=tree, advertised_refs=refs),
        indent=2) + "\n", encoding="utf-8")

def retain_conflict(root, output, log):
    for rel in set(re.findall(r"^error: patch failed: (.+):\d+$",
                             log.decode(errors="replace"), re.M)):
        candidate = root / rel
        if (not candidate.resolve().is_relative_to(root.resolve())
                or not candidate.is_file() or candidate.is_symlink()
                or candidate.stat().st_size > 4 * 1024 * 1024):
            continue
        dest = output / rel
        if not dest.resolve().is_relative_to(output.resolve()):
            raise ValueError("Unsafe conflict path")
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(candidate.read_bytes())

def trial(out):
    out.mkdir(parents=True, exist_ok=False)
    (out / "scope.txt").write_text(
        "Public source trial only. Reverse context match is not proof of security closure. "
        "No runtime is built; no publication or OS support changes. "
        "Full advisory inventory, manual review, actual source build and three-platform "
        "qualification remain mandatory.\n", encoding="utf-8")
    failed = False
    with tempfile.TemporaryDirectory(prefix="qt685-trial-") as temp:
        work = pathlib.Path(temp)
        for module in ("qtbase", "qtsvg"):
            fetch_source(module, work / module, out)
        with (out / "results.csv").open("w", newline="", encoding="utf-8") as report:
            writer = csv.DictWriter(report, fieldnames=("module", "patch", "sha256", "status"))
            writer.writeheader()
            for (module, name), expected in zip(PATCHES, PATCH_SHA256, strict=True):
                root = work / module
                row = dict(module=module, patch=name, sha256="", status="BLOCKED_OR_FAILED")
                patch = out / name
                try:
                    run(["curl", "--fail", "--location", "--proto", "=https",
                         "--proto-redir", "=https", "--retry", "2", "--max-time", "60",
                         "--output", str(patch), BASE + name])
                    row["sha256"] = digest(patch)
                    if row["sha256"] != expected:
                        raise ValueError("Patch differs from actual #748 download")
                    forward = run(["git", "apply", "--check", str(patch)], cwd=root, check=False)
                    (out / (name + ".forward.log")).write_bytes(forward.stdout)
                    if forward.returncode == 0:
                        run(["git", "apply", str(patch)], cwd=root)
                        row["status"] = "APPLIED_TO_TRIAL_SOURCE"
                    else:
                        reverse = run(["git", "apply", "--check", "--reverse", str(patch)],
                                      cwd=root, check=False)
                        (out / (name + ".reverse.log")).write_bytes(reverse.stdout)
                        if reverse.returncode == 0:
                            row["status"] = "REVERSE_CONTEXT_MATCH_REVIEW_REQUIRED"
                        else:
                            retain_conflict(root, out / "failed-context" / name, forward.stdout)
                            failed = True
                except (OSError, ValueError, subprocess.SubprocessError) as error:
                    (out / (name + ".error.txt")).write_text(str(error) + "\n", encoding="utf-8")
                    failed = True
                writer.writerow(row)
                report.flush()
        for module in ("qtbase", "qtsvg"):
            (out / (module + "-trial.diff")).write_bytes(run(
                ["git", "diff", "--binary", "HEAD"], cwd=work / module).stdout)
    return 1 if failed else 0

if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: qt_685_patch_feasibility.py NEW_OUTPUT")
    raise SystemExit(trial(pathlib.Path(sys.argv[1]).resolve()))
