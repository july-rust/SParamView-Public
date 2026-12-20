"""Native diagnostic source builds of the pinned Qt trial and additional patches.

No final package, release receipt or claim of exhaustive CVE remediation.
Only public inputs. Verify native compiler, deployment tools and app binaries.
"""
import argparse
import csv
import hashlib
import json
import os
import pathlib
import platform
import plistlib
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

from qt_685_source_build import checked, validate_source
from qt_security_patch_trial import digest
from qt_685_additional_trial import collect, PATCHES as ADDITIONAL_PATCHES, TEST_CONTEXTS
from qt_685_svg_bundle_review import apply_bundle

# Exact Linux #18 build diffs, normalized only for Git abbreviation width.
DIFFS = {
    "qtbase": "5a43f819b9fb5400efde933c1bc5146a6a38e1ef83f7a498043efe486fad606f",
    "qtsvg": "3af6ff1baa209f8af31895f1e99506367f6003370f574ae9b2d2bc84821d48c9",
}
ARCH = {"windows-x64": "amd64", "windows-arm64": "arm64", "macos-arm64": "arm64"}

def normalized_diff(path):
    return hashlib.sha256(re.sub(rb"(?m)^index [0-9a-f]+\.\.[0-9a-f]+(?= |$)",
                                 b"index <normalized>", path.read_bytes())).hexdigest()

def require_tests(path, expected=None, count=None):
    cases = ET.parse(path).findall(".//testcase")
    names = [x.get("name") for x in cases]
    if not cases or len(names) != len(set(names)):
        raise ValueError("Missing or duplicate tests: " + path.name)
    if expected is not None and set(names) != expected:
        raise ValueError("Wrong upstream test set: " + path.name)
    if count is not None and len(cases) != count:
        raise ValueError("Unexpected application test count: " + path.name)
    if any(x.find("failure") is not None or x.find("error") is not None
           or x.find("skipped") is not None for x in cases):
        raise ValueError("Failed or skipped test: " + path.name)
    return len(cases)

def run_app_regressions(product, app, work, out, env, windows):
    # Match existing release-3platform.yml's native Cocoa route, retaining
    # the exact four tests excluded from the offscreen CTest invocation.
    native = {
        "workspace_layout": ["si_workspace_tests", app / "examples/demo.siproject",
                             product / "workspace-test-macos", "1440", "900"],
        "navigation_responsiveness": ["si_navigation_tests", product / "navigation-test-macos"],
        "mapping_fallback_gui": ["si_open_tests", product / "open-test-macos", "fallback"],
        "signal_type_detection_gui": ["si_open_tests", product / "signal-type-test-macos", "signaltype"],
    } if not windows else {}
    manifest = subprocess.check_output(
        ["ctest", "--test-dir", str(product), "--show-only=json-v1"], env=env)
    (out / "app-test-manifest.json").write_bytes(manifest)
    names = [test["name"] for test in json.loads(manifest)["tests"]]
    expected_count = 98 if windows else 97
    if len(names) != expected_count or len(set(names)) != expected_count or not set(native) <= set(names):
        raise ValueError("Unexpected registered application test manifest")
    args = ["ctest", "--test-dir", product, "--output-on-failure", "--no-tests=error"]
    if native:
        args += ["-E", "^(" + "|".join(native) + ")$"]
    args += ["--output-junit", out / "app-regressions.xml"]
    checked(args, work, out, "app-regression", env)
    count = require_tests(out / "app-regressions.xml", expected=set(names) - set(native))
    if native:
        native_env = dict(env, QT_QPA_PLATFORM="cocoa")
        receipts = []
        for name, command in native.items():
            checked([product / command[0], *command[1:]], product, out,
                    "native-cocoa-" + name, native_env)
            receipts.append({"test": name, "status": "PASS", "platform": "cocoa",
                             "log": "native-cocoa-" + name + ".log"})
        (out / "native-cocoa-regressions.json").write_text(
            json.dumps(receipts, indent=2) + "\n", encoding="utf-8")
    if count + len(native) != expected_count:
        raise ValueError("Application test coverage mismatch")
    return expected_count


def pe(path, target, app):
    sys.path.insert(0, str(app / "scripts"))
    from verify_pe_machine import pe_info
    expected = 0xAA64 if target.endswith("arm64") else 0x8664
    actual = pe_info(path)["machine"]
    if actual != expected:
        raise ValueError(f"Non-native PE image: {path} {actual:#x}")
    return actual

