"""Diagnostic of public Qt 6.8.5 source; not a security or release receipt.

Preserve the original 6.8.3 trial and exact #748 patch hashes. For the
official LGPL tag, test forward application and reverse-context matching;
never force, discard failed hunks, or claim a vulnerability is fixed from
a textual match. Retain all patch bytes and failed public source contexts.
"""
import argparse
import contextlib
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
SOURCE_COMMITS = {
    "qtbase": "feb9556bde250306b5a1157aaccb76106844909e",
    "qtsvg": "8a5de5f011591918891e506244725347aa9c1ab4",
}
SOURCE_TREES = {
    "qtbase": "dd949afb236e85a6659edd65cfa3af10dd98c7df",
    "qtsvg": "c9c5afce6bdf5123b4b0abfc9fad3e167480d9c0",
}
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
    run(["git", "config", "core.autocrlf", "false"], cwd=root)
    run(["git", "config", "core.longpaths", "true"], cwd=root)
    run(["git", "fetch", "--depth=1", "--no-tags", url, ref + ":" + ref], cwd=root)
    commit = run(["git", "rev-parse", ref + "^{commit}"], cwd=root).stdout.decode().strip()
    if commit != refs.get(ref + "^{}", refs[ref]) or commit != SOURCE_COMMITS[module]:
        raise ValueError("Official source tag changed during fetch")
    run(["git", "checkout", "--detach", commit], cwd=root)
    tree = run(["git", "rev-parse", "HEAD^{tree}"], cwd=root).stdout.decode().strip()
    if tree != SOURCE_TREES[module]:
        raise ValueError("Official source tree differs from #749")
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

# Adapt only the exact reviewed conflict files from #749. These are
# context adjustments, not independent security fixes. All upstream
# changed lines and all other hunks (including tests) remain required.
CONTEXT_ADAPTATIONS = {
    "CVE-2026-19248-qtbase-6.8.diff": (
        "src/xml/dom/qdom.cpp",
        "71bb5e2883070ba248cae20998209e0f8d2380725bb007c89971ea4f55b64feb",
        "c3a8d2ccaa7d1e827f291caec044dc0d287ec8b984e572b990cb062fb5b8797f",
        (("     }\n }\n \ndiff --git a/tests/auto/xml/dom/qdom/tst_qdom.cpp",
          "     }\n     first = nullptr;\n     last = nullptr;\n }\n \ndiff --git a/tests/auto/xml/dom/qdom/tst_qdom.cpp"),),
    ),
    "CVE-2026-82292-qtbase-6.8.diff": (
        "src/xml/dom/qdomhelpers.cpp",
        "39759e32ad6d65dbc85864f18fa3bef693db90570fc0137918d103e1252fcf4c",
        "74555ea784fcea43ea575f04271d4b0083a034b683462345e52d0a1e3baf280e",
        (("     node->appendChild(n.get());\n \n@@",
          "     node->appendChild(n.get());\n     Q_UNUSED(n.release());\n@@"),),
    ),
    "CVE-2026-8168-qtsvg-6.8-0002.diff": (
        "src/svg/qsvgtinydocument.cpp",
        "5454c504101d18beefdd66efbebfb6663c9d6c75754e09c6592e755e36915027",
        "ff0b95142ea55e86272d0da909dc125a374de5c34bd25b94a2e6087b97843520",
        (("-    = default;\n+{\n", " {\n"),
         ("+        releaseDescendants();\n+}\n",
          "+        releaseDescendants();\n }\n")),
    ),
}


