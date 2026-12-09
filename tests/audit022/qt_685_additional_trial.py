"""Collect and trial additional official Qt 6.8 patches, not a release gate receipt.

All twelve official mirror SHA-256 pins were independently reconciled in
024_01. Context adaptations preserve the original production hunks and
upstream test additions; this is still a diagnostic, not runtime qualification.
"""
import argparse
import csv
import difflib
import hashlib
import re
import pathlib
import subprocess
from qt_685_patch_feasibility import run, retain_conflict
from qt_security_patch_trial import BASE, digest

PATCHES = [
    ("CVE-2026-116337-qtbase-6.8-0001.diff", "aa7965835e416126e42f98e05c97780d2f1d1926b34c937c07d6f62826045b9b"),
    ("CVE-2026-116337-qtbase-6.8-0002.diff", "f307349b325982cb068b45384b760e2e71a1a1789d4ef0b37d61eac39792f8be"),
    ("CVE-2026-107157-qtbase-6.8.diff", "7a971211f39e4e14e82b4b3f1c96401bd44c28326c3c5b5ea5d8f379d38ec869"),
    ("CVE-2026-105946-qtbase-6.8-0001.diff", "c87d428ff0f64f7ddbe8de06afccae0b6c71e506b2e1699b08ac890d6c51561c"),
    ("CVE-2026-105946-qtbase-6.8-0002.diff", "24385d704582d54adcf433bde23bf87e69f18b55cd9f9114a53af8fac3a0761d"),
    ("CVE-2026-105946-qtbase-6.8-0003.diff", "fc3c3d21b1f0234d6488e3d95f482e2ce464372fc7dfc15fde80b20632ccacfb"),
    ("CVE-2026-105943-qtbase-6.8.diff", "d255a9141bbd2e3f5d6aea970841bc20bce9c4a2c61e15e73e2cf22de309dc85"),
    ("CVE-2026-96432-qtbase-6.8.diff", "c90b493a7983be3ebfabaeb337496a693268843c7e52ec4727bfbadddca2d4ba"),
    ("CVE-2026-78253-qtbase-6.8.diff", "8a4f44fa40d4b46d0d2582652d84598f2ac55fcd4a53ecebc23ae5e381a3252a"),
    ("CVE-2026-16762-qtbase-6.8-0001.diff", "0ba2394f6933d8f0558c069b6fb2d9ed72d6d172875e0c2f04ae0060bd7f6b59"),
    ("CVE-2026-16762-qtbase-6.8-0002.diff", "5c4b3e31cfc14026ad01ef76fa9fa8a266ccd7aa8426d306b53b1f91771211af"),
    ("CVE-2026-11573-qtbase-6.8.diff", "ac6689afcb84a331dbffc82a0220ef7a8a59a88f3d0c32b6ce1c6841fa524974"),
]

# Exact source snapshots and expected adapted test bytes verified against
# Native #5 artifact 15563512389. No unreviewed fuzzy or partial application.
TEST_CONTEXTS = {
    "CVE-2026-116337-qtbase-6.8-0001.diff": (
        "tests/auto/network/access/qhttpnetworkreply/tst_qhttpnetworkreply.cpp",
        "4ef5286e481c71733eefabd96a6534407fe69481c6ae0fda52af3caf15d24032",
        "dac4c2cff88d9e6e947b2b68e2be503267ee1ef9e142538389d9df04ce912631",
        "    void parseEndOfHeader();",
        "    void statusLineSizeLimit();",
    ),
    "CVE-2026-116337-qtbase-6.8-0002.diff": (
        "tests/auto/network/access/qhttpnetworkreply/tst_qhttpnetworkreply.cpp",
        "dac4c2cff88d9e6e947b2b68e2be503267ee1ef9e142538389d9df04ce912631",
        "655ad7c7ff38cec5b62a0e95adb36e8bcef53887792c1960141951b74661aff3",
        "    void statusLineSizeLimit();",
        "    void headerSizeLimit_data();\n    void headerSizeLimit();",
    ),
    "CVE-2026-96432-qtbase-6.8.diff": (
        "tests/auto/network/access/qhttp2connection/tst_qhttp2connection.cpp",
        "5c12bae882544d4d3c6af6a538ddcb3bf7ae05057529ef5c0c0cefd2ed324da1",
        "ba1f82daa2e367afc7526ad61ec73a69935c42aabe4782b608d95afcf3bea541",
        "    void testCONTINUATIONFrame();",
        "    void pushPromiseOnStreamRemovedAfterRST_data();\n"
        "    void pushPromiseOnStreamRemovedAfterRST();",
    ),
}
DOM_CONTEXTS = {
    "src/xml/dom/qdom.cpp": "c3a8d2ccaa7d1e827f291caec044dc0d287ec8b984e572b990cb062fb5b8797f",
    "src/xml/dom/qdom_p.h": "6b9dff8178491ae50a2e9358757cbde00cba0c6433945101b049348e9ea1c529",
    "tests/auto/xml/dom/qdom/tst_qdom.cpp": "7c48e82af6a765d0f98627bfae2e5fdd661086cc7a32dddab0cbdb8fdbd2d4b4",
}

