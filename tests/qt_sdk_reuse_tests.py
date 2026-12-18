"""Exercise producer selection, digest, archive and receipt boundaries offline."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parent / "audit022"))
import qt_sdk_reuse as reuse
from qt_release_runtime import DIFFS, require_sdk


class Reuse(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        self.folder = root / "qt-reuse"
        self.folder.mkdir()
        self.sdk = root / "sdk"
        self.out = root / "evidence"
        self.out.mkdir()
        self.target = "windows-x64"
        self.repo = "owner/project"
        self.run = dict(id=123, head_sha="a"*40, head_branch="main", event="push",
                        path=".github/workflows/release-3platform.yml", status="completed",
                        conclusion="success", repository=dict(full_name=self.repo),
                        head_repository=dict(full_name=self.repo))
        self.env = patch.dict(os.environ, dict(
            RUNNER_TEMP=str(root), GITHUB_REPOSITORY=self.repo, ImageOS="test",
            ImageVersion="1", RUNNER_ARCH="X64", GITHUB_SHA="b"*40, GITHUB_RUN_ID="456",
            GITHUB_STEP_SUMMARY=str(root / "summary")))
        self.env.start()
        self.addCleanup(self.env.stop)
        self.name = reuse.key(self.target)
        os.environ["QT_SDK_KEY"] = self.name
        self.item = dict(name=self.name, expired=False, id=987, workflow_run=self.run,
                         digest="sha256:"+"c"*64)
        self.origin = dict(commit="a"*40, run_id="123", digest=self.item["digest"], artifact_id=987)

    def fixture(self):
        producer = self.folder / "producer"
        config = producer / "lib/cmake/Qt6/Qt6Config.cmake"
        config.parent.mkdir(parents=True)
        config.write_text("fixture")
        for name in reuse.EVIDENCE:
            (self.out / name).write_text("fixture")
        data = dict(status="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS", target=self.target,
                    qt_version="6.8.5", machine="amd64", patches=35, upstream_ctest_count=8,
                    svg_deeply_nested_rows=8, source_diff_sha256_normalized=DIFFS,
                    commit="a"*40, run_id="123")
        (self.out / reuse.RECEIPT).write_text(json.dumps(data))
        reuse.pack(self.folder / "sdk.tar", producer, self.out, "compiler")
        (self.folder / "origin.json").write_text(json.dumps(self.origin))

    def test_selection(self):
        self.assertTrue(reuse.trusted(self.run, self.repo, self.item))
        for change in (dict(event="pull_request"), dict(head_branch="other"),
                       dict(conclusion="failure"), dict(path="other.yml"), dict(id=321),
                       dict(head_repository=dict(full_name="fork/project")), dict(head_sha="f"*40)):
            self.assertFalse(reuse.trusted(dict(self.run, **change), self.repo, self.item))

    def test_key(self):
        self.assertNotEqual(self.name, reuse.key("windows-arm64"))
        os.environ["ImageVersion"] = "2"
        self.assertNotEqual(self.name, reuse.key(self.target))

    def test_download(self):
        def fetch(args, stdout, **kwargs):
            with zipfile.ZipFile(stdout, "w") as z:
                z.writestr("sdk.tar", b"fixture")
        with patch.object(reuse.subprocess, "run", fetch), patch.object(
                reuse.subprocess, "check_output", side_effect=lambda args, **kw: json.dumps(
                    self.run if "/runs/" in args[-1] else dict(artifacts=[self.item]))):
            with self.assertRaisesRegex(ValueError, "digest"):
                reuse.download(self.name, self.folder)
            self.assertFalse((self.folder / "sdk.tar").exists())
            self.item["digest"] = "sha256:" + reuse.sha(self.folder / "producer.zip")
            with patch.object(reuse.subprocess, "run", lambda *a, **kw:
                              kw["stdout"].write(self.bytes)):
                self.bytes = (self.folder / "producer.zip").read_bytes()
                self.assertEqual(reuse.download(self.name, self.folder)["run_id"], "123")

    def test_origin_and_consumer(self):
        self.fixture()
        self.assertTrue(reuse.restore(self.sdk, self.out, self.target, "compiler", lambda p: None))
        new = json.loads((self.out / reuse.RECEIPT).read_text())
        old = json.loads((self.out / "upstream" / reuse.RECEIPT).read_text())
        require_sdk(old, self.target, "a"*40, "123")
        require_sdk(new, self.target, "b"*40, "456")
        self.assertEqual(new["sdk_origin"], self.origin)
        del new["sdk_origin"]["digest"]
        with self.assertRaisesRegex(ValueError, "producer"):
            require_sdk(new, self.target, "b"*40, "456")

    def test_rebuild(self):
        self.assertFalse(reuse.restore(self.sdk, self.out, self.target, "compiler", None))
        self.fixture()
        for target, compiler in [(self.target, "other"), ("windows-arm64", "compiler")]:
            self.assertFalse(reuse.restore(self.sdk, self.out, target, compiler, None))
            self.assertFalse(self.sdk.exists())
        (self.folder / "sdk.tar").write_bytes(b"corrupt")
        self.assertFalse(reuse.restore(self.sdk, self.out, self.target, "compiler", None))
        self.assertFalse(self.sdk.exists())


if __name__ == "__main__":
    unittest.main()
