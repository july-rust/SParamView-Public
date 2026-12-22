"""Create one offline Qt source kit and bind each native receipt to it."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import tarfile
import tempfile

import qt6121 as qt

ASSET = f"SParamView_Qt_{qt.VERSION}_Corresponding_Source.tar.gz"
KIT = Path("qt-source")
LEGAL = Path("qt-legal")


def inputs():
    return dict(source=qt.SOURCES, series=[list(p) for p in qt.PATCHES.items()],
                scope=["src/*", "*", "*"], script=qt.digest(Path(qt.__file__)))


def licenses(src, dest):
    for module in ("qtbase", "qtsvg"):
        root = src / module
        out = dest / module
        shutil.copytree(root / "LICENSES", out / "LICENSES")
        for path in root.rglob("*"):
            if path.is_file() and (path.name.lower().startswith(
                    ("license", "copying", "copyright", "notice", "qt_attribution"))
                    or path.name == "REUSE.toml"):
                path.resolve().relative_to(root.resolve())
                target = out / path.relative_to(root)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(path, target)
    base = dest / "qtbase/LICENSES"
    for name in ("LGPL-3.0-only.txt", "GPL-3.0-only.txt"):
        if (base / name).stat().st_size < 5000:
            raise ValueError("Incomplete license " + name)
        shutil.copy(base / name, dest)


def create():
    KIT.mkdir()
    LEGAL.mkdir()
    archive = KIT / ASSET
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp).resolve() / "src"
        qt.prepare(src)
        licenses(src, LEGAL / "Qt-LICENSES")
        files = {name: src / name for name in qt.SOURCES | qt.PATCHES}
        files.update({"qt6121.py": Path(qt.__file__), "rebuild.py": Path("scripts/qt6121_rebuild.py"),
                      "README.md": Path("docs/039_09_Qt_Source.md"), "LICENSE": Path("LICENSE")})
        with tarfile.open(archive, "w:gz", compresslevel=1) as tar:
            for name, path in files.items():
                tar.add(path, name)
        with tarfile.open(archive) as tar:
            if tar.getnames() != list(files):
                raise ValueError("Unexpected source archive inventory")
            for item in tar:
                with tar.extractfile(item) as stream:
                    if hashlib.file_digest(stream, "sha256").hexdigest() != qt.digest(files[item.name]):
                        raise ValueError("Source archive round-trip failed")
    record = dict(asset=ASSET, sha256=qt.digest(archive), commit=os.environ["GITHUB_SHA"],
                  inputs=inputs(), post=qt.POST, qt=qt.VERSION,
                  licenses={p.relative_to(LEGAL).as_posix(): qt.digest(p)
                            for p in LEGAL.rglob("*") if p.is_file()})
    sidecar = KIT / (ASSET + ".json")
    sidecar.write_text(json.dumps(record, indent=2), encoding="utf-8")
    shutil.copy(sidecar, LEGAL)
    print(ASSET, record["sha256"], len(record["licenses"]), "license files")


def install(third, receipt):
    sidecar = LEGAL / (ASSET + ".json")
    data = json.loads(sidecar.read_text(encoding="utf-8"))
    sdk = receipt["inputs"]
    expected = inputs()
    flags = qt.FLAGS + (qt.MAC if sdk["target"] == "macos-arm64" else qt.WIN)
    if (data["asset"] != ASSET or data["qt"] != qt.VERSION or data["post"] != qt.POST
            or data["commit"] != os.environ["GITHUB_SHA"] or data["inputs"] != expected
            or sdk["flags"] != flags or any(sdk[k] != v for k, v in expected.items())):
        raise ValueError("Qt source and SDK disagree")
    shutil.copytree(LEGAL / "Qt-LICENSES", third / "Qt-LICENSES")
    if {p.relative_to(third).as_posix(): qt.digest(p)
            for p in (third / "Qt-LICENSES").rglob("*") if p.is_file()} != data["licenses"]:
        raise ValueError("Qt notices changed")
    shutil.copy(sidecar, third)
    return data["sha256"]


if __name__ == "__main__":
    create()
