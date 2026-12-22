"""Verify pinned release SDK, actual runtime and corresponding source delivery."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import stat
import re
import subprocess
import shutil
import qt6121 as qt
import qt6121_source as source
import zipfile

DIFFS = {
    "qtbase": "cd691f8ece069381aff62464a43e6bdd9e07f76f6aadf8c7cac7215bac5811fe",
    "qtsvg": "661726b8a30de6463a741f7263f5dad8a223083db6979d7c8422278451deb4d3",
}
SOURCE_NAME = source.ASSET
RECEIPT = "third_party/qt-runtime-provenance.json"
WINDOWS_PLUGIN_DIRS = frozenset(("platforms", "imageformats", "styles", "iconengines",
                                 "tls", "networkinformation", "generic"))
MACHO_MAGIC = {bytes.fromhex(x) for x in ("feedface", "cefaedfe", "feedfacf", "cffaedfe",
                                         "cafebabe", "bebafeca", "cafebabf", "bfbafeca")}


def windows_qt_member(name):
    path = PurePosixPath(name.lower())
    return path.suffix == ".dll" and (path.name.startswith("qt6") or
                                      path.parts[0] in WINDOWS_PLUGIN_DIRS)


def mac_qt_member(name):
    return name.startswith(("Contents/Frameworks/", "Contents/PlugIns/"))


def sha(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def require_sdk(data, target, commit, run):
    expected = dict(status="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS", target=target,
                    qt_version="6.8.5", patches=35, upstream_ctest_count=8,
                    svg_deeply_nested_rows=8, source_diff_sha256_normalized=DIFFS,
                    commit=commit, run_id=run)
    machines = {"windows-x64": {"amd64", "x86_64"},
                "windows-arm64": {"arm64", "aarch64"}, "macos-arm64": {"arm64"}}
    if any(data.get(k) != v for k, v in expected.items()) or data.get("machine") not in machines[target]:
        raise ValueError("Invalid pinned Qt SDK receipt")
    if "sdk_origin" in data or "sdk_key" in data:
        origin = data.get("sdk_origin")
        if (not isinstance(origin, dict)
                or not re.fullmatch(r"qt685-" + re.escape(target) + r"-[0-9a-f]{64}", data.get("sdk_key", ""))
                or not re.fullmatch(r"[0-9a-f]{40}", origin.get("commit", ""))
                or not re.fullmatch(r"[1-9][0-9]*", origin.get("run_id", ""))
                or not re.fullmatch(r"sha256:[0-9a-f]{64}", origin.get("digest", ""))
                or type(origin.get("artifact_id")) is not int or origin["artifact_id"] <= 0):
            raise ValueError("Invalid SDK producer identity")
    return data


def check_release_sdk(data, target, commit, run):
    sdk = data["inputs"]
    flags = qt.FLAGS + (qt.MAC if target == "macos-arm64" else qt.WIN)
    if (data["commit"] != commit or data["run_id"] != run
            or not re.fullmatch("[0-9a-f]{40}", data["producer"])
            or not re.fullmatch("[1-9][0-9]*", data["run"])
            or sdk["target"] != target or sdk["flags"] != flags
            or any(sdk[k] != v for k, v in source.inputs().items())):
        raise ValueError("Invalid pinned Qt SDK receipt")


def install_release_sdk(sdk, evidence, root, target):
    data = json.loads((sdk.parent / "receipt.json").read_text())
    data.pop("files")
    data.update(producer=data["commit"], commit=os.environ["GITHUB_SHA"],
                run_id=os.environ["GITHUB_RUN_ID"], qt_version=qt.VERSION)
    check_release_sdk(data, target, os.environ["GITHUB_SHA"], os.environ["GITHUB_RUN_ID"])
    res = root / "Contents/Resources" if target == "macos-arm64" else root
    third = res / "third_party"
    old = third / "Qt-LICENSES"
    if old.exists():
        shutil.rmtree(old)
    digest = source.install(third, data)
    notice = (Path("third_party") / "NOTICE.txt").read_text(encoding="utf-8")
    (third / "NOTICE.txt").write_text(notice + "SHA-256 " + digest + "\n", encoding="utf-8")
    receipt = json.dumps(data, indent=2)
    (third / "qt-sdk.json").write_text(receipt, encoding="utf-8")
    evidence.mkdir(parents=True, exist_ok=True)
    (evidence / "release-sdk-receipt.json").write_text(receipt, encoding="utf-8")
    return data


def mac_uuid(path):
    value = subprocess.check_output(["dwarfdump", "--uuid", str(path)], text=True)
    match = re.fullmatch(r"UUID: ([0-9A-Fa-f-]+) \(arm64\) .+\n?", value)
    if not match:
        raise ValueError("Missing unique arm64 Mach-O UUID: " + str(path))
    return match[1].lower()


def record(sdk, evidence, root, target):
    data = install_release_sdk(sdk, evidence, root, target)
    rows = []
    if target.startswith("windows"):
        for file in sorted(root.rglob("*.dll")):
            rel = file.relative_to(root)
            if file.name.lower().startswith("qt6"):
                original = sdk / "bin" / file.name
            elif len(rel.parts) > 1 and (sdk / "plugins" / rel).is_file():
                original = sdk / "plugins" / rel
            elif rel.parts[0].lower() in ("platforms", "imageformats", "styles",
                                            "iconengines", "tls", "networkinformation", "generic"):
                raise ValueError("Unknown deployed Qt plugin: " + str(rel))
            else:
                continue
            if not original.is_file() or sha(file) != sha(original):
                raise ValueError("Deployed DLL differs from pinned SDK: " + str(rel))
            rows.append(dict(path=rel.as_posix(), sha256=sha(file), sdk_sha256=sha(original)))
        dest = root / RECEIPT
    else:
        contents = root / "Contents"
        for folder, prefix in ((contents / "Frameworks", "lib"), (contents / "PlugIns", "plugins")):
            if not folder.is_dir():
                raise ValueError("Missing Qt deployment directory: " + str(folder))
            for file in sorted(folder.rglob("*")):
                if not file.is_file() or file.is_symlink():
                    continue
                if "Mach-O" not in subprocess.check_output(["file", "-b", str(file)], text=True):
                    continue
                rel = file.relative_to(folder)
                original = sdk / prefix / rel
                if not original.is_file() or mac_uuid(file) != mac_uuid(original):
                    raise ValueError("Relocated binary differs from SDK UUID: " + str(rel))
                if str(sdk) in subprocess.check_output(["otool", "-L", str(file)], text=True):
                    raise ValueError("SDK path leaked into deployed binary")
                rows.append(dict(path=file.relative_to(root).as_posix(), sha256=sha(file),
                                 sdk_sha256=sha(original), uuid=mac_uuid(file)))
        dest = contents / "Resources" / RECEIPT
    result = dict(sdk_receipt=data, source_asset=SOURCE_NAME, runtime=rows,
                  mac_identity="Mach-O UUID plus verified SDK/deployment route; signed bytes differ"
                  if target == "macos-arm64" else None)
    validate_record(result, target, os.environ["GITHUB_SHA"], os.environ["GITHUB_RUN_ID"])
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


def validate_record(data, target, commit, run):
    check_release_sdk(data["sdk_receipt"], target, commit, run)
    if data.get("source_asset") != SOURCE_NAME:
        raise ValueError("Incorrect corresponding source reference")
    rows = data.get("runtime", [])
    names = [row["path"] for row in rows]
    required = ({"Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "Qt6Network.dll",
                 "Qt6Svg.dll", "platforms/qwindows.dll"} if target.startswith("windows") else
                {"Contents/Frameworks/Qt" + mod + ".framework/Versions/A/Qt" + mod
                 for mod in ("Core", "Gui", "Widgets", "Svg")}
                | {"Contents/PlugIns/platforms/libqcocoa.dylib"})
    if not required <= set(names) or len(names) != len(set(names)):
        raise ValueError("Missing or duplicate Qt runtime inventory")
    for row in rows:
        name = row["path"]
        path = PurePosixPath(name)
        if (path.is_absolute() or ".." in path.parts or "\\" in name or ":" in name
                or path.as_posix() != name
                or not re.fullmatch(r"[a-f0-9]{64}", row["sha256"])
                or not re.fullmatch(r"[a-f0-9]{64}", row["sdk_sha256"])):
            raise ValueError("Invalid Qt runtime inventory row")
        if target.startswith("windows") and row["sha256"] != row["sdk_sha256"]:
            raise ValueError("Windows SDK byte mismatch")
    return rows


def verify_zip(path, target, commit, run, expected_source=None):
    mac = target == "macos-arm64"
    prefix = "SParamView.app/" if mac else ""
    key = prefix + ("Contents/Resources/" if mac else "") + RECEIPT
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        names = [entry.filename for entry in entries]
        if len(names) != len(set(names)) or (not mac and len(names) != len({n.casefold() for n in names})):
            raise ValueError("Duplicate package member")
        data = json.loads(archive.read(key))
        rows = validate_record(data, target, commit, run)
        if expected_source is not None:
            third = key.removesuffix("qt-runtime-provenance.json")
            if (json.loads(archive.read(third + SOURCE_NAME + ".json")) != expected_source
                    or json.loads(archive.read(third + "qt-sdk.json")) != data["sdk_receipt"]
                    or ("SHA-256 " + expected_source["sha256"]) not in
                    archive.read(third + "NOTICE.txt").decode("utf-8")):
                raise ValueError("Package does not match corresponding source")
            licenses = {name[len(third):]: hashlib.sha256(archive.read(name)).hexdigest()
                        for name in names if name.startswith(third + "Qt-LICENSES/")
                        and not name.endswith("/")}
            if not licenses or licenses != expected_source["licenses"]:
                raise ValueError("Packaged license mismatch")
        actual = set()
        for entry in entries:
            if entry.is_dir() or not entry.filename.startswith(prefix):
                continue
            name = entry.filename[len(prefix):]
            if not mac and windows_qt_member(name):
                actual.add(name)
            elif mac and mac_qt_member(name) and not stat.S_ISLNK(entry.external_attr >> 16):
                with archive.open(entry) as f:
                    if f.read(4) in MACHO_MAGIC:
                        actual.add(name)
        if actual != {row["path"] for row in rows}:
            raise ValueError("Packaged Qt binary inventory differs from receipt")
        for row in rows:
            if hashlib.sha256(archive.read(prefix + row["path"])).hexdigest() != row["sha256"]:
                raise ValueError("Packaged Qt binary hash mismatch: " + row["path"])
    return data


def verify_mac_tree(root):
    data = json.loads((root / "Contents/Resources" / RECEIPT).read_text(encoding="utf-8"))
    rows = validate_record(data, "macos-arm64", os.environ["GITHUB_SHA"], os.environ["GITHUB_RUN_ID"])
    actual = set()
    for folder in (root / "Contents/Frameworks", root / "Contents/PlugIns"):
        for file in folder.rglob("*"):
            if file.is_file() and not file.is_symlink():
                with file.open("rb") as f:
                    if f.read(4) in MACHO_MAGIC:
                        actual.add(file.relative_to(root).as_posix())
    if actual != {row["path"] for row in rows}:
        raise ValueError("Extracted Qt binary inventory differs from receipt")
    for row in rows:
        if sha(root / row["path"]) != row["sha256"]:
            raise ValueError("Extracted Qt binary hash mismatch: " + row["path"])


def release_source():
    source.create()
    archive = source.KIT / SOURCE_NAME
    receipt = archive.with_name(SOURCE_NAME + ".json")
    data = json.loads(receipt.read_text(encoding="utf-8"))
    data.update(run_id=os.environ["GITHUB_RUN_ID"], bytes=archive.stat().st_size)
    receipt.write_text(json.dumps(data, indent=2), encoding="utf-8")
    shutil.copy(receipt, source.LEGAL)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    sub.add_parser("source")
    r = sub.add_parser("record")
    for arg in ("sdk", "evidence", "root"):
        r.add_argument(arg, type=Path)
    r.add_argument("target", choices=("windows-x64", "windows-arm64", "macos-arm64"))
    v = sub.add_parser("verify-mac")
    v.add_argument("root", type=Path)
    z = sub.add_parser("verify-zip")
    z.add_argument("path", type=Path)
    z.add_argument("target", choices=("windows-x64", "windows-arm64", "macos-arm64"))
    args = p.parse_args()
    if args.command == "source":
        release_source()
    elif args.command == "record":
        record(args.sdk.resolve(), args.evidence.resolve(), args.root.resolve(), args.target)
    elif args.command == "verify-mac":
        verify_mac_tree(args.root.resolve())
    else:
        verify_zip(args.path.resolve(), args.target, os.environ["GITHUB_SHA"], os.environ["GITHUB_RUN_ID"])
