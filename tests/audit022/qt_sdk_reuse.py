"""Reuse only digest-verified SDKs from successful main SDK maintenance runs."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from qt_release_runtime import require_sdk, sha

RECEIPT = "release-sdk-receipt.json"
EVIDENCE = [RECEIPT, "svg-deeply-nested-qt-test.txt"] + [
    name + "-regressions.xml" for name in
    ("qtbase", "additional-public", "additional-private", "qtsvg")]


WORKFLOW = ".github/workflows/qt-sdk.yml"


def producer():
    return (os.getenv("GITHUB_WORKFLOW_REF", "").split("@")[0] ==
            os.environ["GITHUB_REPOSITORY"] + "/" + WORKFLOW
            and os.getenv("GITHUB_REF") == "refs/heads/main"
            and os.getenv("GITHUB_EVENT_NAME") in ("push", "workflow_dispatch", "schedule"))


def build_allowed(target):
    return (producer() and os.getenv("GITHUB_EVENT_NAME") == "workflow_dispatch"
            and os.getenv("SDK_BUILD_TARGET") == target)


def recipe():
    inputs = sorted((ROOT / "tests/audit022").glob("qt_*.py"))
    inputs += [ROOT / "scripts" / name for name in
               ("qt_release_runtime.py", "verify_pe_machine.py")]
    inputs += sorted((ROOT / "tests/audit022").glob("qt_*.diff"))
    return {p.name: sha(p) for p in inputs}


def key(target):
    values = recipe()
    for name in ("ImageOS", "RUNNER_ARCH"):
        if not os.environ.get(name):
            raise ValueError("Missing runner identity: " + name)
        values[name] = os.environ[name]
    values["machine"] = platform.machine()
    values["deployment"] = os.getenv("MACOS_DEPLOYMENT_TARGET")
    return "qt685-" + target + "-" + hashlib.sha256(
        json.dumps(values, sort_keys=True).encode()).hexdigest()


def trusted(run, repo, artifact, legacy=False):
    source = ((run["path"] == ".github/workflows/release-3platform.yml"
               and run["event"] == "push" and run["id"] == 50288255606)
              if legacy else (run["path"] == WORKFLOW
                              and run["event"] in ("push", "workflow_dispatch", "schedule")))
    return (run["repository"]["full_name"] == repo == run["head_repository"]["full_name"]
            and source and run["head_branch"] == "main"
            and run["status"] == "completed" and run["conclusion"] == "success"
            and run["id"] == artifact["workflow_run"]["id"]
            and run["head_sha"] == artifact["workflow_run"]["head_sha"]
            and re.fullmatch("[0-9a-f]{40}", run["head_sha"])
            and re.fullmatch("sha256:[0-9a-f]{64}", artifact["digest"]) is not None)


def download(name, folder, legacy=False):
    repo = os.environ["GITHUB_REPOSITORY"]
    api = ["gh", "api", "repos/" + repo + "/actions/"]

    def get(endpoint):
        return json.loads(subprocess.check_output(
            [*api[:2], api[2] + endpoint], timeout=30))

    for item in get("artifacts?name=" + name + "&per_page=10")["artifacts"]:
        if item["expired"] or item["name"] != name:
            continue
        run = get("runs/" + str(int(item["workflow_run"]["id"])))
        if not trusted(run, repo, item, legacy):
            continue
        archive = folder / "producer.zip"
        with archive.open("wb") as f:
            subprocess.run([*api[:2], api[2] + "artifacts/" + str(int(item["id"])) + "/zip"],
                           stdout=f, check=True, timeout=180)
        if "sha256:" + sha(archive) != item["digest"]:
            raise ValueError("SDK artifact digest mismatch")
        with zipfile.ZipFile(archive) as z:
            if z.namelist() != ["sdk.tar"]:
                raise ValueError("Unexpected SDK artifact contents")
            z.extract("sdk.tar", folder)
        return dict(commit=run["head_sha"], run_id=str(run["id"]),
                    artifact_id=item["id"], digest=item["digest"])
    return None


def legacy_names(target):
    # One-time migration. Lock both the reviewed recipe and the original SDKs.
    lock = ROOT / "tests/audit022/sdk-migration.json"
    data = json.loads(lock.read_text(encoding="utf-8"))
    if data["recipe"] == recipe():
        return data["artifacts"][target]
    return []


def prepare(target):
    folder = Path(os.environ["RUNNER_TEMP"]) / "qt-reuse"
    folder.mkdir()
    name = key(target)
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as f:
        print("QT_SDK_KEY=" + name, file=f)
    if build_allowed(target):
        report(target, "Explicit single-target SDK build")
        return
    origin = download(name, folder)
    if not origin:
        for old in legacy_names(target):
            origin = download(old, folder, legacy=True)
            if origin:
                origin["legacy_key"] = old
                break
    if not origin:
        raise ValueError("No verified SDK for " + name + ". Run Qt SDK maintenance on main.")
    (folder / "origin.json").write_text(json.dumps(origin), encoding="utf-8")


def identity(out, windows):
    if windows:
        return json.loads((out / "compiler-identity.json").read_text(encoding="utf-8"))
    return subprocess.check_output(["xcodebuild", "-version"], text=True)


def pack(path, sdk, out, compiler):
    with tarfile.open(path, "w", dereference=False) as tar:
        tar.add(sdk, "sdk")
        for name in EVIDENCE:
            tar.add(out / name, "upstream/" + name)
        with tempfile.TemporaryDirectory() as d:
            meta = Path(d) / "metadata.json"
            meta.write_text(json.dumps(dict(key=os.environ["QT_SDK_KEY"], compiler=compiler)))
            tar.add(meta, "metadata.json")


def unpack(path, dest, target, compiler, origin, check_arch):
    with tarfile.open(path) as tar:
        tar.extractall(dest, filter="data")
    meta = json.loads((dest / "metadata.json").read_text())
    expected = key(target)
    if "legacy_key" in origin:
        if origin["run_id"] != "50288255606" or origin["legacy_key"] not in legacy_names(target):
            raise ValueError("Invalid migration origin")
        expected = origin["legacy_key"]
    if meta != dict(key=expected, compiler=compiler):
        raise ValueError("SDK build inputs changed")
    for name in EVIDENCE:
        if not (dest / "upstream" / name).stat().st_size:
            raise ValueError("Empty upstream evidence")
    data = json.loads((dest / "upstream" / RECEIPT).read_text(encoding="utf-8"))
    require_sdk(data, target, origin["commit"], origin["run_id"])
    sdk = dest / "sdk"
    if not (sdk / "lib/cmake/Qt6/Qt6Config.cmake").is_file():
        raise ValueError("Missing Qt6 CMake package")
    check_arch(sdk)
    return data


def report(target, message):
    print(target, message, flush=True)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            print(target, message, file=f)


def restore(sdk, out, target, compiler, check_arch):
    folder = Path(os.environ["RUNNER_TEMP"]) / "qt-reuse"
    if not (folder / "origin.json").is_file():
        if not build_allowed(target):
            raise ValueError("SDK origin missing")
        return False
    with tempfile.TemporaryDirectory(dir=sdk.parent) as tmp:
        dest = Path(tmp)
        origin = json.loads((folder / "origin.json").read_text())
        data = unpack(folder / "sdk.tar", dest, target, compiler, origin, check_arch)
        (dest / "sdk").rename(sdk)
        (dest / "upstream").rename(out / "upstream")
    # Preserve original receipt. Consumer coordinates bind this deployment only.
    if "sdk_origin" in data:
        data.setdefault("sdk_build_origin", data["sdk_origin"])
    data.update(commit=os.environ["GITHUB_SHA"], run_id=os.environ["GITHUB_RUN_ID"],
                sdk_origin=origin, sdk_key=key(target))
    (out / RECEIPT).write_text(json.dumps(data, indent=2), encoding="utf-8")
    report(target, "Qt SDK reused from main run " + origin["run_id"])
    return True


def stage(sdk, out, target, compiler, check_arch):
    folder = Path(os.environ["RUNNER_TEMP"]) / "qt-reuse"
    path = folder / "new.tar"
    pack(path, sdk, out, compiler)
    with tempfile.TemporaryDirectory(dir=sdk.parent) as tmp:
        unpack(path, Path(tmp), target, compiler,
               dict(commit=os.environ["GITHUB_SHA"], run_id=os.environ["GITHUB_RUN_ID"]),
               check_arch)
    report(target, "Qt SDK archive round trip passed")
    if producer():
        path.replace(folder / "sdk.tar")
        with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as f:
            print("QT_SDK_UPLOAD=true", file=f)


if __name__ == "__main__":
    prepare(sys.argv[1])
