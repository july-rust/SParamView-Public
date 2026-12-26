"""Qualify disposable Qt 6.12.1 packages using the already tested native build."""
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

from qt6121 import digest, output, verify, VERSION
from qt6121_source import ASSET, install
from qt6121_app import check_outputs


def run(*args, **kwargs):
    subprocess.run(args, check=True, timeout=300, **kwargs)


def inventory(root):
    result = {}
    for p in sorted(root.rglob("*")):
        name = p.relative_to(root).as_posix()
        if p.is_symlink():
            p.resolve(strict=True).relative_to(root.resolve())
            result[name] = "link:" + os.readlink(p)
        elif p.is_file():
            result[name] = digest(p)
    return result


def resources(res, receipt):
    res.mkdir(parents=True, exist_ok=True)
    for name in ("LICENSE", "COPYRIGHT.txt", "README_FIRST.txt"):
        shutil.copy(name, res)
    for name in ("examples", "docs/images"):
        shutil.copytree(name, res / name)
    for guide in Path("docs").glob("USER_GUIDE_*.md"):
        shutil.copy(guide, res / "docs")
    themes = res / "Themes"
    themes.mkdir()
    for name in ("Light.ini", "Graphite.ini", "Navy.ini", "Forest.ini"):
        shutil.copyfile(Path("assets/themes") / name, themes / name)
    third = res / "third_party"
    third.mkdir()
    shutil.copy("third_party/NanumGothic-OFL.txt", third)
    shutil.copy("assets/fonts/NotoSansJP-OFL.txt", third)
    sha = install(third, receipt)
    notice = f"""SParamView (MIT, see ../LICENSE) uses Qt Base and Qt SVG {VERSION}.
Copyright The Qt Company Ltd. and contributors. Qt is dynamically linked.
See Qt-LICENSES/LGPL-3.0-only.txt, GPL-3.0-only.txt and module notices.
Modification, relinking and reverse engineering for debugging changes to
LGPL components are permitted. Replace compatible DLLs and plugins beside
the executable or frameworks and plugins in Contents/Frameworks and
Contents/PlugIns in a writable copy. After changes on macOS run
codesign --force --deep --sign - SParamView.app
Modified Qt source, patches and build instructions accompany these binaries
in the same Actions run (qt6121-source) or alongside public release assets
at https://github.com/july-rust/SParamView-Public/releases
{ASSET}
SHA-256 {sha}
See qt-sdk.json for the native toolchain and build flags.
NanumGothic (NAVER Corporation) and Noto Sans JP are under SIL OFL 1.1.
See NanumGothic-OFL.txt and NotoSansJP-OFL.txt.
Windows MSVC runtime redistribution is subject to Microsoft terms.
"""
    (third / "NOTICE.txt").write_text(notice, encoding="utf-8")
    (third / "qt-sdk.json").write_text(json.dumps(receipt, indent=2), encoding="utf-8")
    for name in ("docs/USER_GUIDE_EN.md", "docs/USER_GUIDE_KO.md", "examples/demo.siproject",
                 "third_party/Qt-LICENSES/LGPL-3.0-only.txt"):
        if not (res / name).stat().st_size:
            raise ValueError(name)


def windows(root, sdk, arch):
    import deploy_arm64_crt as crt
    exe = root / "SParamView.exe"
    env = dict(os.environ, PATH=str(sdk / "bin") + os.pathsep + os.environ["PATH"])
    run(sdk / "bin/windeployqt.exe", "--release", "--no-translations",
        "--no-system-dxc-compiler", "--no-compiler-runtime", "--no-opengl-sw", exe, env=env)
    (runtime,) = (Path(os.environ["VCToolsRedistDir"]) / arch).glob("Microsoft.VC*.CRT")
    if arch == "arm64":
        crt.deploy(runtime, root)
    else:
        for dll in runtime.glob("*.dll"):
            shutil.copy(dll, root)
    (root / "qt.conf").write_text("[Paths]\nPrefix=.\nPlugins=.\n", encoding="ascii")
    for name in ("Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "msvcp140.dll",
                 "vcruntime140.dll", "platforms/qwindows.dll", "imageformats/qsvg.dll"):
        if not (root / name).stat().st_size:
            raise ValueError(name)
    for p in root.rglob("*"):
        if p.suffix.lower() not in {".exe", ".dll"}:
            continue
        machine, deps = crt.inspect(p)
        if machine != (crt.ARM64 if arch == "arm64" else crt.X64):
            raise ValueError("Foreign binary: " + p.name)
        for dep in deps:
            if (dep.startswith("qt6") or crt.CRT_NAME.match(dep)) and not (root / dep).is_file():
                raise ValueError(f"{p.name} missing {dep}")