def apply_test_context(root, out, patch, name):
    path, pre, post, anchor, slots = TEST_CONTEXTS[name]
    source = root / path
    if digest(source) != pre:
        raise ValueError("Unexpected test preimage")
    before = source.read_bytes().decode("utf-8")
    original = patch.read_bytes().decode("utf-8")
    marker = "diff --git a/" + path + " b/" + path + "\n"
    if original.count(marker) != 1:
        raise ValueError("Unexpected upstream test patch structure")
    production, test = original.split(marker)
    expected_production = 2 if name == "CVE-2026-116337-qtbase-6.8-0002.diff" else 1
    if ("\ndiff --git " in test
            or production.count("\ndiff --git ") != expected_production
            or production.count("\ndiff --git a/src/") != expected_production):
        raise ValueError("Unexpected non-test patch structure")
    added = "\n".join(line[1:] for line in test.splitlines()
                      if line.startswith("+") and not line.startswith("+++"))
    body = added[added.index("\nvoid tst_") + 1:].strip("\n")
    mains = re.findall(r"(?m)^QTEST_MAIN\(.*\)$", before)
    if len(mains) != 1 or before.count(anchor + "\n") != 1:
        raise ValueError("Unexpected upstream test insertion anchor")
    after = before.replace(anchor + "\n", anchor + "\n" + slots + "\n", 1)
    after = after.replace(mains[0], body + "\n\n" + mains[0], 1)
    if hashlib.sha256(after.encode("utf-8")).hexdigest() != post:
        raise ValueError("Unexpected adapted test postimage")
    if not all(line in after for line in added.splitlines()):
        raise ValueError("Missing upstream regression additions")
    diff = "".join(difflib.unified_diff(
        before.splitlines(True), after.splitlines(True), "a/" + path, "b/" + path))
    adjusted = out / (name + ".context-adjusted.diff")
    # Keep all original production patch bytes verbatim.
    adjusted.write_bytes((production + diff).encode("utf-8"))
    run(["git", "apply", "--check", str(adjusted)], cwd=root)
    run(["git", "apply", str(adjusted)], cwd=root)
    if digest(source) != post:
        raise ValueError("Adapted test postimage differs after application")

def review_existing_dom(root, patch):
    # The exact observed source already contains iterative saveSubTree,
    # afterSave, the call-site changes and noCrashOnDeepNesting. The
    # saveSubTree loop has a later context change; do not reverse or overwrite.
    for path, expected in DOM_CONTEXTS.items():
        if digest(root / path) != expected:
            raise ValueError("Unexpected existing QDom source context: " + path)
    fixture = "tests/auto/xml/dom/qdom/testdata/deeply-nested.svg"
    raw = patch.read_bytes().decode("utf-8")
    marker = "diff --git a/" + fixture + " b/" + fixture + "\n"
    if raw.count(marker) != 1:
        raise ValueError("Unexpected upstream QDom fixture patch")
    section = raw.split(marker)[1].split("\ndiff --git ", 1)[0]
    expected_fixture = "".join(line[1:] + "\n" for line in section.splitlines()
                               if line.startswith("+") and not line.startswith("+++"))
    if (root / fixture).read_bytes() != expected_fixture.encode("utf-8"):
        raise ValueError("Existing QDom regression fixture differs")
    # Existing implementation disposition only. Actual regression execution
    # and complete runtime security qualification remain separate gates.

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
                if not expected or row["observed_sha256"] != expected:
                    raise ValueError("Official expected hash mismatch")
                if not patch.stat().st_size:
                    raise ValueError("Empty patch")
                forward = run(["git", "apply", "--check", str(patch)], cwd=root, check=False)
                (out / (name + ".forward.log")).write_bytes(forward.stdout)
                if forward.returncode == 0:
                    run(["git", "apply", str(patch)], cwd=root)
                    row["status"] = "APPLIED_DIAGNOSTIC_PIN_MATCH"
                else:
                    reverse = run(["git", "apply", "--check", "--reverse", str(patch)],
                                  cwd=root, check=False)
                    (out / (name + ".reverse.log")).write_bytes(reverse.stdout)
                    if reverse.returncode == 0:
                        row["status"] = "REVERSE_MATCH_REVIEW_REQUIRED"
                    else:
                        retain_conflict(root, out / "failed-context" / name, forward.stdout)
                        if name in TEST_CONTEXTS:
                            apply_test_context(root, out, patch, name)
                            row["status"] = "APPLIED_CONTEXT_ADJUSTED_TEST_ONLY"
                        elif name == "CVE-2026-11573-qtbase-6.8.diff":
                            review_existing_dom(root, patch)
                            row["status"] = "EXISTING_SOURCE_FIX_REGRESSION_REQUIRED"
                        else:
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
        "Diagnostic only: no runtime build or security closure. Existing fixes and reverse matches require runtime review.\n",
        encoding="utf-8")
    return 1 if blocked else 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    raise SystemExit(collect(args.source.resolve() / "qtbase", args.output.resolve()))
