"""Isolated Qt 6.12.1 candidate SDK maintenance and restore."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import sys
import subprocess
import tarfile
import tempfile
import zipfile

VERSION = "6.12.1"
WORKFLOW = ".github/workflows/qt6121.yml"
TARGETS = ("windows-x64", "windows-arm64", "macos-arm64")
URL = "https://download.qt.io/official_releases/qt/6.12/"
SOURCES = {
    "qtbase-everywhere-src-6.12.1.tar.xz":
        "cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53",
    "qtsvg-everywhere-src-6.12.1.tar.xz":
        "6a7157a9a0556a129ae6582c7fbe57a0d6c0b83083cfcbd38d5d4a93b30c46e1",
}
PATCHES = {
    "CVE-2026-124650-qtbase-6.12.diff":
        "812f1e21def071abf5289fb6a117c055bafcbece00c1b7a16426d5a32cae1e40",
    "CVE-2026-134946-qtbase-6.12-0001.diff":
        "0e8ed0640ebe206ccf34a28a2945c64d6e81b8b2af6ef889df908fed4b80ea33",
    "CVE-2026-134946-qtbase-6.12-0002.diff":
        "a15984e72363a52334c0c15965e61dc7bc1c33e53a752b2365cdef247b62caf8",
}
POST = {
    "qtbase/src/gui/text/freetype/qfontengine_ft.cpp":
        "c110a87db9e35c6faefc9ae1993a81e6947f8830c5c5808376bfc0ce17218c60",
    "qtbase/src/gui/text/freetype/qfontengine_ft_p.h":
        "86356d40b0cab8f801afa07a300ff6b31593525ad7d6892442688731e12f5999",
    "qtbase/src/gui/text/qfontengine_p.h":
        "a3ef898e4c4e04ccb6fd1a515a396fa71b80354e66a99cce39a4098398176591",
    "qtbase/src/gui/text/windows/qwindowsfontenginedirectwrite.cpp":
        "c204d0fb59425e1498b8468e5fe413d50202a0be11719977e2b794d5bfc1f917",
    "qtbase/src/gui/text/windows/qwindowsfontenginedirectwrite_p.h":
        "45af8b83b4c4a310e2e0a11514dc443f731f6618ef481d0c366e1b8f8449f59c",
    "qtbase/src/network/access/qhttpnetworkconnectionchannel.cpp":
        "ef328e591c697f4590bac1ae9f9d2c91485f10bf62132ae46caa1389ad008d7f",
    "qtbase/tests/auto/network/access/http2/tst_http2.cpp":
        "edd2af31730196e864db7e3db478946b18eda1bd85e94c66b12ca861bb1b0a74",
}
FLAGS = ["-DQT_INTERNAL_CALLED_FROM_CONFIGURE=TRUE", "-DBUILD_SHARED_LIBS=ON",
         "-DCMAKE_BUILD_TYPE=Release", "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF"]
MAC = ["-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0"]
WIN = ["-DCMAKE_C_COMPILER=cl", "-DCMAKE_CXX_COMPILER=cl", "-DCMAKE_OBJECT_PATH_MAX=220"]


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def verify(path, expected):
    if digest(path) != expected:
        raise ValueError("SHA-256 mismatch: " + path.name)


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def apply_series(root):
    font = {p.removeprefix("qtbase/") for p in POST if "/gui/" in p}
    test = "tests/auto/network/access/http2/tst_http2.cpp"
    expected = [font, {test}, {"src/network/access/qhttpnetworkconnectionchannel.cpp", test}]
    for i, (name, checksum) in enumerate(PATCHES.items()):
        patch = root / name
        verify(patch, checksum)
        cmd = ["git", "-C", root / "qtbase", "apply"]
        if i == 0:
            cmd.append("--include=src/*")
        paths = [line.split("\t", 2)[2] for line in
                 output(*cmd, "--numstat", patch).splitlines()]
        if len(paths) != len(expected[i]) or set(paths) != expected[i]:
            raise ValueError(f"Unexpected paths in {name}: {paths}")
        subprocess.run([*cmd, "--check", patch], check=True)
        subprocess.run([*cmd, patch], check=True)
        print("Applied", name, paths)
    for name, checksum in POST.items():
        verify(root / name, checksum)
    print("Verified seven postimages")


def prepare(root):
    root.mkdir()
    for name, checksum in (SOURCES | PATCHES).items():
        url = URL + ("6.12.1/submodules/" if name in SOURCES else "") + name
        subprocess.run(["curl", "--fail", "-sSL", "--proto", "=https", "--retry", "2",
                        "--max-time", "300", "-o", root / name, url], check=True)
        verify(root / name, checksum)
    for name in SOURCES:
        with tarfile.open(root / name) as archive:
            archive.extractall(root, filter="data")
        (root / name.removesuffix(".tar.xz")).rename(root / name.split("-")[0])
    apply_series(root)


def identity(target):
    mac = target == "macos-arm64"
    arch = target.split("-")[1]
    if (platform.system() != ("Darwin" if mac else "Windows") or
            platform.machine().lower() not in (("arm64", "aarch64") if arch == "arm64"
                                              else ("amd64", "x86_64"))):
        raise ValueError("Native target mismatch")
    if mac:
        tools = dict(xcode=output("xcodebuild", "-version"),
                     sdk=output("xcrun", "--sdk", "macosx", "--show-sdk-version"),
                     compiler=output("clang++", "--version"))
    else:
        if os.environ["VSCMD_ARG_TGT_ARCH"] != arch:
            raise ValueError("MSVC target mismatch")
        tools = dict(compiler=os.environ["VCToolsVersion"], sdk=os.environ["WindowsSDKVersion"],
                     cl_sha=digest(Path(shutil.which("cl.exe"))))
    return dict(target=target, image=os.environ["ImageOS"], tools=tools,
                cmake=output("cmake", "--version").splitlines()[0], ninja=output("ninja", "--version"),
                source=SOURCES, series=list(PATCHES.items()), scope=["src/*", "*", "*"],
                flags=FLAGS + (MAC if mac else WIN), script=digest(Path(__file__)))


def key(inputs):
    return "qt6121-" + inputs["target"] + "-" + hashlib.sha256(
        json.dumps(inputs, sort_keys=True).encode()).hexdigest()


def build(work, sdk, inputs):
    src = work / "src"
    prepare(src)
    for module in ("qtbase", "qtsvg"):
        build_dir = work / module
        extra = [] if module == "qtbase" else [
            "-DCMAKE_PREFIX_PATH=" + str(sdk), "-DQt6_DIR=" + str(sdk / "lib/cmake/Qt6")]
        subprocess.run(["cmake", "-S", src / module, "-B", build_dir, "-G", "Ninja",
                        "-DCMAKE_INSTALL_PREFIX=" + str(sdk), *inputs["flags"], *extra], check=True)
        subprocess.run(["cmake", "--build", build_dir, "--parallel", "2"], check=True)
        subprocess.run(["cmake", "--install", build_dir], check=True)


def inventory(sdk):
    items = {}
    for path in sdk.rglob("*"):
        name = path.relative_to(sdk).as_posix()
        if path.is_symlink():
            path.resolve(strict=True).relative_to(sdk.resolve())
            items[name] = "link:" + os.readlink(path)
        elif path.is_file():
            items[name] = digest(path)
    if "lib/cmake/Qt6/Qt6Config.cmake" not in items:
        raise ValueError("Missing Qt6 SDK")
    return items


def validate(sdk, target):
    mac = target == "macos-arm64"
    modules = ["Core", "Gui", "Widgets", "Network", "Svg", "Test"]
    if mac:
        files = [sdk / f"lib/Qt{m}.framework/Qt{m}" for m in modules]
        files += [sdk / "bin/macdeployqt", sdk / "plugins/platforms/libqcocoa.dylib",
                  sdk / "plugins/imageformats/libqsvg.dylib"]
        for path in files:
            minimum = re.findall(r"^\s+minos\s+([0-9.]+)", output("otool", "-l", path), re.M)
            if (output("lipo", "-archs", path) != "arm64" or not minimum or
                    any(tuple(map(int, v.split(".")))[:2] > (15, 0) for v in minimum)):
                raise ValueError("Invalid Mach-O: " + str(path))
    else:
        files = [sdk / f"bin/Qt6{m}.dll" for m in modules]
        files += [sdk / "bin/windeployqt.exe", sdk / "plugins/platforms/qwindows.dll",
                  sdk / "plugins/imageformats/qsvg.dll"]
        for path in files:
            with path.open("rb") as f:
                f.seek(60)
                f.seek(int.from_bytes(f.read(4), "little"))
                machine = 0x8664 if target == "windows-x64" else 0xaa64
                if f.read(6) != b"PE\0\0" + machine.to_bytes(2, "little"):
                    raise ValueError("Invalid PE: " + str(path))
    if output(sdk / ("bin/qmake" if mac else "bin/qmake.exe"), "-query", "QT_VERSION") != VERSION:
        raise ValueError("Unexpected Qt version")
    # Load both plugins with the system loader in a disposable native process.
    env = os.environ.copy()
    if mac:
        env["DYLD_FRAMEWORK_PATH"] = str(sdk / "lib")
    probe = """
