import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import qt6121 as qt


class Candidate(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.target = qt.TARGETS[0]
        self.inputs = dict(target=self.target, series=list(qt.PATCHES.items()))
        self.env = dict(GITHUB_REPOSITORY="a/b", GITHUB_REF="refs/heads/main",
                        GITHUB_WORKFLOW_REF="a/b/" + qt.WORKFLOW + "@refs/heads/main",
                        GITHUB_EVENT_NAME="workflow_dispatch", SDK_TARGET=self.target,
                        SDK_ACTION="build", GITHUB_RUN_ID="12", GITHUB_SHA="a"*40)

    def test_policy(self):
        policy = (ROOT / "docs/039_02_Qt_6.12.1_SDK_Policy.md").read_text()
        for name, sha in (qt.SOURCES | qt.PATCHES | qt.POST).items():
            self.assertIn(sha + "  " + name, policy)
        self.assertEqual([len(x) for x in (qt.SOURCES, qt.PATCHES, qt.POST)], [2, 3, 7])

    def test_explicit(self):
        with patch.dict(os.environ, self.env):
            qt.authorize("build", self.target)
            for target in qt.TARGETS[1:]:
                self.assertRaises(ValueError, qt.authorize, "build", target)
            for event in ("pull_request", "push", "schedule"):
                os.environ["GITHUB_EVENT_NAME"] = event
                self.assertRaises(ValueError, qt.authorize, "build", self.target)

    def test_key(self):
        key = qt.key(self.inputs)
        self.assertTrue(key.startswith("qt6121-windows-x64-"))
        with patch.dict(os.environ, self.env):
            self.assertEqual(key, qt.key(self.inputs))
        for change in [dict(series=self.inputs["series"][::-1]), dict(target=qt.TARGETS[1]),
                       dict(flags=qt.MAC), dict(tools="different")]:
            self.assertNotEqual(key, qt.key(self.inputs | change))

    def test_trust(self):
        repo = dict(full_name="a/b")
        origin = dict(id=12, head_sha="a"*40)
        run = dict(repository=repo, head_repository=repo, path=qt.WORKFLOW, head_branch="main",
                   event="workflow_dispatch", status="completed", conclusion="success", **origin)
        item = dict(workflow_run=origin)
        self.assertTrue(qt.trusted(run, item, "a/b"))
        for change in [dict(path="other"), dict(head_branch="other"), dict(id=2),
                       dict(head_repository=dict(full_name="fork/b")), dict(conclusion="failure"),
                       dict(head_sha="c"*40), dict(event="pull_request")]:
            self.assertFalse(qt.trusted(run | change, item, "a/b"))

    def test_missing(self):
        with patch.object(qt, "identity", return_value=self.inputs), patch.object(qt, "build") as build, \
                patch.object(qt, "output", return_value='{"artifacts":[]}'), patch.dict(os.environ, self.env):
            self.assertRaises(ValueError, qt.resolve, "restore", self.target, self.root / "work")
            build.assert_not_called()

    def test_roundtrip(self):
        sdk = self.root / "install"
        config = sdk / "lib/cmake/Qt6/Qt6Config.cmake"
        config.parent.mkdir(parents=True)
        config.write_text("test")
        archive = self.root / "sdk.tar"
        with patch.dict(os.environ, self.env), patch.object(qt, "validate") as validate:
            qt.pack(archive, sdk, self.inputs)
            sha = qt.digest(archive)
            restored = qt.unpack(archive, self.root / "restore", self.inputs)
            validate.assert_called_once_with(restored, self.target)
            self.assertEqual(qt.digest(archive), sha)
            self.assertEqual(qt.inventory(restored), qt.inventory(sdk))
            self.assertRaises(ValueError, qt.unpack, archive, self.root / "wrong", self.inputs | dict(extra=1))
            with qt.tarfile.open(archive, "a") as tar:
                config.write_text("changed")
                tar.add(config, "sdk/lib/cmake/Qt6/Qt6Config.cmake")
            self.assertRaises(ValueError, qt.unpack, archive, self.root / "corrupt", self.inputs)

    def test_patch_digest(self):
        path = self.root / next(iter(qt.PATCHES))
        path.write_bytes(b"invalid")
        self.assertRaisesRegex(ValueError, "SHA-256", qt.apply_series, self.root)

    def test_http2_overlap(self):
        test = "tests/auto/network/access/http2/tst_http2.cpp"
        src = "src/network/access/qhttpnetworkconnectionchannel.cpp"
        font = [p.split("/", 1)[1] for p in qt.POST if "/gui/" in p]
        stats = ["\n".join("1\t1\t" + p for p in group)
                 for group in (font, [test], [src, test])]
        with patch.object(qt, "verify") as verify, patch.object(qt, "output", side_effect=stats), \
                patch.object(qt.subprocess, "run") as run:
            qt.apply_series(self.root)
            self.assertEqual(run.call_count, 6)
            self.assertEqual(verify.call_count, 10)

    def test_paths(self):
        name = next(iter(qt.PATCHES))
        (self.root / name).write_bytes(b"fixture")
        with patch.object(qt, "verify"), patch.object(qt, "output", return_value="1\t1\tsrc/unexpected"):
            self.assertRaisesRegex(ValueError, "Unexpected paths", qt.apply_series, self.root)


if __name__ == "__main__":
    unittest.main()
