"""SEC-01 initial public patch applicability trial; never qualifies runtime.

Run only on the verified official Qt 6.8.3 source tarballs in the isolated
source-delivery job. No patch is used for release or executed as code.
Record exact downloaded patch bytes and git apply results. A clean application
is not evidence of security closure, compatibility or a successful build.
"""
import csv
import hashlib
import pathlib
import subprocess
import sys
import tempfile

BASE = "https://download.qt.io/archive/qt/6.8/"
# First trial: the four original SEC-01 advisories, plus other official
# qtbase/qtsvg patches relevant to the shipped dependency inventory.
# This finite trial is not an exhaustive CVE assessment.
PATCHES = (
    ("qtbase", "CVE-2025-3512-qtbase-6.8.diff"),
    ("qtbase", "CVE-2025-5455-qtbase-6.8.patch"),
    ("qtbase", "CVE-2025-6338-qtbase-6.8.patch"),
    ("qtbase", "CVE-2025-5992-qtbase-6.8.patch"),
    ("qtbase", "CVE-2025-14575-qtbase-6.8.diff"),
    ("qtbase", "CVE-2026-76151-qtbase-6.8.diff"),
    ("qtbase", "CVE-2026-19248-qtbase-6.8.diff"),
    ("qtbase", "CVE-2026-105923-qtbase-6.8-0001.diff"),
    ("qtbase", "CVE-2026-105924-qtbase-6.8.diff"),
    ("qtbase", "CVE-2026-82292-qtbase-6.8.diff"),
    ("qtsvg", "CVE-2025-10728-qtsvg-6.8.diff"),
    ("qtsvg", "CVE-2025-10729-qtsvg-6.8.diff"),
    ("qtsvg", "CVE-2026-6210-qtsvg-6.8.diff"),
    *tuple(("qtsvg", f"CVE-2026-8168-qtsvg-6.8-{i:04d}.diff") for i in range(5)),
)
ARCHIVES = {
    "qtbase": "56001b905601bb9023d399f3ba780d7fa940f3e4861e496a7c490331f49e0b80",
    "qtsvg": "35eb516460f00f264eb504baa253432384351cf23fb9980a5857190e8deef438",
}

def digest(path):
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()

def checked(args, **kwargs):
    return subprocess.run(args, check=True, timeout=300, **kwargs)

def trial(archives, out):
    out.mkdir(parents=True, exist_ok=False)
    fields = ("module", "patch", "url", "sha256", "status")
    failed = False
    with tempfile.TemporaryDirectory(prefix="qt-security-trial-") as work:
        work = pathlib.Path(work)
        for module, expected in ARCHIVES.items():
            name = f"{module}-everywhere-src-6.8.3"
            archive = archives / (name + ".tar.xz")
            if digest(archive) != expected:
                raise ValueError("Original source archive hash differs: " + module)
            checked(["tar", "-xf", str(archive), "-C", str(work)])
        with (out / "results.csv").open("w", newline="", encoding="utf-8") as report:
            writer = csv.DictWriter(report, fieldnames=fields)
            writer.writeheader()
            for module, name in PATCHES:
                root = work / f"{module}-everywhere-src-6.8.3"
                patch = work / name
                url = BASE + name
                row = dict(module=module, patch=name, url=url, sha256="", status="NOT_VERIFIED")
                try:
                    checked(["curl", "--fail", "--location", "--proto", "=https",
                             "--proto-redir", "=https", "--retry", "2", "--max-time", "60",
                             "--output", str(patch), url])
                    if not 0 < patch.stat().st_size <= 2 * 1024 * 1024:
                        raise ValueError("Unexpected patch size")
                    row["sha256"] = digest(patch)
                    with (out / (name + ".log")).open("wb") as log:
                        checked(["git", "apply", "--check", str(patch)], cwd=root,
                                stdout=log, stderr=subprocess.STDOUT)
                        checked(["git", "apply", str(patch)], cwd=root,
                                stdout=log, stderr=subprocess.STDOUT)
                    # Retain public patches for later independent hash review.
                    (out / name).write_bytes(patch.read_bytes())
                    row["status"] = "APPLIED_TO_TRIAL_SOURCE"
                except (OSError, ValueError, subprocess.SubprocessError) as error:
                    row["status"] = "BLOCKED_OR_FAILED"
                    (out / (name + ".error.txt")).write_text(str(error) + "\n", encoding="utf-8")
                    failed = True
                writer.writerow(row)
                report.flush()
    (out / "scope.txt").write_text(
        "Source applicability only. No patched runtime was built or released. "
        "Additional applicable advisories, exact patch review, build provenance, "
        "three-platform compatibility, source delivery and security qualification remain required.\n",
        encoding="utf-8",
    )
    return 1 if failed else 0

if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: qt_security_patch_trial.py VERIFIED_ARCHIVES NEW_OUTPUT")
    raise SystemExit(trial(pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()))
