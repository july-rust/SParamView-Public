"""032_12: caller-owned parent and source aliases must survive test probes."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

def run(args, success, message=None):
    result = subprocess.run([str(x) for x in args], capture_output=True,
                            text=True, timeout=20)
    if (result.returncode == 0) != success or (message and message not in result.stderr):
        raise AssertionError((args, result.returncode, result.stdout, result.stderr))
    return result

def snapshot(root):
    return {str(p.relative_to(root)): p.read_bytes() if p.is_file() else None
            for p in root.rglob("*")}

def main():
    csv, direction, hardening, real, termination = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="sparamview-032-") as tmp:
        root = Path(tmp)
        parent = root / "caller"
        parent.mkdir()
        (parent / "unrelated").mkdir()
        for name in ("legacy.csv", "roundtrip-0.csv", "direction.s2p",
                     "same.s1p", "unrelated/keep.txt"):
            (parent / name).write_bytes(b"existing user bytes\x00\xff")
        before = snapshot(parent)
        for cmd in ([csv, parent], [direction, parent],
                    [hardening, "snapshot", parent], [csv, parent]):
            run(cmd, True)
            if not parent.is_dir() or snapshot(parent) != before:
                raise AssertionError(("caller-owned fixtures changed or scratch leaked", cmd))
        # A measured source and its mapping must survive when an output
        # filename is a hard-link alias. Use ordinary local filesystem links.
        source = root / "source.s2p"
        source.write_text("# Hz S RI R 50\n1000000000 .1 0 .2 0 .3 0 .4 0\n"
                          "2000000000 .1 0 .2 0 .3 0 .4 0\n", encoding="ascii")
        original = source.read_bytes()
        out = root / "real-output"
        out.mkdir()
        os.link(source, out / "matrix.bin")
        rejection = "protected project is read-only"
        run([real, source, root / "cache", out], False, rejection)
        if source.read_bytes() != original or (out / "matrix.bin").read_bytes() != original:
            raise AssertionError("real-file probe changed protected source")
        if (out / "metadata.txt").exists() or (out / "candidates.csv").exists():
            raise AssertionError("alias preflight allowed partial probe output")
        (out / "matrix.bin").unlink()
        # Output replacement must not truncate an unrelated hard-link peer.
        peer = root / "unrelated.bin"
        peer.write_bytes(b"preserve me")
        os.link(peer, out / "matrix.bin")
        run([real, source, root / "cache", out], True)
        if peer.read_bytes() != b"preserve me" or (out / "matrix.bin").samefile(peer):
            raise AssertionError("real probe truncated unrelated file")
        mapping = root / "mapping.csv"
        # Valid single-ended mapping: absent negative ports are empty cells.
        mapping.write_text("Channel,NearP,NearN,FarP,FarN\nCH,1,,2,\n", encoding="ascii")
        original_mapping = mapping.read_bytes()
        term = root / "term-output"
        term.mkdir()
        os.link(mapping, term / "index.csv")
        run([termination, source, mapping, root / "cache", term, 0], False, rejection)
        if mapping.read_bytes() != original_mapping or (term / "index.csv").read_bytes() != original_mapping:
            raise AssertionError("termination probe changed protected mapping")
        if sorted(x.name for x in term.iterdir()) != ["index.csv"]:
            raise AssertionError("alias preflight allowed partial termination output")
        if source.read_bytes() != original:
            raise AssertionError("source changed")
    print("032_12 scratch and protected-input preservation PASS")

if __name__ == "__main__":
    main()
