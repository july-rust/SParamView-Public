"""Collect and trial additional official Qt 6.8 patches, not a release gate receipt.

Observed download hashes are not independent authenticity proofs. Three
published digest pins are checked; remaining patches require later review.
"""
import argparse
import csv
import pathlib
import subprocess
from qt_685_patch_feasibility import run, retain_conflict
from qt_security_patch_trial import BASE, digest

PATCHES = [
    ("CVE-2026-116337-qtbase-6.8-0001.diff", ""),
    ("CVE-2026-116337-qtbase-6.8-0002.diff", ""),
    ("CVE-2026-107157-qtbase-6.8.diff", ""),
    ("CVE-2026-105946-qtbase-6.8-0001.diff", ""),
    ("CVE-2026-105946-qtbase-6.8-0002.diff", ""),
    ("CVE-2026-105946-qtbase-6.8-0003.diff", ""),
    ("CVE-2026-105943-qtbase-6.8.diff", "d255a9141bbd2e3f5d6aea970841bc20bce9c4a2c61e15e73e2cf22de309dc85"),
    ("CVE-2026-96432-qtbase-6.8.diff", ""),
    ("CVE-2026-78253-qtbase-6.8.diff", ""),
    ("CVE-2026-16762-qtbase-6.8-0001.diff", "0ba2394f6933d8f0558c069b6fb2d9ed72d6d172875e0c2f04ae0060bd7f6b59"),
    ("CVE-2026-16762-qtbase-6.8-0002.diff", "5c4b3e31cfc14026ad01ef76fa9fa8a266ccd7aa8426d306b53b1f91771211af"),
    ("CVE-2026-11573-qtbase-6.8.diff", ""),
]

def collect(root, out):
    out.mkdir(parents=True, exist_ok=False)
    blocked = False
    with (out / "additional-results.csv").open("w", newline="", encoding="utf-8") as report:
        fields = ("patch", "expected_sha256", "observed_sha256", "status", "url")
        writer = csv.DictWriter(report, fieldnames=fields)
        writer.writeheader()
        for name, expected in PATCHES:
            patch = out / name
            row = dict(patch=name, expected_sha256=expected, observed_sha256="",
                       status="BLOCKED", url=BASE + name)
            try:
                run(["curl", "--fail", "--location", "--proto", "=https",
                     "--proto-redir", "=https", "--retry", "2", "--max-time", "60",
                     "--max-filesize", "4194304", "--output", str(patch), row["url"]])
                row["observed_sha256"] = digest(patch)
                if expected and row["observed_sha256"] != expected:
                    raise ValueError("Official expected hash mismatch")
                if not patch.stat().st_size:
                    raise ValueError("Empty patch")
                forward = run(["git", "apply", "--check", str(patch)], cwd=root, check=False)
                (out / (name + ".forward.log")).write_bytes(forward.stdout)
                if forward.returncode == 0:
                    run(["git", "apply", str(patch)], cwd=root)
                    row["status"] = "APPLIED_DIAGNOSTIC_HASH_REVIEW_PENDING" if not expected else "APPLIED_DIAGNOSTIC_PIN_MATCH"
                else:
                    reverse = run(["git", "apply", "--check", "--reverse", str(patch)],
                                  cwd=root, check=False)
                    (out / (name + ".reverse.log")).write_bytes(reverse.stdout)
                    if reverse.returncode == 0:
                        row["status"] = "REVERSE_MATCH_REVIEW_REQUIRED"
                    else:
                        retain_conflict(root, out / "failed-context" / name, forward.stdout)
                        row["status"] = "CONFLICT"
                        blocked = True
            except (OSError, ValueError, subprocess.SubprocessError) as error:
                (out / (name + ".error.txt")).write_text(str(error) + "\n", encoding="utf-8")
                blocked = True
            writer.writerow(row)
            report.flush()
    run(["git", "add", "-N", "."], cwd=root)
    (out / "qtbase-additional-trial.diff").write_bytes(
        run(["git", "diff", "--binary", "HEAD"], cwd=root).stdout)
    (out / "scope.txt").write_text(
        "Diagnostic only: no runtime build or security closure. Unpinned hashes and reverse matches require review.\n",
        encoding="utf-8")
    return 1 if blocked else 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    raise SystemExit(collect(args.source.resolve() / "qtbase", args.output.resolve()))
