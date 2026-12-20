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
                        path=reuse.WORKFLOW, status="completed",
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
        self.assertEqual(self.name, reuse.key(self.target))
        os.environ["ImageOS"] = "another"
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

    def test_fail_closed(self):
        def restore(target=self.target, compiler="compiler"):
            with self.assertRaises((ValueError, reuse.tarfile.ReadError)):
                reuse.restore(self.sdk, self.out, target, compiler, None)
            self.assertFalse(self.sdk.exists())
        restore()
        self.fixture()
        restore(compiler="other")
        restore(target="windows-arm64")
        (self.folder / "sdk.tar").write_bytes(b"corrupt")
        restore()

    def test_manual_build_only(self):
        os.environ.update(GITHUB_REF="refs/heads/main", SDK_BUILD_TARGET=self.target,
                          GITHUB_EVENT_NAME="workflow_dispatch",
                          GITHUB_WORKFLOW_REF=self.repo + "/" + reuse.WORKFLOW + "@refs/heads/main")
        self.assertTrue(reuse.build_allowed(self.target))
        self.assertFalse(reuse.build_allowed("windows-arm64"))
        for change in (dict(GITHUB_REF="refs/heads/other"), dict(GITHUB_EVENT_NAME="push"),
                       dict(GITHUB_EVENT_NAME="schedule"), dict(GITHUB_EVENT_NAME="pull_request"),
                       dict(GITHUB_WORKFLOW_REF=self.repo + "/.github/workflows/release-3platform.yml@refs/heads/main")):
            with patch.dict(os.environ, change):
                self.assertFalse(reuse.build_allowed(self.target))

    def test_legacy_lock(self):
        run = dict(self.run, id=50288255606, path=".github/workflows/release-3platform.yml")
        item = dict(self.item, workflow_run=run)
        self.assertFalse(reuse.trusted(run, self.repo, item))
        self.assertTrue(reuse.trusted(run, self.repo, item, legacy=True))
        with patch.object(reuse, "recipe", return_value={"changed": "recipe"}):
            self.assertEqual(reuse.legacy_names(self.target), [])

    def test_missing_sdk(self):
        self.folder.rmdir()
        os.environ["GITHUB_ENV"] = str(self.out / "env")
        with patch.object(reuse, "download", return_value=None):
            with self.assertRaisesRegex(ValueError, "No verified SDK"):
                reuse.prepare(self.target)

    def test_release_consumes_only(self):
        workflow = (reuse.ROOT / ".github/workflows/release-3platform.yml").read_text()
        self.assertEqual(workflow.count("run: python tests/audit022/qt_sdk_reuse.py"), 2)
        self.assertNotIn("outputs.sdk_reuse", workflow)
        self.assertNotIn("qt-reuse/sdk.tar", workflow)
        self.assertNotIn("SDK_BUILD_TARGET", workflow)


if __name__ == "__main__":
    unittest.main()
