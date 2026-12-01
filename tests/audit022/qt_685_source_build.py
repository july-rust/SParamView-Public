"""Build an isolated, scoped Qt 6.8.5 Linux regression SDK; never release it.

The source trial must have completed and all eighteen patch rows must be
accounted for. This is not an exhaustive CVE assessment, or a final SDK.
"""
import argparse
import csv
import hashlib
import json
import os
import pathlib
import platform
import subprocess
import sys

from qt_security_patch_trial import PATCHES, digest
from qt_685_patch_feasibility import PATCH_SHA256, SOURCE_COMMITS

ALLOWED = {"APPLIED_TO_TRIAL_SOURCE", "CONTEXT_ADJUSTED_TRIAL_SOURCE",
           "APPLIED_AFTER_OFFICIAL_PREREQUISITE",
           "REVERSE_CONTEXT_MATCH_REVIEW_REQUIRED",
           "REVIEWED_EXISTING_FIX_TEST_PENDING"}

def checked(args, cwd, out, name, env):
    command = [str(arg) for arg in args]
    with (out / (name + ".log")).open("w", encoding="utf-8") as log:
        log.write(json.dumps(command) + "\n")
        log.flush()
        subprocess.run(command, cwd=cwd, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True, timeout=7200)

def validate_source(src, out):
    with (out / "results.csv").open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != len(PATCHES):
        raise ValueError("Incomplete source trial")
    for row, (module, name), expected in zip(rows, PATCHES, PATCH_SHA256, strict=True):
        if ((row["module"], row["patch"], row["sha256"]) != (module, name, expected)
                or row["status"] not in ALLOWED or digest(out / name) != expected):
            raise ValueError("Unresolved or changed source patch: " + name)
    for module, commit in SOURCE_COMMITS.items():
        actual = subprocess.check_output(["git", "rev-parse", "HEAD"],
                                         cwd=src / module, text=True).strip()
        if actual != commit:
            raise ValueError("Source commit mismatch")
        # Include additions from the applied upstream patches in provenance.
        subprocess.run(["git", "add", "-N", "."], cwd=src / module, check=True)
        diff = subprocess.check_output(["git", "diff", "--binary", "HEAD"], cwd=src / module)
        (out / (module + "-build-source.diff")).write_bytes(diff)
    return rows

