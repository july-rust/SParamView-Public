"""Run from the extracted corresponding source kit in a fresh directory."""
from pathlib import Path
import tarfile

import qt6121 as qt


def offline(root):
    root.mkdir()
    for name, sha in (qt.SOURCES | qt.PATCHES).items():
        path = Path(name).resolve()
        qt.verify(path, sha)
        if name in qt.SOURCES:
            with tarfile.open(path) as tar:
                tar.extractall(root, filter="data")
            (root / name.removesuffix(".tar.xz")).rename(root / name.split("-")[0])
        else:
            (root / name).write_bytes(path.read_bytes())
    qt.apply_series(root)


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser()
    parser.add_argument("target", choices=(*qt.TARGETS, "verify"))
    target = parser.parse_args().target
    work = Path.cwd() / "work"
    work.mkdir()
    if target == "verify":
        offline(work / "src")
    else:
        qt.prepare = offline
        qt.build(work, work / "sdk", {"flags": qt.FLAGS + (qt.MAC if target == "macos-arm64" else qt.WIN)})