def adapt_reviewed_context(name, root, patch, out):
    relative, pre_hash, post_hash, replacements = CONTEXT_ADAPTATIONS[name]
    source = root / relative
    if digest(source) != pre_hash:
        raise ValueError("Conflict source differs from reviewed #749 bytes")
    data = patch.read_bytes().decode("utf-8")
    for old, new in replacements:
        if data.count(old) != 1:
            raise ValueError("Reviewed patch context is not unique")
        data = data.replace(old, new)
    adjusted = out / (name + ".context-adjusted.diff")
    adjusted.write_bytes(data.encode("utf-8"))
    check = run(["git", "apply", "--recount", "--check", str(adjusted)],
                cwd=root, check=False)
    (out / (name + ".adjusted-check.log")).write_bytes(check.stdout)
    if check.returncode:
        retain_conflict(root, out / "adjusted-failed-context" / name, check.stdout)
        return False
    run(["git", "apply", "--recount", str(adjusted)], cwd=root)
    if digest(source) != post_hash:
        raise ValueError("Adjusted source differs from locally checked result")
    (out / (name + ".adjusted-receipt.json")).write_text(json.dumps(
        dict(original_patch_sha256=digest(patch), adjusted_patch_sha256=digest(adjusted),
             reviewed_source_sha256=pre_hash, resulting_source_sha256=post_hash,
             scope="full patch applied, no runtime or CVE closure"), indent=2) + "\n",
        encoding="utf-8")
    return True



# Exact public upstream prerequisite, not a locally invented ownership change.
# https://github.com/qt/qtsvg/commit/0fda81b3b25c5946b34c7e34658097dcda8ab9a0
SVG_PREREQUISITE = "0fda81b3b25c5946b34c7e34658097dcda8ab9a0"
SVG_PREREQUISITE_PATCH_SHA = "db44cff3744c5607121a9d81403f856fa55da203a91275d651271717c01dbdaa"
SVG_STYLE_BEFORE = "fcdcd5a803c8258e1234130c2a437f7c59b706639d5a7a76201bc43caffab145"
SVG_STYLE_AFTER_PREREQ = "b61491ae9de98d5c3eb6b2f93cb9e00f911dfc12d421fb9b79c99fa458e462e9"
SVG_STYLE_AFTER_SECURITY = "5658aadbf4265d712db22d2b7d01b07db0b1ac79a7326ca2b5d0e8977e0b941b"
MARKDOWN_SOURCE_HASHES = {
    "src/gui/text/qtextmarkdownimporter.cpp": "8cf64d4a5cad9dd37c060d869e9b25d341930e494a0e97fc0f33e154a182d50f",
    "tests/auto/gui/text/qtextmarkdownimporter/tst_qtextmarkdownimporter.cpp": "6b4f03f0f32cecd3aec661d5548929218f819b7928ea7ce810646ccff3271a93",
}
MARKDOWN_TEST_BLOBS = {
    "front-marker-malformed1.md": "8923d750a507b2a0a06f09e7276d6b85468f937b",
    "front-marker-malformed2.md": "1c0329147515a85930994bb551131bba685ef70b",
    "front-marker-malformed3.md": "96217049ef451a5e46b350d93734e63f5d00308f",
    "oss-fuzz-42533775.md": "04ff53a18ffe75e4d30d2a01db690f56146e30ad",
    "yaml.md": "41303a01871a0685079dc04a2a6b41059a45bc33",
    "yaml-only.md": "1eff4db37f0a7f5638902dcbe4e564a9cf18eedc",
}

def apply_svg_prerequisite(root, out):
    source = root / "src/svg/qsvgstyle_p.h"
    prerequisite = pathlib.Path(__file__).with_name("qt_svg_prerequisite_0fda81b3.diff")
    if digest(source) != SVG_STYLE_BEFORE or digest(prerequisite) != SVG_PREREQUISITE_PATCH_SHA:
        raise ValueError("SVG prerequisite/source differs from independently reviewed bytes")
    (out / prerequisite.name).write_bytes(prerequisite.read_bytes())
    run(["git", "apply", "--check", str(prerequisite)], cwd=root)
    run(["git", "apply", str(prerequisite)], cwd=root)
    if digest(source) != SVG_STYLE_AFTER_PREREQ:
        raise ValueError("SVG prerequisite output differs from local apply")
    (out / "svg-prerequisite.json").write_text(json.dumps(
        dict(upstream_commit=SVG_PREREQUISITE, patch_sha256=SVG_PREREQUISITE_PATCH_SHA,
             input_sha256=SVG_STYLE_BEFORE, output_sha256=SVG_STYLE_AFTER_PREREQ,
             scope="exact upstream prerequisite applied; runtime tests pending"),
        indent=2) + "\n", encoding="utf-8")

