"""Verify CLI-owned temporary cache cleanup without touching caller-managed files."""
import os
import pathlib
import subprocess
import sys
import tempfile
import stat
import time

cli = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="SParamView-cli-test-") as base:
    root = pathlib.Path(base)
    source = root / "original.s2p"
    source.write_text(
        "# Hz S RI R 50\n1 .1 0 .8 0 .6 0 .2 0\n2 .1 0 .8 0 .6 0 .2 0\n",
        encoding="ascii",
    )
    env = os.environ.copy()
    env.update({"TMPDIR": str(root), "TMP": str(root), "TEMP": str(root)})

    success = subprocess.run(
        [str(cli), "inspect", str(source)], env=env,
        capture_output=True, text=True, timeout=30,
    )
    assert success.returncode == 0, success.stderr
    assert "cache_reused=" in success.stdout
    assert not list(root.glob("SParamView-cli-session-*")), (
        "Default CLI cache must be deleted on success"
    )

    failure = subprocess.run(
        [str(cli), "inspect", str(root / "absent.s2p")], env=env,
        capture_output=True, text=True, timeout=30,
    )
    assert failure.returncode != 0
    assert not list(root.glob("SParamView-cli-session-*")), (
        "Default CLI cache must be deleted on failure"
    )

    # On POSIX the default temp directory may be shared (for example /tmp).
    # Observe a live benchmark cache and require atomic owner-only directory
    # creation, not a permissive mkdir followed by a later chmod.
    if os.name != "nt":
        large_source = root / "permission-check.s2p"
        with large_source.open("w", encoding="ascii") as stream:
            stream.write("# Hz S RI R 50\\n")
            for index in range(1, 500001):
                frequency = index * 1_000_000
                stream.write(
                    f"{frequency} 0.5 0 0.01 0 0.01 0 0.5 0\\n"
                )
        process = subprocess.Popen(
            [str(cli), "benchmark", str(large_source)], env=env,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        private_session = None
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            for candidate in root.glob("SParamView-cli-session-*"):
                if list(candidate.glob("*.sicache")):
                    private_session = candidate
                    break
            if private_session is not None or process.poll() is not None:
                break
            time.sleep(0.01)
        if private_session is None:
            stdout, stderr = process.communicate(timeout=60)
            raise AssertionError(
                "Benchmark did not expose a live CLI cache for permission verification; "
                f"exit={process.returncode}; stdout={stdout!r}; stderr={stderr!r}"
            )
        mode = stat.S_IMODE(private_session.stat().st_mode)
        assert mode & 0o077 == 0, (
            f"CLI cache directory is accessible to group/other users: {mode:o}"
        )
        stdout, stderr = process.communicate(timeout=60)
        assert process.returncode == 0, (stdout, stderr)
        assert not list(root.glob("SParamView-cli-session-*")), (
            "Private CLI cache must be deleted after benchmark completion"
        )

    user_dir = root / "explicit-user-cache"
    user_dir.mkdir()
    marker = user_dir / "keep.txt"
    marker.write_text("keep", encoding="ascii")
    explicit = subprocess.run(
        [str(cli), "inspect", str(source), str(user_dir)], env=env,
        capture_output=True, text=True, timeout=30,
    )
    assert explicit.returncode == 0, explicit.stderr
    assert marker.read_text(encoding="ascii") == "keep"
    assert list(user_dir.glob("*.sicache")), (
        "Caller-supplied cache must not be automatically removed"
    )
    assert source.is_file()
    print("CLI cache cleanup and user-managed cache preservation: PASS")