def macos(app, sdk):
    contents = app / "Contents"
    exe = contents / "MacOS/SParamView"
    version = re.search(r'project\(SParamView VERSION ([\d.]+)', Path("CMakeLists.txt").read_text())[1]
    info = dict(CFBundleExecutable="SParamView", CFBundleName="SParamView",
                CFBundleIdentifier="com.july.sparamview", CFBundlePackageType="APPL",
                CFBundleShortVersionString=version, CFBundleVersion=version,
                LSMinimumSystemVersion="15.0", NSHighResolutionCapable=True)
    (contents / "Info.plist").write_bytes(plistlib.dumps(info))
    # Stage the SVG plugin as an additional deployment input even when the
    # main executable does not link QtSvg directly. Sign after all edits.
    plugin = contents / "PlugIns/imageformats/libqsvg.dylib"
    plugin.parent.mkdir(parents=True)
    shutil.copy2(sdk / "plugins/imageformats/libqsvg.dylib", plugin)
    run(sdk / "bin/macdeployqt", app, "-always-overwrite", "-no-codesign",
        f"-executable={plugin}", f"-libpath={sdk / 'lib'}")
    svg = contents / "Frameworks/QtSvg.framework"
    if not svg.exists():
        source = sdk / "lib/QtSvg.framework/Versions/A"
        version_dir = svg / "Versions/A"
        version_dir.mkdir(parents=True)
        shutil.copy2(source / "QtSvg", version_dir)
        shutil.copytree(source / "Resources", version_dir / "Resources", symlinks=True)
        (svg / "Versions/Current").symlink_to("A")
        (svg / "Resources").symlink_to("Versions/Current/Resources")
        (svg / "QtSvg").symlink_to("Versions/Current/QtSvg")
    wanted = "@executable_path/../Frameworks"
    paths = re.findall(r"cmd LC_RPATH\s+cmdsize \d+\s+path (.+?) \(offset", output("otool", "-l", exe))
    for path in paths:
        if path != wanted:
            run("install_name_tool", "-delete_rpath", path, exe)
    if wanted not in paths:
        run("install_name_tool", "-add_rpath", wanted, exe)
    for name in ("PlugIns/platforms/libqcocoa.dylib", "PlugIns/imageformats/libqsvg.dylib",
                 "Frameworks/QtCore.framework/QtCore", "Frameworks/QtSvg.framework/QtSvg"):
        if not (contents / name).stat().st_size:
            raise ValueError(name)
    for p in contents.rglob("*"):
        if p.is_symlink() or not p.is_file():
            continue
        with p.open("rb") as f:
            magic = f.read(4)
        if magic not in (b"\xcf\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf"):
            continue
        if output("lipo", "-archs", p) != "arm64":
            raise ValueError(p)
        for line in output("otool", "-L", p).splitlines()[1:]:
            if not line.strip().startswith(("@", "/System/Library/", "/usr/lib/")):
                raise ValueError(line)
        commands = output("otool", "-l", p)
        for path in re.findall(r"cmd LC_RPATH\s+cmdsize \d+\s+path (.+?) \(offset", commands):
            if path.startswith("/"):
                run("install_name_tool", "-delete_rpath", path, p)
        if str(sdk) in output("otool", "-l", p):
            raise ValueError("SDK reference: " + p.name)
    run("codesign", "--force", "--deep", "--sign", "-", app)
    run("codesign", "--verify", "--deep", "--strict", app)


