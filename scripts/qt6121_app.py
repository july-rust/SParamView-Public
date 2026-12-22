"""Native, restore-only Qt 6.12.1 application qualification."""
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

import qt6121


def check_outputs(folder):
    for name in ("screen", "graph"):
        with (folder / f"SParamView_{name}.png").open("rb") as f:
            if f.read(8) != b"\x89PNG\r\n\x1a\n":
                raise ValueError("Invalid PNG: " + name)
    with zipfile.ZipFile(folder / "SParamView_sample.xlsx") as book:
        if book.testzip() or "xl/workbook.xml" not in book.namelist():
            raise ValueError("Invalid workbook")
    if not (folder / "roundtrip.siproject").stat().st_size:
        raise ValueError("Empty project")


# v1.4.10, run 50721453756. Timings are observations on hosted runners.
METRICS = ["analysis_ms", "cache_open_ms", "cursor_30_moves_ms", "heartbeat_max_gap_ms"]
BASELINE = {
    "windows-x64": ("windows", 465.2603, 125.4045, 9.7724, 7),
    "windows-arm64": ("offscreen", 462.4278, 136.1934, 9.2886, 7),
    "macos-arm64": ("cocoa", 503.726625, 128.088208, 9.765291, 9),
}


def regress(target, build, out, mac):
    subprocess.run(["ctest", "--test-dir", build, "--output-on-failure",
                    "--no-tests=error", "-R",
                    "^(channel_common_core|channel_(eye|ild|icn)_numerics|core|"
                    "algorithm_boundary_regressions|golden_touchstone_numerics|"
                    "bidirectional_direction_delta|mapping_and_sign|termination_circuits|"
                    "tdr_cache_invariants|qt_workers_and_labels)$"], check=True)

    def run(name, *args):
        subprocess.run([build / (name if mac else name + ".exe"), *args],
                       check=True, timeout=240)

    run("si_open_tests", build / "fallback", "fallback")
    run("si_open_tests", build / "detection", "signaltype")
    run("si_workspace_tests", Path("examples/demo.siproject").resolve(),
        build / "workspace", *(("1440", "900") if mac else ("1366", "768")))
    platform, *reference = BASELINE[target]
    os.environ["QT_QPA_PLATFORM"] = platform
    nav = build / "navigation"
    run("si_navigation_tests", nav)
    record = nav / "benchmark.json"
    data = json.loads(record.read_text(encoding="utf-8"))
    if data["qt_platform"] != platform or not data["benchmark_font_registered"]:
        raise ValueError("Navigation platform or font mismatch")
    comparison = {}
    for key, previous in zip(METRICS, reference, strict=True):
        current = data[key]
        if not math.isfinite(current) or current < 0:
            raise ValueError(key)
        comparison[key] = {"6.8.5": previous, "6.12.1": current,
                           "delta_pct": round(100 * (current / previous - 1), 2)}
    shutil.copy(record, out)
    report = json.dumps(dict(target=target, qpa=platform, metrics=comparison))
    (out / "comparison.json").write_text(report, encoding="utf-8")
    print("039_07", report, flush=True)


def qualify(target):
    work = Path(os.environ["RUNNER_TEMP"]) / "qt6121"
    qt6121.resolve("restore", target, work)
    os.environ.pop("GH_TOKEN", None)
    sdk = work / "verified/sdk"
    mac = target == "macos-arm64"
    build = Path("build-6121").resolve()
    args = ["cmake", "-S", ".", "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_PREFIX_PATH={sdk.as_posix()}", f"-DQt6_DIR={sdk.as_posix()}/lib/cmake/Qt6",
            f"-DCMAKE_PROJECT_SParamView_INCLUDE={Path('cmake/Qt6121.cmake').resolve()}"]
    args += ["-DCMAKE_OSX_ARCHITECTURES=arm64"] if mac else ["-DCMAKE_CXX_COMPILER=cl"]
    subprocess.run(args, check=True)
    subprocess.run(["cmake", "--build", build, "--parallel", "3", "--target",
                    "SParamView", "si_channel_gui_tests", "si_header_ui_tests",
                    "si_channel_core_tests", "si_ild_tests", "si_icn_tests", "si_eye_tests",
                    "si_tests", "si_algorithm_regression_tests", "si_golden_tests",
                    "si_direction_tests", "si_mapping_tests", "si_termination_tests",
                    "si_performance_tests", "si_qt_tests", "si_open_tests",
                    "si_workspace_tests", "si_navigation_tests"], check=True)
    exe = build / ("SParamView" if mac else "SParamView.exe")
    if mac:
        if qt6121.output("lipo", "-archs", exe) != "arm64":
            raise ValueError("Wrong application architecture")
        os.environ["DYLD_FRAMEWORK_PATH"] = str(sdk / "lib")
    else:
        with exe.open("rb") as f:
            f.seek(60)
            f.seek(int.from_bytes(f.read(4), "little"))
            expected = 0x8664 if target == "windows-x64" else 0xaa64
            if f.read(6) != b"PE\0\0" + expected.to_bytes(2, "little"):
                raise ValueError("Wrong application architecture")
        os.environ["PATH"] = str(sdk / "bin") + os.pathsep + os.environ["PATH"]
    os.environ["QT_PLUGIN_PATH"] = str(sdk / "plugins")
    os.environ["QT_QPA_PLATFORM"] = "cocoa" if mac else "windows"
    shutil.copy("assets/fonts/NanumGothic-Regular.ttf", build / "fonts")
    out = build / "smoke"
    out.mkdir()
    subprocess.run([exe, "--selftest", Path("examples").resolve(), out], check=True, timeout=240)
    check_outputs(out)
    for test in ("si_channel_gui_tests", "si_header_ui_tests"):
        subprocess.run([build / (test if mac else test + ".exe")], check=True, timeout=120)
    regress(target, build, out, mac)
    print("PASS", target, "application SHA256", hashlib.sha256(exe.read_bytes()).hexdigest())


if __name__ == "__main__":
    qualify(os.environ["TARGET"])