def macho(path, minimum=None):
    arches = subprocess.check_output(["lipo", "-archs", str(path)], text=True).strip()
    if arches != "arm64":
        raise ValueError("Non-native Mach-O: " + str(path) + " " + arches)
    if minimum:
        loads = subprocess.check_output(["otool", "-l", str(path)], text=True)
        versions = re.findall(r"^\s+minos\s+([0-9.]+)", loads, re.M)
        if not versions:
            versions = re.findall(r"^\s+version\s+([0-9.]+)\s*\n\s+sdk", loads, re.M)
        if not versions or any(tuple(map(int, v.split(".")))[:2] > minimum for v in versions):
            raise ValueError("Deployment target missing or exceeds 12.0: " + str(path))
        return versions
    return []

def configure_qt_base(src, base, sdk, args, env, out, windows, log_name="qtbase-configure"):
    # Use the same explicit CMake options as the verified Linux configure
    # invocation; single-config Ninja, shared Release, no default test builds.
    flags = ["-DQT_INTERNAL_CALLED_FROM_CONFIGURE=TRUE", "-DBUILD_SHARED_LIBS=ON",
             "-DQT_BUILD_EXAMPLES=OFF", "-DQT_BUILD_TESTS=ON",
             "-DQT_BUILD_TESTS_BY_DEFAULT=OFF", "-DCMAKE_BUILD_TYPE=Release",
             "-DCMAKE_INSTALL_PREFIX=" + str(sdk), *args]
    checked(["cmake", "-S", src / "qtbase", "-B", base, "-G", "Ninja", *flags],
            base, out, log_name, env)

def sanitized_build_environment(source, windows):
    # Windows environment names are case-insensitive, but a plain Python
    # dictionary is not. Normalize only on Windows before copying or lookup.
    result = {}
    for key, value in source.items():
        upper = key.upper()
        if upper.startswith(("QT_", "QML", "SPARAMVIEW_", "DYLD_")) or upper in (
                "CMAKE_PREFIX_PATH", "LD_LIBRARY_PATH"):
            continue
        key = upper if windows else key
        if key in result and result[key] != value:
            raise ValueError("Conflicting environment variable: " + key)
        result[key] = value
    if windows and not result.get("SYSTEMROOT"):
        raise ValueError("Native Windows SYSTEMROOT is missing")
    return result