def reviewed_markdown_existing_fix(root, out):
    for relative, expected in MARKDOWN_SOURCE_HASHES.items():
        if digest(root / relative) != expected:
            raise ValueError("Markdown reviewed source differs: " + relative)
    tests = root / "tests/auto/gui/text/qtextmarkdownimporter/data"
    for filename, expected in MARKDOWN_TEST_BLOBS.items():
        actual = run(["git", "hash-object", "--no-filters", str(tests / filename)],
                     cwd=root).stdout.decode().strip()
        if actual != expected:
            raise ValueError("Markdown fixture differs: " + filename)
    (out / "markdown-existing-fix.json").write_text(json.dumps(
        dict(source_sha256=MARKDOWN_SOURCE_HASHES, fixture_git_blobs=MARKDOWN_TEST_BLOBS,
             scope="reviewed existing source and original malformed-input fixtures; "
                   "CRLF test generates CRLF in memory; actual upstream tests required"),
        indent=2) + "\n", encoding="utf-8")
    return True

def trial(out, source_root=None):
    out.mkdir(parents=True, exist_ok=False)
    (out / "scope.txt").write_text(
        "Public source trial only. Reverse context match is not proof of security closure. "
        "This step does not build a runtime; no publication or OS support changes. "
        "Full advisory inventory, manual review, actual source build and three-platform "
        "qualification remain mandatory.\n", encoding="utf-8")
    failed = False
    if source_root is not None:
        source_root.mkdir(parents=True, exist_ok=False)
    workspace = (contextlib.nullcontext(source_root) if source_root is not None
                 else tempfile.TemporaryDirectory(prefix="qt685-trial-"))
    with workspace as temp:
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
                    if name == "CVE-2026-8168-qtsvg-6.8-0001.diff":
                        apply_svg_prerequisite(root, out)
                    forward = run(["git", "apply", "--check", str(patch)], cwd=root, check=False)
                    (out / (name + ".forward.log")).write_bytes(forward.stdout)
                    if forward.returncode == 0:
                        run(["git", "apply", str(patch)], cwd=root)
                        row["status"] = "APPLIED_TO_TRIAL_SOURCE"
                        if name == "CVE-2026-8168-qtsvg-6.8-0001.diff":
                            if digest(root / "src/svg/qsvgstyle_p.h") != SVG_STYLE_AFTER_SECURITY:
                                raise ValueError("SVG security output differs from local apply")
                            row["status"] = "APPLIED_AFTER_OFFICIAL_PREREQUISITE"
                    else:
                        reverse = run(["git", "apply", "--check", "--reverse", str(patch)],
                                      cwd=root, check=False)
                        (out / (name + ".reverse.log")).write_bytes(reverse.stdout)
                        if reverse.returncode == 0:
                            row["status"] = "REVERSE_CONTEXT_MATCH_REVIEW_REQUIRED"
                        else:
                            retain_conflict(root, out / "failed-context" / name, forward.stdout)
                            if name == "CVE-2025-3512-qtbase-6.8.diff" and reviewed_markdown_existing_fix(root, out):
                                row["status"] = "REVIEWED_EXISTING_FIX_TEST_PENDING"
                            elif name in CONTEXT_ADAPTATIONS and adapt_reviewed_context(name, root, patch, out):
                                row["status"] = "CONTEXT_ADJUSTED_TRIAL_SOURCE"
                            else:
                                failed = True
                except (OSError, ValueError, subprocess.SubprocessError) as error:
                    (out / (name + ".error.txt")).write_text(str(error) + "\n", encoding="utf-8")
                    row["status"] = "BLOCKED_OR_FAILED"
                    failed = True
                writer.writerow(row)
                report.flush()
        for module in ("qtbase", "qtsvg"):
            (out / (module + "-trial.diff")).write_bytes(run(
                ["git", "diff", "--binary", "HEAD"], cwd=work / module).stdout)
    return 1 if failed else 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--source-root", type=pathlib.Path)
    args = parser.parse_args()
    raise SystemExit(trial(args.output.resolve(),
                           args.source_root.resolve() if args.source_root else None))
