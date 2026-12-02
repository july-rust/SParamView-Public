"""Diagnostic only: inspect the updated CVE-2026-8168 Qt 6.8 bundle.

Never silently replace earlier pinned patches or claim closure from matching
subjects. Trial application in the already reconstructed public source tree
is separate from the #8 qualified native SDK. Preserve all evidence.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import zipfile

URL = "https://download.qt.io/archive/qt/6.8/CVE-2026-8168-qtsvg-6.8.zip"
EXPECTED = "3435b23c614f367f22e4d1697363aaa7dcf5581e8edf0035adc625636902ebef"
MAX_BYTES = 4 * 1024 * 1024


def sha(data):
    return hashlib.sha256(data).hexdigest()


def apply_check(root, path, reverse=False):
    cmd = ["git", "apply", "--check"]
    if reverse:
        cmd.append("--reverse")
    return subprocess.run([*cmd, str(path)], cwd=root, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=120)


def inspect(root, known, out):
    out.mkdir(parents=True, exist_ok=False)
    bundle = out / "CVE-2026-8168-qtsvg-6.8.zip"
    receipt = dict(url=URL, expected_sha256=EXPECTED, status="BLOCKED",
                   old_files=[], entries=[], scope="diagnostic only; no native runtime or release closure")
    try:
        subprocess.run(["curl", "--fail", "--location", "--proto", "=https",
                        "--proto-redir", "=https", "--retry", "2", "--max-time", "120",
                        "--max-filesize", str(MAX_BYTES), "--output", str(bundle), URL],
                       check=True, timeout=240)
        receipt["observed_sha256"] = sha(bundle.read_bytes())
        if receipt["observed_sha256"] != EXPECTED:
            raise ValueError("Official bundle SHA-256 differs")
        previous = {}
        for name in [f"CVE-2026-8168-qtsvg-6.8-{i:04d}.diff" for i in range(5)]:
            blob = (known / name).read_bytes()
            previous[sha(blob)] = name
            receipt["old_files"].append(dict(name=name, sha256=sha(blob)))
        with zipfile.ZipFile(bundle) as archive:
            members = [x for x in archive.infolist() if not x.is_dir()]
            if not members or len(members) > 100 or sum(x.file_size for x in members) > MAX_BYTES:
                raise ValueError("Unexpected archive size or member count")
            if archive.testzip() is not None:
                raise ValueError("Bundle CRC failure")
            names = set()
            for i, member in enumerate(members):
                path = PurePosixPath(member.filename)
                if path.is_absolute() or ".." in path.parts or "\\" in member.filename:
                    raise ValueError("Unsafe archive path")
                if member.filename in names:
                    raise ValueError("Duplicate archive member")
                names.add(member.filename)
                data = archive.read(member)
                row = dict(name=member.filename, sha256=sha(data), bytes=len(data))
                receipt["entries"].append(row)
                if path.suffix.lower() not in (".diff", ".patch"):
                    row["status"] = "NON_PATCH_REVIEW_REQUIRED"
                    continue
                subject = re.search(rb"(?m)^Subject: (.*)$", data)
                row["subject"] = subject.group(1).decode("utf-8", "replace").strip() if subject else ""
                dest = out / f"{i:03d}-{path.name}"
                dest.write_bytes(data)
                if row["sha256"] in previous:
                    row["status"] = "EXACT_PREVIOUS_PATCH_BYTES"
                    row["previous"] = previous[row["sha256"]]
                    continue
                reverse = apply_check(root, dest, True)
                forward = apply_check(root, dest)
                (out / f"{i:03d}-reverse.log").write_bytes(reverse.stdout)
                (out / f"{i:03d}-forward.log").write_bytes(forward.stdout)
                if reverse.returncode == 0:
                    row["status"] = "REVERSE_CONTEXT_MATCH_REVIEW_REQUIRED"
                elif forward.returncode == 0:
                    row["status"] = "FORWARD_APPLICABLE_NOT_IN_QUALIFIED_SOURCE"
                else:
                    row["status"] = "CONFLICT_OR_DEPENDENCY_REVIEW_REQUIRED"
        if all(r["status"] == "EXACT_PREVIOUS_PATCH_BYTES" for r in receipt["entries"]) and {
                r["sha256"] for r in receipt["entries"]} == set(previous):
            receipt["status"] = "EXACT_BUNDLE_EQUIVALENCE"
        else:
            receipt["status"] = "BLOCKED_ADDITIONAL_REVIEW"
    except (OSError, ValueError, subprocess.SubprocessError, zipfile.BadZipFile) as exc:
        receipt["error"] = str(exc)
    finally:
        (out / "svg-bundle-review.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    return 0 if receipt["status"] == "EXACT_BUNDLE_EQUIVALENCE" else 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "known", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    raise SystemExit(inspect(args.source.resolve(), args.known.resolve(), args.output.resolve()))
