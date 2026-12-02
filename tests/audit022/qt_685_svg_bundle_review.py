"""Apply the complete official CVE-2026-8168 bundle to the known QtSvg trial.

The original five security diffs remain pinned by the baseline verifier.
The five new diffs are applied in official numerical order. Any unexpected
archive member, byte identity, or source context fails closed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile

URL = "https://download.qt.io/archive/qt/6.8/CVE-2026-8168-qtsvg-6.8.zip"
EXPECTED = "3435b23c614f367f22e4d1697363aaa7dcf5581e8edf0035adc625636902ebef"
MAX_BYTES = 4 * 1024 * 1024
PINS = {
    1: "51e249f61dd5f3da75d2f8efae700375ddfa5e7e90d0c384b3dc6afde034d2c1",
    2: "73c57e4ff97f96689925d0eea122a8c7c9ac51acad4f853186f8c29e074f0da5",
    3: "68f9390029492c1eefe5e0a2c63687b6536c21267c5b55ad590061cac444c42b",
    4: "b9ae1a5d015d664dc9230e6a59019eec9f3cc913ebeab642ef46186f5f845e5b",
    5: "d544c57cdd5c1cecfbfe53d35229cbe225e02d47a13b4ac92ece7afe1c0cb9d8",
    6: "e08ad649fbbc58029ed1922617f9750f5f22a2210188f0c5b3308e0bcbcc18d8",
    7: "83f5a4fa886284c3871dfbb369d38e51136dcfb539f60ff499e8a15c3f589aa3",
    8: "d08c8e1cc0fa6cdb6f3113c6ca01731a8fa82bac9d8cb3779a128e6759fc8d7e",
    9: "5cabfbd593040cdad271cc95f023f62a4a8cf2e1171417ab81cdb5f4195ef389",
    10: "d4dd29f17a709efaf2f75825d9cf82e6749c0a9fcfad3da58cd9fa800e10f78c",
}
PREVIOUS = {1: 0, 2: 2, 3: 1, 6: 3, 7: 4}
APPLEDOUBLE_SHA256 = "eef16ce0250a2a104d3c07897df2b4d70a43a798bf8932038a1985f3dc0038f5"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def name(i):
    return f"CVE-2026-8168-qtsvg-6.8-{i:04d}.diff"


def git(root, args, log=None):
    result = subprocess.run(["git", *args], cwd=root, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=120)
    if log is not None:
        log.write_bytes(result.stdout)
    if result.returncode:
        raise ValueError("git " + " ".join(args) + " failed; see " + str(log))
    return result.stdout


def adjust_pattern_context(root, original):
    # The verified 6.8.5 source has no later division-by-zero guard at
    # this location. Replace only the unchanged context line, not any
    # added/deleted security statements. See official LGPL source
    # 8a5de5f011591918891e506244725347aa9c1ab4.
    old = b"         return QImage(); // Avoid division by zero in calculateAppliedTransform()\n \n     calculateAppliedTransform(t, peBoundingBox, imageSize);\n"
    new = b"     imageSize.setHeight(qCeil(patternBoundingBox.height() * t.m22() * m_transform.m22()));\n \n     calculateAppliedTransform(t, peBoundingBox, imageSize);\n"
    actual = root / "src/svg/qsvgstructure.cpp"
    anchor = b"    imageSize.setHeight(qCeil(patternBoundingBox.height() * t.m22() * m_transform.m22()));\n\n    calculateAppliedTransform(t, peBoundingBox, imageSize);\n"
    if original.count(old) != 1 or actual.read_bytes().count(anchor) != 1:
        raise ValueError("Unexpected pattern context; no adaptation")
    adjusted = original.replace(old, new)
    changes = lambda blob: [line for line in blob.splitlines() if line.startswith((b"+", b"-"))]
    if changes(original) != changes(adjusted):
        raise ValueError("Security patch changed beyond context")
    return adjusted


def apply_bundle(root, known, out):
    out.mkdir(parents=True, exist_ok=False)
    receipt = dict(url=URL, expected_sha256=EXPECTED, status="BLOCKED",
                   entries=[], metadata=[], scope="complete SVG bundle source application; runtime tests separate")
    try:
        bundle = out / "CVE-2026-8168-qtsvg-6.8.zip"
        subprocess.run(["curl", "--fail", "--location", "--proto", "=https",
                        "--proto-redir", "=https", "--retry", "2", "--max-time", "120",
                        "--max-filesize", str(MAX_BYTES), "--output", str(bundle), URL],
                       check=True, timeout=240)
        receipt["observed_sha256"] = sha(bundle.read_bytes())
        if receipt["observed_sha256"] != EXPECTED:
            raise ValueError("Official bundle SHA-256 differs")
        with zipfile.ZipFile(bundle) as archive:
            files = [member for member in archive.infolist() if not member.is_dir()]
            expected_names = {name(i) for i in PINS} | {"__MACOSX/._" + name(i) for i in PINS}
            if len(files) != len(expected_names) or {m.filename for m in files} != expected_names:
                raise ValueError("Unexpected archive member inventory")
            if sum(m.file_size for m in files) > MAX_BYTES or archive.testzip() is not None:
                raise ValueError("Archive size or CRC failure")
            for i, pin in PINS.items():
                meta = archive.read("__MACOSX/._" + name(i))
                if not meta.startswith(b"\x00\x05\x16\x07\x00\x02\x00\x00") or sha(meta) != APPLEDOUBLE_SHA256:
                    raise ValueError("Unexpected AppleDouble metadata")
                receipt["metadata"].append(dict(name="__MACOSX/._" + name(i), sha256=sha(meta)))
                data = archive.read(name(i))
                if sha(data) != pin:
                    raise ValueError("Unexpected patch digest: " + name(i))
                (out / name(i)).write_bytes(data)
                if i in PREVIOUS and sha((known / name(PREVIOUS[i])).read_bytes()) != pin:
                    raise ValueError("Known patch does not match updated bundle: " + name(i))
            for i, pin in PINS.items():
                patch = out / name(i)
                row = dict(name=name(i), sha256=pin, status="BLOCKED")
                receipt["entries"].append(row)
                if i in PREVIOUS:
                    row["status"] = "EXACT_PREVIOUS_BASELINE_PATCH"
                    row["previous"] = name(PREVIOUS[i])
                    continue
                if i == 10:
                    adjusted = adjust_pattern_context(root, patch.read_bytes())
                    patch = out / (name(i) + ".context-adjusted.diff")
                    patch.write_bytes(adjusted)
                    row["adjusted_sha256"] = sha(adjusted)
                git(root, ["apply", "--check", str(patch)], out / (name(i) + ".check.log"))
                git(root, ["apply", str(patch)], out / (name(i) + ".apply.log"))
                git(root, ["apply", "--reverse", "--check", str(patch)],
                    out / (name(i) + ".reverse-check.log"))
                row["status"] = "APPLIED_CONTEXT_ONLY" if i == 10 else "APPLIED_EXACT"
        git(root, ["add", "-N", "."])
        (out / "qtsvg-complete.diff").write_bytes(git(root, ["diff", "--binary", "HEAD"]))
        receipt["status"] = "COMPLETE_BUNDLE_SOURCE_APPLIED"
    except (OSError, ValueError, subprocess.SubprocessError, zipfile.BadZipFile) as exc:
        receipt["error"] = str(exc)
    finally:
        (out / "svg-bundle-review.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    return 0 if receipt["status"] == "COMPLETE_BUNDLE_SOURCE_APPLIED" else 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("source", "known", "output"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    raise SystemExit(apply_bundle(args.source.resolve(), args.known.resolve(), args.output.resolve()))