def build(src, out, work, app):
    if sys.platform != "linux" or platform.machine() != "x86_64":
        raise ValueError("This diagnostic requires native Linux x86_64")
    rows = validate_source(src, out)
    work.mkdir(parents=True, exist_ok=False)
    sdk, base, svg, product = (work / name for name in ("sdk", "base", "svg", "app"))
    base.mkdir()
    svg.mkdir()
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(("QT_", "QML", "SPARAMVIEW_")) and k not in
           ("CMAKE_PREFIX_PATH", "LD_LIBRARY_PATH")}
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["CMAKE_BUILD_PARALLEL_LEVEL"] = "2"
    checked(["cmake", "--version"], work, out, "cmake-version", env)
    checked(["c++", "--version"], work, out, "compiler-version", env)
    checked([src / "qtbase" / "configure", "-prefix", sdk, "-opensource", "-confirm-license",
             "-release", "-shared", "-nomake", "examples", "-make", "tests",
             "--", "-DQT_BUILD_TESTS_BY_DEFAULT=OFF"], base, out, "qtbase-configure", env)
    checked(["cmake", "--build", base, "--parallel", "2"], work, out, "qtbase-build", env)
    checked(["cmake", "--install", base], work, out, "qtbase-install", env)
    checked(["cmake", "--build", base, "--target", "tst_qtextmarkdownimporter",
             "tst_qdom", "--parallel", "2"], work, out, "qtbase-regression-build", env)
    checked(["ctest", "--test-dir", base, "--output-on-failure", "--no-tests=error",
             "-R", "^(tst_qtextmarkdownimporter|tst_qdom)$",
             "--output-junit", out / "qtbase-regressions.xml"], work, out,
            "qtbase-regression", env)
    checked([sdk / "bin" / "qt-configure-module", src / "qtsvg",
             "--", "-DQT_BUILD_TESTS=ON", "-DQT_BUILD_TESTS_BY_DEFAULT=OFF",
             "-DQT_BUILD_EXAMPLES=OFF"], svg, out, "qtsvg-configure", env)
    checked(["cmake", "--build", svg, "--parallel", "2"], work, out, "qtsvg-build", env)
    checked(["cmake", "--install", svg], work, out, "qtsvg-install", env)
    checked(["cmake", "--build", svg, "--target", "tst_qsvgrenderer", "--parallel", "2"],
            work, out, "qtsvg-regression-build", env)
    checked(["ctest", "--test-dir", svg, "--output-on-failure", "--no-tests=error",
             "-R", "^tst_qsvgrenderer$", "--output-junit", out / "qtsvg-regressions.xml"],
            work, out, "qtsvg-regression", env)
    # Require both actual base tests, rather than accepting a regex matching just one.
    import xml.etree.ElementTree as ET
    for name, expected in (("qtbase-regressions.xml", {"tst_qtextmarkdownimporter", "tst_qdom"}),
                           ("qtsvg-regressions.xml", {"tst_qsvgrenderer"})):
        tests = ET.parse(out / name).findall(".//testcase")
        if {x.get("name") for x in tests} != expected:
            raise ValueError("Upstream test set differs: " + name)
        if any(x.find("failure") is not None or x.find("skipped") is not None for x in tests):
            raise ValueError("Upstream test failed or skipped: " + name)
    checked(["cmake", "-S", app, "-B", product, "-G", "Ninja",
             "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_PREFIX_PATH=" + str(sdk),
             "-DQt6_DIR=" + str(sdk / "lib/cmake/Qt6")], work, out, "app-configure", env)
    checked(["cmake", "--build", product, "--parallel", "2"], work, out, "app-build", env)
    checked(["ctest", "--test-dir", product, "--output-on-failure", "--no-tests=error",
             "--output-junit", out / "app-regressions.xml"], work, out, "app-regression", env)
    checked(["ldd", product / "SParamView"], work, out, "app-runtime", env)
    for module in ("Core", "Gui", "Widgets", "Svg"):
        lib = sdk / "lib" / ("libQt6" + module + ".so.6")
        if not lib.is_file():
            raise ValueError("Missing built shared module " + module)
    linked = (out / "app-runtime.log").read_text()
    for module in ("Core", "Gui", "Widgets"):
        if not any("libQt6" + module + ".so.6" in line and str(sdk) in line
                   for line in linked.splitlines()):
            raise ValueError("Application is not linked to trial SDK: " + module)
    with (out / "sdk-runtime-sha256.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(("relative_path", "bytes", "sha256"))
        for p in sorted(sdk.rglob("*")):
            if p.is_file() and not p.is_symlink() and (".so" in p.name or p.parent.name == "bin"):
                writer.writerow((str(p.relative_to(sdk)), p.stat().st_size, digest(p)))
    (out / "linux-build-scope.json").write_text(json.dumps(
        dict(status="SCOPED_LINUX_BUILD_AND_REGRESSION_PASS",
             machine=platform.machine(), patches=len(rows),
             scope="Qtbase/qtsvg trial shared build, named upstream regressions and "
                   "SParamView CTest only. No full security closure, native release "
                   "platforms, LGPL delivery or publication qualification."),
        indent=2) + "\n", encoding="utf-8")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "evidence", "work"):
        parser.add_argument(name, type=pathlib.Path)
    parser.add_argument("--app", type=pathlib.Path, required=True)
    args = parser.parse_args()
    build(args.source.resolve(), args.evidence.resolve(),
          args.work.resolve(), args.app.resolve())