def exercise(root, expected, out, mac):
    if inventory(root) != expected:
        raise ValueError("Extracted package differs from staging")
    if mac:
        run("codesign", "--verify", "--deep", "--strict", root)
        exe = root / "Contents/MacOS/SParamView"
    else:
        exe = root / "SParamView.exe"
    env = {k: v for k, v in os.environ.items()
           if not k.upper().startswith(("QT", "DYLD", "QML", "CMAKE", "LD_"))}
    env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin" if mac else os.path.join(env["SYSTEMROOT"], "System32")
    env["QT_QPA_PLATFORM"] = "cocoa" if mac else "windows"
    if mac:
        contents = root / "Contents"
        # Check the deployed plugin and its QtSvg dependency in a fresh loader.
        probe = dict(env, DYLD_FRAMEWORK_PATH=str(contents / "Frameworks"))
        run(sys.executable, "-I", "-c", "import ctypes,sys; ctypes.CDLL(sys.argv[1])",
            contents / "PlugIns/imageformats/libqsvg.dylib", env=probe)
    out.mkdir()
    run(exe, "--selftest", "@packaged", out, cwd=out, env=env)
    check_outputs(out)
    if inventory(root) != expected:
        raise ValueError("Selftest changed packaged files")
    print("PASS isolated", out.name, len(expected), "entries", flush=True)


def qualify(target):
    mac = target == "macos-arm64"
    build = Path("build-6121").resolve()
    work = Path(os.environ["RUNNER_TEMP"]) / "qt6121"
    sdk = work / "verified/sdk"
    receipt = json.loads((sdk.parent / "receipt.json").read_text())
    receipt.pop("files")
    dest = build / "packages"
    dest.mkdir()
    base = dest / ("SParamView-Qt-" + VERSION + "-" + target)
    archive = Path(str(base) + ".zip")
    with tempfile.TemporaryDirectory(dir=work) as tmp:
        area = Path(tmp).resolve()
        stage = area / "stage"
        root = stage / ("SParamView.app" if mac else "SParamView")
        binary = root / "Contents/MacOS" if mac else root
        binary.mkdir(parents=True)
        shutil.copy(build / ("SParamView" if mac else "SParamView.exe"), binary)
        if mac:
            shutil.copytree(build / "fonts", root / "Contents/Resources/fonts")
            (binary / "fonts").symlink_to("../Resources/fonts")
        else:
            shutil.copytree(build / "fonts", binary / "fonts")
        resources(root / "Contents/Resources" if mac else root, receipt)
        if mac:
            macos(root, sdk)
            run("ditto", "-c", "-k", "--keepParent", root, archive)
        else:
            windows(root, sdk, target.split("-")[1])
            shutil.make_archive(str(base), "zip", stage, root.name)
        expected = inventory(root)
        hashes = {archive.name: digest(archive)}
        shutil.rmtree(stage)
        sdk.rename(work / "disabled-sdk")
        extracted = area / "ZIP test"
        if mac:
            run("ditto", "-x", "-k", archive, extracted)
        else:
            with zipfile.ZipFile(archive) as z:
                z.extractall(extracted)
        exercise(extracted / root.name, expected, build / "smoke/zip", mac)
        if mac:
            dmg = Path(str(base) + ".dmg")
            run("hdiutil", "create", "-volname", "SParamView", "-srcfolder", extracted,
                "-format", "UDZO", dmg)
            hashes[dmg.name] = digest(dmg)
            mount = area / "mount"
            mount.mkdir()
            run("hdiutil", "attach", dmg, "-readonly", "-nobrowse", "-mountpoint", mount)
            try:
                exercise(mount / root.name, expected, build / "smoke/dmg", mac)
            finally:
                run("hdiutil", "detach", mount)
        for name, sha in hashes.items():
            verify(dest / name, sha)
        report = dict(target=target, qt=VERSION, commit=os.environ["GITHUB_SHA"],
                      sdk_run=receipt["run"], archives=hashes, files=expected)
        (dest / "manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print("039_08", target, hashes)


if __name__ == "__main__":
    qualify(os.environ["TARGET"])
