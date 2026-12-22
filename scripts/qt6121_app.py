"""Native, restore-only Qt 6.12.1 application qualification."""
import hashlib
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
                    "SParamView", "si_channel_gui_tests", "si_header_ui_tests"], check=True)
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
    print("PASS", target, "application SHA256", hashlib.sha256(exe.read_bytes()).hexdigest())


if __name__ == "__main__":
    qualify(os.environ["TARGET"])