import ctypes
import os
import sys

if os.name == "nt":
    handle = os.add_dll_directory(sys.argv[1])
for plugin in sys.argv[2:]:
    ctypes.CDLL(plugin)
"""
    subprocess.run([sys.executable, "-I", "-c", probe, sdk / "bin", *files[-2:]],
                   check=True, env=env)


def trusted(run, item, repo):
    return (run["repository"]["full_name"] == repo == run["head_repository"]["full_name"]
            and run["path"] == WORKFLOW and run["event"] == "workflow_dispatch"
            and run["head_branch"] == "main" and run["status"] == "completed"
            and run["conclusion"] == "success" and run["id"] == item["workflow_run"]["id"]
            and run["head_sha"] == item["workflow_run"]["head_sha"]
            and re.fullmatch("[0-9a-f]{40}", run["head_sha"]) is not None)


def download(path, name):
    repo = os.environ["GITHUB_REPOSITORY"]
    base = f"repos/{repo}/actions/"
    items = json.loads(output("gh", "api", base + "artifacts?name=" + name + "&per_page=30"))
    for item in items["artifacts"]:
        if item["expired"] or item["name"] != name:
            continue
        run = json.loads(output("gh", "api", base + "runs/" + str(int(item["workflow_run"]["id"]))))
        if not trusted(run, item, repo):
            continue
        archive = path.with_suffix(".zip")
        with archive.open("wb") as stream:
            subprocess.run(["gh", "api", base + f"artifacts/{int(item['id'])}/zip"],
                           stdout=stream, check=True, timeout=300)
        verify(archive, item["digest"].removeprefix("sha256:"))
        with zipfile.ZipFile(archive) as z:
            if z.namelist() != [path.name]:
                raise ValueError("Unexpected archive contents")
            z.extract(path.name, path.parent)
        print("Restoring from", run["id"], item["id"], item["digest"])
        return
    raise ValueError("Missing trusted SDK. Explicitly build this target on main: " + name)


def pack(path, sdk, inputs):
    receipt = path.parent / "receipt.json"
    receipt.write_text(json.dumps(dict(inputs=inputs, files=inventory(sdk),
                                       commit=os.environ["GITHUB_SHA"], run=os.environ["GITHUB_RUN_ID"])))
    with tarfile.open(path, "w", dereference=False) as tar:
        tar.add(receipt, "receipt.json")
        tar.add(sdk, "sdk")


def unpack(path, dest, inputs):
    dest.mkdir()
    with tarfile.open(path) as tar:
        tar.extractall(dest, filter="data")
    receipt = json.loads((dest / "receipt.json").read_text())
    sdk = dest / "sdk"
    if receipt["inputs"] != json.loads(json.dumps(inputs)) or receipt["files"] != inventory(sdk):
        raise ValueError("SDK inputs or inventory mismatch")
    validate(sdk, inputs["target"])
    print("Original build", receipt["commit"], receipt["run"], "SDK tar SHA-256", digest(path))
    return sdk


def authorize(action, target):
    if action == "restore":
        return
    repo = os.environ["GITHUB_REPOSITORY"]
    if not (os.getenv("GITHUB_WORKFLOW_REF") == f"{repo}/{WORKFLOW}@refs/heads/main"
            and os.getenv("GITHUB_REF") == "refs/heads/main"
            and os.getenv("GITHUB_EVENT_NAME") == "workflow_dispatch"
            and os.getenv("SDK_TARGET") == target and os.getenv("SDK_ACTION") == action):
        raise ValueError("Only explicit main maintenance can build or refresh")


def resolve(action, target, work):
    authorize(action, target)
    inputs = identity(target)
    name = key(inputs)
    work.mkdir()
    path = work / "sdk.tar"
    if action == "build":
        sdk = work / "install"
        build(work, sdk, inputs)
        pack(path, sdk, inputs)
    else:
        download(path, name)
    sdk = unpack(path, work / "verified", inputs)
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as env:
        print("QT6121_KEY=" + name, file=env)
        print("QT6121_ROOT=" + str(sdk), file=env)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["source", "restore", "refresh", "build"])
    parser.add_argument("target", choices=TARGETS, nargs="?")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        if args.action == "source":
            prepare(Path(tmp).resolve() / "source")
        elif args.target:
            resolve(args.action, args.target, Path(os.environ["RUNNER_TEMP"]) / "qt6121")
        else:
            parser.error("SDK target required")