def build(target, src, out, work, app, sdk_only=False):
    windows = target.startswith("windows")
    machine = platform.machine().lower()
    if windows:
        if sys.platform != "win32" or machine not in (
                ("amd64", "x86_64") if target.endswith("x64") else ("arm64", "aarch64")):
            raise ValueError("Native Windows Python and OS required: " + machine)
        if os.environ.get("VSCMD_ARG_HOST_ARCH", "").lower() not in (
                ("x64", "amd64") if target.endswith("x64") else ("arm64",)):
            raise ValueError("Visual Studio host compiler is not native")
        if os.environ.get("VSCMD_ARG_TGT_ARCH", "").lower() not in (
                ("x64", "amd64") if target.endswith("x64") else ("arm64",)):
            raise ValueError("Visual Studio target compiler is not native")
    elif sys.platform != "darwin" or machine != "arm64":
        raise ValueError("Native macOS Apple Silicon required")
    rows = validate_source(src, out)
    for module, expected in DIFFS.items():
        if normalized_diff(out / (module + "-build-source.diff")) != expected:
            raise ValueError("Patched source differs from #18 Linux source: " + module)
    # Only after verifying the known 18-patch baseline, apply the 12
    # independently pinned additional patches to the very source built below.
    additional_out = out / "additional-patches"
    if collect(src / "qtbase", additional_out) != 0:
        raise ValueError("Additional QtBase patch integration failed")
    with (additional_out / "additional-results.csv").open(newline="", encoding="utf-8") as f:
        additional_rows = list(csv.DictReader(f))
    if len(additional_rows) != len(ADDITIONAL_PATCHES):
        raise ValueError("Incomplete additional patch evidence")
    for row, (name, expected) in zip(additional_rows, ADDITIONAL_PATCHES, strict=True):
        status = ("APPLIED_CONTEXT_ADJUSTED_TEST_ONLY" if name in TEST_CONTEXTS else
                  "EXISTING_SOURCE_FIX_REGRESSION_REQUIRED" if name == "CVE-2026-11573-qtbase-6.8.diff" else
                  "APPLIED_DIAGNOSTIC_PIN_MATCH")
        if (row["patch"], row["expected_sha256"], row["observed_sha256"], row["status"]) != (
                name, expected, expected, status):
            raise ValueError("Unexpected additional patch disposition: " + name)
        if digest(additional_out / name) != expected:
            raise ValueError("Additional patch bytes changed")
    combined_diffs = dict(DIFFS)
    combined_diffs["qtbase"] = normalized_diff(additional_out / "qtbase-additional-trial.diff")
    if combined_diffs["qtbase"] != "cd691f8ece069381aff62464a43e6bdd9e07f76f6aadf8c7cac7215bac5811fe":
        raise ValueError("Combined source differs from independently verified Native #7")
    svg_out = out / "svg-bundle-review"
    if apply_bundle(src / "qtsvg", out, svg_out) != 0:
        raise ValueError("Complete official SVG bundle application failed")
    combined_diffs["qtsvg"] = normalized_diff(svg_out / "qtsvg-complete.diff")
    if combined_diffs["qtsvg"] != "661726b8a30de6463a741f7263f5dad8a223083db6979d7c8422278451deb4d3":
        raise ValueError("Combined SVG source differs from Native #10")
    (out / "combined-source-provenance.json").write_text(json.dumps(
        dict(known_diff_sha256_normalized=DIFFS, combined_diff_sha256_normalized=combined_diffs,
             known_patch_rows=len(rows), additional_patch_rows=len(additional_rows), svg_new_patch_rows=5), indent=2) + "\n",
        encoding="utf-8")
    work.mkdir(parents=True, exist_ok=False)
    sdk, base, svg, product, stage = (work / n for n in ("sdk", "base", "svg", "app", "stage"))
    base.mkdir()
    svg.mkdir()
    env = sanitized_build_environment(os.environ, windows)
    env["CMAKE_BUILD_PARALLEL_LEVEL"] = "2"
    env["QT_QPA_PLATFORM"] = "offscreen"
    args = []
    if windows:
        compiler = shutil.which("cl.exe", path=env["PATH"])
        if not compiler:
            raise ValueError("MSVC compiler unavailable")
        pe(pathlib.Path(compiler), target, app)
        (out / "compiler-identity.json").write_text(json.dumps(
            dict(path=compiler, sha256=digest(pathlib.Path(compiler)),
                 machine=machine, host=env.get("VSCMD_ARG_HOST_ARCH"),
                 target=env.get("VSCMD_ARG_TGT_ARCH")), indent=2), encoding="utf-8")
        args = ["-DCMAKE_C_COMPILER=cl", "-DCMAKE_CXX_COMPILER=cl",
                "-DCMAKE_OBJECT_PATH_MAX=220"]
    else:
        env["MACOSX_DEPLOYMENT_TARGET"] = "12.0"
        args = ["-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"]
        checked(["xcodebuild", "-version"], work, out, "xcode-version", env)
    checked(["cmake", "--version"], work, out, "cmake-version", env)
    reuse = sdk_only
    if sdk_only and not os.environ.get("QT_SDK_KEY"):
        raise ValueError("SDK resolver required")
    if reuse:
        import qt_sdk_reuse
        compiler_id = qt_sdk_reuse.identity(out, windows)

        def check_arch(root):
            if windows:
                for name in ("windeployqt.exe", "Qt6Core.dll", "Qt6Svg.dll"):
                    pe(root / "bin" / name, target, app)
            else:
                macho(root / "bin/macdeployqt")
                for name in ("QtCore", "QtSvg"):
                    macho(root / "lib" / (name + ".framework") / name, (12, 0))

        if qt_sdk_reuse.restore(sdk, out, target, compiler_id, check_arch):
            if qt_sdk_reuse.producer():
                for name in qt_sdk_reuse.EVIDENCE[1:]:
                    shutil.copyfile(out / "upstream" / name, out / name)
                qt_sdk_reuse.stage(sdk, out, target, compiler_id, check_arch)
            return
        if not qt_sdk_reuse.build_allowed(target):
            raise ValueError("SDK missing. Run Qt SDK maintenance on main for " + target)
    configure_qt_base(src, base, sdk, args, env, out, windows)
    checked(["cmake", "--build", base, "--parallel", "2"], work, out, "qtbase-build", env)
    checked(["cmake", "--install", base], work, out, "qtbase-install", env)
    env["PATH"] = str(sdk / "bin") + os.pathsep + env["PATH"]
    checked(["cmake", "--build", base, "--target", "tst_qtextmarkdownimporter",
             "tst_qdom", "--parallel", "2"], work, out, "qtbase-regression-build", env)
    base_test_env = dict(env)
    if windows:
        base_test_env["QT_QPA_PLATFORM"] = "windows"
    try:
        checked(["ctest", "--test-dir", base, "--output-on-failure", "--no-tests=error",
                 "-R", "^(tst_qtextmarkdownimporter|tst_qdom)$",
                 "--output-junit", out / "qtbase-regressions.xml"], work, out,
                "qtbase-regression", base_test_env)
    except subprocess.CalledProcessError:
        if windows:
            # QTest is a GUI executable; the CMake wrapper can report only
            # its exit code. Capture explicit QtTest text and XML without
            # reclassifying a failed CTest as PASS.
            test_dir = base / "tests/auto/gui/text/qtextmarkdownimporter"
            exe = test_dir / "tst_qtextmarkdownimporter.exe"
            try:
                checked([exe, "-o", str(out / "markdown-direct.txt") + ",txt",
                         "-o", str(out / "markdown-direct.xml") + ",xml", "-v1"],
                        test_dir, out, "markdown-direct", base_test_env)
            except (OSError, subprocess.SubprocessError) as capture_error:
                print(f"Optional Windows Markdown fallback capture failed: {capture_error}", file=sys.stderr)
            for file in test_dir.glob("*Wrapper*.cmake"):
                shutil.copy2(file, out / file.name)
        raise
    require_tests(out / "qtbase-regressions.xml", {"tst_qtextmarkdownimporter", "tst_qdom"})
    # Additional affected module regression suites, retaining actual CTest
    # output and XML. Do not silently omit unavailable targets/tests.
    # Qt's exact source configure.cmake gates private_tests on developer_build.
    # Keep the release-style SDK unchanged; build the private tests in a
    # separate native developer tree from the identical pinned source.
    public_tests = ("tst_qxmlstream", "tst_qcborvalue")
    private_tests = ("tst_qhttpnetworkreply", "tst_qhttp2connection", "tst_qauthenticator")
    additional_tests = public_tests + private_tests
    developer = work / "private-test-build"
    developer.mkdir()
    developer_env = dict(base_test_env)
    # Do not resolve runtime libraries from the separately installed SDK.
    developer_env["PATH"] = str(developer / "bin") + os.pathsep + env["PATH"].split(os.pathsep, 1)[1]
    configure_qt_base(src, developer, work / "private-test-sdk",
                      [*args, "-DFEATURE_developer_build=ON", "-DFEATURE_private_tests=ON"],
                      developer_env, out, windows, "private-test-configure")
    cache = (developer / "CMakeCache.txt").read_text(encoding="utf-8")
    for feature in ("developer_build", "private_tests"):
        if not re.search(r"(?m)^QT_FEATURE_" + feature + r":[^=\n]+=(ON|TRUE|1)$", cache):
            raise ValueError("Required Qt developer feature not enabled: " + feature)
    (out / "private-test-feature-evidence.txt").write_text(
        "\n".join(line for line in cache.splitlines() if re.match(
            r"(QT_FEATURE_(developer_build|private_tests)|CMAKE_BUILD_TYPE):", line)) + "\n",
        encoding="utf-8")
    for build_dir, tests, test_env, label in (
            (base, public_tests, base_test_env, "additional-public"),
            (developer, private_tests, developer_env, "additional-private")):
        manifest = subprocess.check_output(
            ["ctest", "--test-dir", str(build_dir), "--show-only=json-v1"], env=test_env)
        (out / (label + "-manifest.json")).write_bytes(manifest)
        registered = {test["name"] for test in json.loads(manifest)["tests"]}
        if not set(tests) <= registered:
            raise ValueError("Required upstream targets not registered: " + repr(set(tests) - registered))
        checked(["cmake", "--build", build_dir, "--target", *tests, "--parallel", "2"],
                work, out, label + "-regression-build", test_env)
        checked(["ctest", "--test-dir", build_dir, "--verbose", "--output-on-failure",
                 "--no-tests=error", "-R", "^(" + "|".join(tests) + ")$",
                 "--output-junit", out / (label + "-regressions.xml")],
                work, out, label + "-regression", test_env)
        require_tests(out / (label + "-regressions.xml"), set(tests))
    checked(["cmake", "-S", src / "qtsvg", "-B", svg, "-G", "Ninja",
             "-DQT_INTERNAL_CALLED_FROM_CONFIGURE=TRUE", "-DBUILD_SHARED_LIBS=ON",
             "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_INSTALL_PREFIX=" + str(sdk),
             "-DCMAKE_PREFIX_PATH=" + str(sdk), "-DQt6_DIR=" + str(sdk / "lib/cmake/Qt6"),
             "-DQT_BUILD_TESTS=ON", "-DQT_BUILD_TESTS_BY_DEFAULT=OFF",
             "-DQT_BUILD_EXAMPLES=OFF", *args], work, out, "qtsvg-configure", env)
    checked(["cmake", "--build", svg, "--parallel", "2"], work, out, "qtsvg-build", env)
    checked(["cmake", "--install", svg], work, out, "qtsvg-install", env)
    checked(["cmake", "--build", svg, "--target", "tst_qsvgrenderer", "--parallel", "2"],
            work, out, "qtsvg-regression-build", env)
    # The Windows Markdown test requires native QPA; use the same
    # native environment for the GUI-based SVG test, retaining CTest.
    try:
        checked(["ctest", "--test-dir", svg, "--output-on-failure", "--no-tests=error",
                 "-R", "^tst_qsvgrenderer$", "--output-junit", out / "qtsvg-regressions.xml"],
                work, out, "qtsvg-regression", base_test_env)
    except subprocess.CalledProcessError:
        if windows:
            test_dir = svg / "tests/auto/qsvgrenderer"
            exe = test_dir / "tst_qsvgrenderer.exe"
            try:
                checked([exe, "-o", str(out / "svg-direct.txt") + ",txt",
                         "-o", str(out / "svg-direct.xml") + ",xml", "-v1"],
                        test_dir, out, "svg-direct", base_test_env)
            except (OSError, subprocess.SubprocessError) as capture_error:
                print(f"Optional Windows SVG fallback capture failed: {capture_error}", file=sys.stderr)
            for file in test_dir.glob("*Wrapper*.cmake"):
                shutil.copy2(file, out / file.name)
        raise
    require_tests(out / "qtsvg-regressions.xml", {"tst_qsvgrenderer"})
    # Require the eight new official SVG security regression data rows
    # explicitly, including on Windows where CTest may hide QTest output.
    svg_test_dir = svg / "tests/auto/qsvgrenderer"
    svg_test = svg_test_dir / ("tst_qsvgrenderer.exe" if windows else "tst_qsvgrenderer")
    svg_detail = out / "svg-deeply-nested-qt-test.txt"
    checked([svg_test, "testDeeplyNested", "-o", str(svg_detail) + ",txt"],
            svg_test_dir, out, "svg-deeply-nested-security", base_test_env)
    detail = svg_detail.read_text(encoding="utf-8", errors="replace")
    expected_rows = {str(i) + " groups" for i in (8, 16, 32, 64, 128, 256, 512, 1024)}
    passed_rows = re.findall(r"(?m)^PASS\s*:\s*tst_QSvgRenderer::testDeeplyNested\(([^)]*)\)", detail)
    if len(passed_rows) != len(expected_rows) or set(passed_rows) != expected_rows or re.search(
            r"(?m)^(FAIL!|SKIP)\s*:", detail):
        raise ValueError("Required official SVG security test rows not all PASS")
    if sdk_only:
        for module, expected in combined_diffs.items():
            diff = out / (module + "-final-source.diff")
            diff.write_bytes(subprocess.check_output(
                ["git", "diff", "--binary", "HEAD"], cwd=src / module))
            if normalized_diff(diff) != expected:
                raise ValueError("Source changed during SDK build: " + module)
        (out / "release-sdk-receipt.json").write_text(json.dumps(
            dict(status="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS",
                 target=target, machine=machine, qt_version="6.8.5",
                 source_diff_sha256_normalized=combined_diffs, patches=35,
                 upstream_ctest_count=8, svg_deeply_nested_rows=8,
                 commit=os.environ["GITHUB_SHA"], run_id=os.environ["GITHUB_RUN_ID"]),
            indent=2) + "\n", encoding="utf-8")
        if reuse:
            qt_sdk_reuse.stage(sdk, out, target, compiler_id, check_arch)
        return
    checked(["cmake", "-S", app, "-B", product, "-G", "Ninja",
             "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_PREFIX_PATH=" + str(sdk),
             "-DQt6_DIR=" + str(sdk / "lib/cmake/Qt6"),
             "-DPython3_EXECUTABLE=" + sys.executable, *args,
             *([] if windows else [
                 "-DCMAKE_INSTALL_RPATH=@executable_path/../Frameworks",
                 "-DCMAKE_EXE_LINKER_FLAGS=-Wl,-headerpad_max_install_names"])],
            work, out, "app-configure", env)
    checked(["cmake", "--build", product, "--parallel", "2"], work, out, "app-build", env)
    count = run_app_regressions(product, app, work, out, env, windows)
    checked(["cmake", "--install", product, "--prefix", stage],
            work, out, "app-install", env)
    # Record exact SDK module and tool identities. For deployment compare
    # unchanged Windows DLL bytes, or use macOS install-name/rpath checks.
    inventory = []
    if windows:
        tool = sdk / "bin/windeployqt.exe"
        pe(tool, target, app)
        executable = stage / "SParamView.exe"
        pe(executable, target, app)
        args_deploy = ["--release", "--no-translations", "--no-compiler-runtime",
                       "--no-system-dxc-compiler"]
        if target.endswith("arm64"):
            args_deploy.append("--no-opengl-sw")
        checked([tool, *args_deploy, executable], stage, out, "native-deploy", env)
        for module in ("Core", "Gui", "Widgets", "Network", "Svg"):
            source = sdk / "bin" / ("Qt6" + module + ".dll")
            pe(source, target, app)
            dest = stage / source.name
            # SVG may not be deployed if no consumer is present. If shipped,
            # require exact source-built bytes. Other modules are mandatory.
            if not dest.exists() and module in ("Svg", "Network"):
                continue
            if digest(dest) != digest(source):
                raise ValueError("Wrong deployed Qt module: " + module)
        platform_plugin = stage / "platforms/qwindows.dll"
        if digest(platform_plugin) != digest(sdk / "plugins/platforms/qwindows.dll"):
            raise ValueError("Wrong deployed platform plugin")
        for file in sorted(stage.rglob("*")):
            if file.is_file() and file.suffix.lower() in (".dll", ".exe"):
                pe(file, target, app)
                inventory.append((str(file.relative_to(stage)), file.stat().st_size, digest(file), ""))
        # Remove SDK bin from DLL search path. This is an isolated native
        # smoke with the runner's installed CRT, not a redistributable package.
        clean = dict(env)
        clean["PATH"] = os.pathsep.join((str(stage),
                         str(pathlib.Path(env["SYSTEMROOT"]) / "System32"), env["SYSTEMROOT"]))
        clean["QT_QPA_PLATFORM"] = "windows"
        clean["QT_PLUGIN_PATH"] = str(stage)
    else:
        tool = sdk / "bin/macdeployqt"
        macho(tool)
        bundle = stage / "SParamView.app"
        macos = bundle / "Contents/MacOS"
        resources = bundle / "Contents/Resources"
        macos.mkdir(parents=True)
        resources.mkdir()
        executable = macos / "SParamView"
        shutil.copy2(stage / "SParamView", executable)
        shutil.copytree(stage / "fonts", macos / "fonts")
        # Exercise the same packaged demo route as the official Cocoa smoke.
        shutil.copytree(stage / "examples", resources / "examples")
        (bundle / "Contents/Info.plist").write_bytes(plistlib.dumps(
            dict(CFBundleExecutable="SParamView", CFBundleIdentifier="com.july.sparamview.audit",
                 CFBundleName="SParamView", CFBundlePackageType="APPL",
                 CFBundleVersion="1.4.4.0", CFBundleShortVersionString="1.4.4",
                 LSMinimumSystemVersion="12.0", NSHighResolutionCapable=True)))
        checked([tool, bundle, "-always-overwrite", "-verbose=2"], stage, out, "native-deploy", env)
        # Native #2 failed at dyld with no LC_RPATH despite deployed frameworks.
        # Verify the relocatable bundle search path before signing.
        bundle_rpath = "@executable_path/../Frameworks"
        def executable_rpaths():
            loads = subprocess.check_output(["otool", "-l", str(executable)], text=True)
            return re.findall(r"(?m)^\s*cmd LC_RPATH\s*\n\s*cmdsize \d+\s*\n\s*path (.+?) \(offset \d+\)", loads)
        if bundle_rpath not in executable_rpaths():
            checked(["install_name_tool", "-add_rpath", bundle_rpath, executable],
                    stage, out, "native-deploy-add-rpath", env)
        checked(["otool", "-l", executable], stage, out, "native-deploy-load-commands", env)
        if executable_rpaths() != [bundle_rpath]:
            raise ValueError("Missing or unexpected executable RPATH: " + repr(executable_rpaths()))
        checked(["codesign", "--force", "--deep", "--sign", "-", bundle],
                stage, out, "native-ad-hoc-sign", env)
        checked(["codesign", "--verify", "--deep", "--strict", bundle],
                stage, out, "native-ad-hoc-verify", env)
        for file in sorted(bundle.rglob("*")):
            if file.is_file() and not file.is_symlink():
                description = subprocess.check_output(["file", "-b", str(file)], text=True)
                if "Mach-O" in description:
                    versions = macho(file, (12, 0))
                    inventory.append((str(file.relative_to(stage)), file.stat().st_size,
                                      digest(file), ";".join(versions)))
        checked(["otool", "-L", executable], stage, out, "app-runtime", env)
        dependencies = (out / "app-runtime.log").read_text()
        for module in ("Core", "Gui", "Widgets"):
            if not re.search(r"@rpath/Qt" + module + r"\.framework/", dependencies):
                raise ValueError("Expected deployed Qt framework missing: " + module)
            framework = bundle / "Contents/Frameworks" / ("Qt" + module + ".framework")
            if not framework.is_dir():
                raise ValueError("Deployed framework directory missing: " + module)
        clean = dict(env)
        clean["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"
        clean["QT_QPA_PLATFORM"] = "cocoa"
    if not inventory:
        raise ValueError("Empty deployment architecture inventory")
    with (out / "deployed-native-inventory.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(("relative_path", "bytes", "sha256", "min_os"))
        writer.writerows(inventory)
    # main.cpp requires both example and output arguments. With only the
    # flag it opens the ordinary GUI and never enters the automated test.
    # Exercise a fresh output directory and require the actual test products.
    examples = stage / "examples" if windows else resources / "examples"
    if not (examples / "demo.siproject").is_file():
        raise ValueError("Packaged selftest fixture missing")
    smoke_out = out / "deployed-native-selftest-output"
    smoke_out.mkdir(exist_ok=False)
    example_arg = str(examples) if windows else "@packaged"
    checked([executable, "--selftest", example_arg, smoke_out],
            smoke_out, out, "deployed-native-selftest", clean)
    products = ("SParamView_screen.png", "SParamView_graph.png",
                "SParamView_sample.xlsx", "roundtrip.siproject")
    smoke_products = []
    for name in products:
        file = smoke_out / name
        if not file.is_file() or file.stat().st_size == 0:
            raise ValueError("Missing deployed selftest product: " + name)
        smoke_products.append(dict(name=name, bytes=file.stat().st_size,
                                   sha256=digest(file)))
    (out / "deployed-native-selftest-products.json").write_text(
        json.dumps(smoke_products, indent=2) + "\n", encoding="utf-8")
    (out / "native-build-scope.json").write_text(json.dumps(
        dict(status="SCOPED_NATIVE_BUILD_DEPLOY_REGRESSION_PASS", target=target,
             machine=machine, source_diff_sha256_normalized=combined_diffs,
             known_patch_rows=len(rows), additional_patch_rows=len(additional_rows),
             patches=len(rows) + len(additional_rows) + 5, svg_new_patch_rows=5, svg_deeply_nested_rows=8, app_ctest_count=count,
             upstream_ctest_count=3 + len(additional_tests),
             deployment_binary_count=len(inventory), deploy_tool_sha256=digest(tool),
             scope="source-built Qt diagnostic and synthetic native deployment smoke only; "
                   "private network suites use a separate developer build of identical source; "
                   "not final release, complete advisory closure, CRT redistribution, "
                   "notarization, older OS runtime execution or private workload acceptance"),
        indent=2) + "\n", encoding="utf-8")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=ARCH)
    for name in ("source", "evidence", "work", "app"):
        parser.add_argument(name, type=pathlib.Path)
    parser.add_argument("--sdk-only", action="store_true")
    args = parser.parse_args()
    build(args.target, *(getattr(args, n).resolve() for n in ("source", "evidence", "work", "app")), sdk_only=args.sdk_only)
