"""Reuse only digest-verified SDKs from successful main push builds."""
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


def key(target):
    inputs = sorted((ROOT / "tests/audit022").glob("qt_*.py"))
    inputs += [ROOT / "scripts" / name for name in
               ("qt_release_runtime.py", "verify_pe_machine.py")]
    values = {p.name: sha(p) for p in inputs}
    for name in ("ImageOS", "ImageVersion", "RUNNER_ARCH"):
        if not os.environ.get(name):
            raise ValueError("Missing runner identity: " + name)
        values[name] = os.environ[name]
    values["machine"] = platform.machine()
    values["deployment"] = os.getenv("MACOS_DEPLOYMENT_TARGET")
    return "qt685-" + target + "-" + hashlib.sha256(
        json.dumps(values, sort_keys=True).encode()).hexdigest()


def trusted(run, repo, artifact):
    return (run["repository"]["full_name"] == repo == run["head_repository"]["full_name"]
            and run["path"] == ".github/workflows/release-3platform.yml"
            and run["event"] == "push" and run["head_branch"] == "main"
            and run["status"] == "completed" and run["conclusion"] == "success"
            and run["id"] == artifact["workflow_run"]["id"]
            and run["head_sha"] == artifact["workflow_run"]["head_sha"]
            and re.fullmatch("[0-9a-f]{40}", run["head_sha"])
            and re.fullmatch("sha256:[0-9a-f]{64}", artifact["digest"]) is not None)


def download(name, folder):
    repo = os.environ["GITHUB_REPOSITORY"]
    api = ["gh", "api", "repos/" + repo + "/actions/"]

    def get(endpoint):
        return json.loads(subprocess.check_output(
            [*api[:2], api[2] + endpoint], timeout=30))

    for item in get("artifacts?name=" + name + "&per_page=10")["artifacts"]:
        if item["expired"] or item["name"] != name:
            continue
        run = get("runs/" + str(int(item["workflow_run"]["id"])))
        if not trusted(run, repo, item):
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


def prepare(target):
    folder = Path(os.environ["RUNNER_TEMP"]) / "qt-reuse"
    folder.mkdir()
    try:
        name = key(target)
        with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as f:
            print("QT_SDK_KEY=" + name, file=f)
        origin = download(name, folder)
        if origin:
            (folder / "origin.json").write_text(json.dumps(origin), encoding="utf-8")
        else:
            print("No matching successful main SDK")
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError,
            zipfile.BadZipFile) as exc:
        print("Qt SDK lookup failed, rebuilding:", exc)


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
    if meta != dict(key=key(target), compiler=compiler):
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
        report(target, "Qt SDK cold build")
        return False
    with tempfile.TemporaryDirectory(dir=sdk.parent) as tmp:
        dest = Path(tmp)
        try:
            origin = json.loads((folder / "origin.json").read_text())
            data = unpack(folder / "sdk.tar", dest, target, compiler, origin, check_arch)
        except (OSError, ValueError, TypeError, KeyError, tarfile.TarError,
                subprocess.SubprocessError) as exc:
            print("Rejected Qt SDK:", exc)
            report(target, "Qt SDK rejected, rebuilding")
            return False
        (dest / "sdk").rename(sdk)
        (dest / "upstream").rename(out / "upstream")
    # Preserve original receipt. Consumer coordinates bind this deployment only.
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
    if os.environ["GITHUB_EVENT_NAME"] == "push" and os.environ["GITHUB_REF"] == "refs/heads/main":
        path.replace(folder / "sdk.tar")
        with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as f:
            print("QT_SDK_UPLOAD=true", file=f)


if __name__ == "__main__":
    prepare(sys.argv[1])
