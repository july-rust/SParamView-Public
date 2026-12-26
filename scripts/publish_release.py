"""Publish only validated packages for one exact commit; never clobber assets."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

# Exact release gates retained for v1.4.8 and v1.4.9 package publication.
ORIGINAL_019_REPLAY_RELEASES = frozenset({'1.4.5', '1.4.6', '1.4.7', '1.4.8', '1.4.9'})
QT_SOURCE_VERIFIED_RELEASES = frozenset({'1.4.5', '1.4.6', '1.4.7', '1.4.8', '1.4.9'})
NATIVE_STARTUP_VERIFIED_RELEASES = frozenset({'1.4.6', '1.4.7', '1.4.8', '1.4.9'})


def sha(path):
    with open(path, 'rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def gh(*args, payload=None):
    command = ['gh', *args]
    if payload is not None:
        command += ['--input', '-']
    result = subprocess.run(command, input=None if payload is None else json.dumps(payload),
                            text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.strip())
    return result.stdout


def api(path, payload=None, missing=False):
    try:
        return json.loads(gh('api', path, payload=payload))
    except RuntimeError as error:
        if missing and 'HTTP 404' in str(error):
            return None
        raise


def publication_needed(repo, version):
    """Read-only CI decision; never republish an existing official version."""
    endpoint = f'repos/{repo}'
    tag = 'v' + version
    existing = api(f'{endpoint}/releases/tags/{tag}', missing=True)
    if existing is None or existing.get('draft') is True:
        # The publisher still validates any pinned tag/draft and all receipts.
        return True
    ref = api(f'{endpoint}/git/ref/tags/{tag}', missing=True)
    obj = (ref or {}).get('object', {})
    if (existing.get('draft') is not False
            or existing.get('prerelease') is not False
            or existing.get('tag_name') != tag
            or obj.get('type') != 'commit'
            or not obj.get('sha')
            or existing.get('target_commitish') != obj['sha']):
        raise RuntimeError('Published release identity cannot be verified; refusing publication')
    return False


def add_file(archive, path, name):
    # Download/extraction times must not change same-run retry archive bytes.
    entry = zipfile.ZipInfo(str(name).replace('\\', '/'), (2000, 1, 1, 0, 0, 0))
    entry.compress_type = zipfile.ZIP_DEFLATED
    entry.external_attr = 0o100644 << 16
    archive.writestr(entry, path.read_bytes(), compresslevel=6)


def check_provenance(data, version, commit):
    if data.get('version') != version or data.get('commit') != commit:
        raise RuntimeError('Package provenance does not match release version and build commit')



def stage_windows_packages(folder, output, version, arch):
    """Same-source full QA archive and slim user archive, reproducible ZIPs."""
    folder, output = Path(folder), Path(output)
    output.mkdir(parents=True, exist_ok=True)
    required = ('SParamView.exe', 'tools/si_cli.exe', 'tests/si_v130_touchstone_tests.exe',
                'Run_Windows_Verification.cmd', 'platforms/qwindows.dll', 'build-provenance.json',
                'LICENSE', 'COPYRIGHT.txt')
    for name in required:
        if not (folder / name).is_file():
            raise RuntimeError('Missing Windows bundle member: ' + name)
    if sorted(p.name for p in folder.glob('*.exe')) != ['SParamView.exe']:
        raise RuntimeError('Unexpected Windows root executable')
    provenance = json.loads((folder/'build-provenance.json').read_text(encoding='utf-8-sig'))
    check_provenance(provenance, version, os.environ['GITHUB_SHA'])
    entries = []
    user = output/f'SParamView_Windows_{arch}_v{version}.zip'
    qa = output/f'SParamView_Windows_{arch}_QA_v{version}.zip'
    with zipfile.ZipFile(user, 'w') as u, zipfile.ZipFile(qa, 'w') as q:
        for path in sorted(folder.rglob('*')):
            if not path.is_file():
                continue
            rel = path.relative_to(folder)
            excluded = rel.parts[0] == 'tests' or rel.as_posix() == 'Run_Windows_Verification.cmd'
            entries.append(dict(path=rel.as_posix(), bytes=path.stat().st_size,
                                sha256=sha(path), classification='QA_ONLY' if excluded else 'RETAINED'))
            add_file(q, path, rel)
            if not excluded:
                add_file(u, path, rel)
    manifest = dict(version=version, commit=provenance['commit'], platform=arch,
                    files=entries, packages={p.name:dict(bytes=p.stat().st_size, sha256=sha(p))
                                             for p in (user, qa)},
                    full_uncompressed_bytes=sum(e['bytes'] for e in entries),
                    user_uncompressed_bytes=sum(e['bytes'] for e in entries if e['classification']=='RETAINED'))
    (output/'inventory.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    return manifest


def verify_windows_candidate(folder, version, commit, arch):
    folder = Path(folder)
    inventory = json.loads((folder/'inventory.json').read_text(encoding='utf-8'))
    check_provenance(inventory, version, commit)
    if inventory['platform'] != arch:
        raise RuntimeError('Wrong Windows candidate architecture')
    user = folder/f'SParamView_Windows_{arch}_v{version}.zip'
    qa = folder/f'SParamView_Windows_{arch}_QA_v{version}.zip'
    entries = {e['path']:e for e in inventory['files']}
    for package, full in ((user, False), (qa, True)):
        expected = inventory['packages'][package.name]
        if expected['sha256'] != sha(package) or expected['bytes'] != package.stat().st_size:
            raise RuntimeError('Windows package digest mismatch: '+package.name)
        wanted = {n for n,e in entries.items() if full or e['classification']=='RETAINED'}
        with zipfile.ZipFile(package) as z:
            if len(z.namelist()) != len(wanted) or set(z.namelist()) != wanted:
                raise RuntimeError('Windows package member mismatch: '+package.name)
            for name in wanted:
                if hashlib.sha256(z.read(name)).hexdigest() != entries[name]['sha256']:
                    raise RuntimeError('Windows member digest mismatch: '+name)
            check_provenance(json.loads(z.read('build-provenance.json').decode('utf-8-sig')), version, commit)
            if not full and any(n.startswith('tests/') or n=='Run_Windows_Verification.cmd' for n in wanted):
                raise RuntimeError('QA files leaked into user package')
            if 'SParamView.exe' not in wanted or 'tools/si_cli.exe' not in wanted:
                raise RuntimeError('Required user executable missing')
    return user, qa


def smoke_windows_candidate(folder, version, arch, evidence):
    """Run the exact user ZIP, without SDK/build-tree Qt search paths."""
    import platform
    import shutil
    folder, evidence = Path(folder).resolve(), Path(evidence).resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    user, _ = verify_windows_candidate(folder, version, os.environ['GITHUB_SHA'], arch)
    machine = platform.machine().lower()
    expected = {'x64':('amd64','x86_64'), 'ARM64':('arm64','aarch64')}[arch]
    if os.name != 'nt' or machine not in expected:
        raise RuntimeError('Native Windows architecture required: '+machine)
    with tempfile.TemporaryDirectory(prefix='sparamview-user-') as temp:
        root = Path(temp)/'app'
        with zipfile.ZipFile(user) as archive:
            archive.extractall(root)
        env = {k:v for k,v in os.environ.items() if not k.upper().startswith(('QT_', 'QML'))}
        system = Path(os.environ['SystemRoot'])
        env['PATH'] = os.pathsep.join(map(str,(root, system/'System32',system)))
        env['QT_QPA_PLATFORM'] = 'windows'
        env['LOCALAPPDATA'] = str(Path(temp)/'local')
        env['APPDATA'] = str(Path(temp)/'roaming')
        env['USERPROFILE'] = str(Path(temp)/'profile')
        for name in ('LOCALAPPDATA','APPDATA','USERPROFILE'):
            Path(env[name]).mkdir()
        startup = None
        if (version in NATIVE_STARTUP_VERIFIED_RELEASES or modern_release(version)):
            from startup_windows import qualify
            startup = qualify(root/'SParamView.exe', env, evidence, version, 5 if arch == 'x64' else 2)
        command = [str(root/'SParamView.exe'), '--selftest', str(root/'examples'), str(evidence/'selftest')]
        with (evidence/'user-smoke.log').open('wb') as log:
            result = subprocess.run(command, cwd=root, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=180)
        receipt = dict(commit=os.environ['GITHUB_SHA'], version=version, platform=arch, machine=machine,
                       package=user.name, sha256=sha(user), exit=result.returncode,
                       test='native windows platform, extracted user ZIP, SDK paths removed')
        if startup is not None:
            receipt['interactive_startup'] = startup
        (evidence/'user-package-smoke.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
        if result.returncode:
            raise RuntimeError('User ZIP selftest failed')


def write_validation_evidence(destination, roots):
    # Retain executable evidence, including GUI screenshots and CSV inputs/
    # outputs. Disposable office profiles are not verification evidence.
    extensions = {'.json', '.log', '.txt', '.md', '.png', '.csv', '.tsv', '.ods', '.sha256'}
    with zipfile.ZipFile(destination, 'w', zipfile.ZIP_DEFLATED) as archive:
        for root in roots:
            for path in sorted(root.rglob('*')):
                if (path.is_file() and path.suffix.lower() in extensions
                        and 'profile' not in path.relative_to(root).parts):
                    add_file(archive, path, path)


def retire_v124_after_v124a_published(endpoint, repo, version, commit, expected_assets):
    """Remove the superseded official release only after complete v1.2.4a publication.

    The exact old tag/commit is pinned to avoid ever deleting an unrelated
    release. This is intentionally not called for draft/incomplete packages.
    """
    if version != '1.2.4a' or repo != 'july-rust/SParamView-Public':
        return
    replacement = api(f'{endpoint}/releases/tags/v1.2.4a')
    new_ref = api(f'{endpoint}/git/ref/tags/v1.2.4a')
    remote_names = {asset['name'] for asset in replacement.get('assets', [])}
    if (replacement.get('draft') or replacement.get('prerelease')
            or replacement.get('tag_name') != 'v1.2.4a'
            or replacement.get('target_commitish') != commit
            or new_ref.get('object', {}).get('sha') != commit
            or remote_names != set(expected_assets)):
        raise RuntimeError('Refusing to remove v1.2.4: replacement release not fully verified')

    old = api(f'{endpoint}/releases/tags/v1.2.4', missing=True)
    old_ref = api(f'{endpoint}/git/ref/tags/v1.2.4', missing=True)
    if old and (old.get('id') != 411355784 or old.get('tag_name') != 'v1.2.4'):
        raise RuntimeError('Refusing to delete an unexpected legacy release')
    if old_ref and (old_ref.get('object', {}).get('type') != 'commit'
                    or old_ref['object']['sha'] !=
                    '92fe88c83fd1171c8171b04660c95bfebc723264'):
        raise RuntimeError('Refusing to delete a legacy tag that moved')
    if old:
        gh('api', '--method', 'DELETE', f'{endpoint}/releases/{old["id"]}')
    if old_ref:
        gh('api', '--method', 'DELETE', f'{endpoint}/git/refs/tags/v1.2.4')
    if (api(f'{endpoint}/releases/tags/v1.2.4', missing=True)
            or api(f'{endpoint}/git/ref/tags/v1.2.4', missing=True)):
        raise RuntimeError('Legacy v1.2.4 removal not complete')


def validated_ci_only_v124a(endpoint, repo, version, existing, ref, commit):
    """Keep the published v1.2.4a tag/assets untouched for CI-only fixes.

    A new program binary requires a NEW release version. The compare endpoint
    must prove that no runtime, algorithm, packaging or user-document files
    changed since the exact published commit.
    """
    old_commit = '139b05fb112aec3aba4637a32eec48d1cc796672'
    if (repo != 'july-rust/SParamView-Public' or version != '1.2.4a'
            or not existing or existing.get('id') != 411430037
            or existing.get('tag_name') != 'v1.2.4a'
            or existing.get('target_commitish') != old_commit
            or not ref or ref.get('object', {}).get('type') != 'commit'
            or ref.get('object', {}).get('sha') != old_commit):
        return False
    comparison = api(f'{endpoint}/compare/{old_commit}...{commit}')
    allowed = {
        '.github/workflows/release-3platform.yml',
        'tests/open_tests.cpp',
        'scripts/publish_release.py',
        'tests/publish_release_tests.py',
        # Repository-only current-version documentation; existing release
        # attachments (including guides, checksums and binaries) remain pinned.
        'README.md',
        'README_EN.md',
        'README_KO.md',
        'docs/USER_GUIDE_EN.md',
        'docs/USER_GUIDE_KO.md',
        'docs/Revision_History.md',
        'docs/Release_1.2.4a.md',
        'docs/images/README.md',
    }
    changes = comparison.get('files', [])
    return (comparison.get('status') == 'ahead' and bool(changes)
            and all(item.get('status') == 'modified'
                    and item.get('filename') in allowed for item in changes)
            and len(changes) == len({item['filename'] for item in changes}))



def validated_docs_only_v130(endpoint, repo, version, existing, ref, commit):
    """Allow strictly repository-only documentation maintenance for a tagged v1.3.0.

    This preserves the published tag, build commit, executable assets and SHA-256
    evidence. Documentation in main may be clarified without silently
    replacing already-released files.
    """
    released_commit = 'dd4354367c49dc25912ed83bbeb41b284e29f616'
    if (repo != 'july-rust/SParamView-Public' or version != '1.3.0'
            or not existing or existing.get('id') != 427408966
            or existing.get('draft') or existing.get('prerelease')
            or existing.get('tag_name') != 'v1.3.0'
            or existing.get('target_commitish') != released_commit
            or not ref or ref.get('object', {}).get('type') != 'commit'
            or ref.get('object', {}).get('sha') != released_commit):
        return False
    comparison = api(f'{endpoint}/compare/{released_commit}...{commit}')
    allowed = {
        'README.md', 'README_EN.md', 'README_KO.md', 'README_FIRST.txt',
        'docs/USER_GUIDE_EN.md', 'docs/USER_GUIDE_KO.md',
        'docs/Revision_History.md', 'docs/Release_1.3.0.md',
        'docs/Temporary_Cache_Cleanup.md', 'docs/images/README.md',
        # This one-time publication-guard implementation and its tests may
        # differ from the already-published immutable source tag.
        'scripts/publish_release.py', 'tests/publish_release_tests.py',
    }
    files = comparison.get('files', [])
    return (comparison.get('status') == 'ahead' and bool(files)
            and all(item.get('status') == 'modified'
                    and item.get('filename') in allowed for item in files)
            and len(files) == len({item['filename'] for item in files}))



def validated_ci_only_v131(endpoint, repo, version, existing, ref, commit):
    """Validate repository-only release documentation gate maintenance.

    A tagged v1.3.1 release is immutable. Only the specific CI check, its
    regression test, and this publication guard may change on main without
    introducing a new application version. No executable or release asset
    may be replaced.
    """
    released_commit = '54f0fd40173dd60f452096832adcfb736d21b4f1'
    if (repo != 'july-rust/SParamView-Public' or version != '1.3.1'
            or not existing or existing.get('id') != 427525263
            or existing.get('draft') or existing.get('prerelease')
            or existing.get('tag_name') != 'v1.3.1'
            or existing.get('target_commitish') != released_commit
            or not ref or ref.get('object', {}).get('type') != 'commit'
            or ref.get('object', {}).get('sha') != released_commit):
        return False
    comparison = api(f'{endpoint}/compare/{released_commit}...{commit}')
    allowed = {
        '.github/workflows/release-3platform.yml',
        'scripts/publish_release.py',
        'tests/publish_release_tests.py',
    }
    files = comparison.get('files', [])
    return (comparison.get('status') == 'ahead' and bool(files)
            and all(item.get('status') == 'modified'
                    and item.get('filename') in allowed for item in files)
            and len(files) == len({item['filename'] for item in files}))

# 022 release gate: the current engineering candidate is not authorization
# to publish v1.4.5. The receipt excludes its own Git blob from the fingerprint,
# allowing a separate evidence-only commit without blessing later code changes.
AUDIT_022_RECEIPT = 'docs/qualification/022_Final_Release_Receipt.json'
AUDIT_022_DEFECTS = frozenset(('CLI-01','CLI-02','NET-06','NET-07','NET-08','PERF-01','REL-04','REL-05','SEC-01','APP-01','APP-02','APP-03','APP-04',
    'NET-01','NET-02','NET-03','NET-04','NET-05','ADV-01','EYE-01',
    'GUI-01','GUI-02','REL-01','REL-02','REL-03','DOC-01','DOC-02'))
AUDIT_022_LIMITS = frozenset(('EYE-02','EYE-03'))
AUDIT_022_GATES = frozenset(('original_019_full_replay','private_s36p_replay',
    'full_source_audit','paired_performance','native_three_platforms',
    'package_contents_and_runtime_inventory','documentation_and_images',
    'predecessor_asset_integrity','existing_release_ci_only_route',
    'security_and_sanitizers','final_independent_review'))

def qualification_tree_fingerprint():
    entries = subprocess.check_output(['git','ls-tree','-r','-z','HEAD']).split(b'\0')
    retained = []
    for entry in entries:
        if not entry:
            continue
        _, name = entry.split(b'\t', 1)
        if name != AUDIT_022_RECEIPT.encode('utf-8'):
            retained.append(entry)
    if not retained:
        raise RuntimeError('022 source tree inventory is empty')
    return hashlib.sha256(b'\0'.join(sorted(retained))+b'\0').hexdigest()

def require_022_release_qualification(version, receipt_path=None):
    if version != '1.4.5':
        return
    path = Path(receipt_path or AUDIT_022_RECEIPT)
    if not path.is_file():
        raise RuntimeError('022 final qualification receipt missing; v1.4.5 publication blocked')
    try:
        receipt = json.loads(path.read_text(encoding='utf-8'))
        if receipt['schema'] != 1 or receipt['version'] != version or receipt['status'] != 'QUALIFIED':
            raise ValueError('incorrect schema, version or overall status')
        if receipt['source_tree_sha256'] != qualification_tree_fingerprint():
            raise ValueError('qualified source tree differs from publication checkout')
        for field, ids, verdict in (('defects',AUDIT_022_DEFECTS,'PASS'),
                                    ('physical_limitations',AUDIT_022_LIMITS,'LIMITATION_QUALIFIED'),
                                    ('gates',AUDIT_022_GATES,'PASS')):
            rows = receipt[field]
            if set(rows) != ids:
                raise ValueError(field+' does not contain the exact mandatory IDs')
            for identifier, row in rows.items():
                if row['status'] != verdict or not isinstance(row['evidence'],str) or not row['evidence'].strip():
                    raise ValueError(identifier+' incomplete or lacks evidence reference')
    except (KeyError,TypeError,ValueError,OSError) as error:
        raise RuntimeError('022 final qualification incomplete; v1.4.5 publication blocked: '+str(error)) from error

RSS_REQUIRED_RELEASES = frozenset(("1.4.8", "1.4.9"))
RSS_REQUIRED_JOBS = tuple("Stress-test RSS regression (" + runner + ")" for runner in
                          ("ubuntu-latest", "windows-latest"))
MAC_PACKAGE_JOB = "macOS Apple Silicon arm64"
MAC_RSS_STEP = "Stress-test RSS regression (macos-15)"


def require_rss_gates(jobs, run_id, head_sha, run_attempt):
    """Require each exact RSS matrix job from the current run, attempt and head."""
    gates = {}
    for name in (*RSS_REQUIRED_JOBS, MAC_PACKAGE_JOB):
        matching = [job for job in jobs if job.get("name") == name]
        if len(matching) != 1:
            raise RuntimeError("Required RSS gate missing or duplicated: " + name)
        job = matching[0]
        if (job.get("status") != "completed" or job.get("conclusion") != "success"
                or job.get("run_id") != run_id or job.get("head_sha") != head_sha
                or job.get("run_attempt") != run_attempt):
            raise RuntimeError("Required RSS gate did not succeed for exact run/commit/attempt: " + name)
        if name == MAC_PACKAGE_JOB:
            steps = [step for step in (job.get("steps") or []) if step.get("name") == MAC_RSS_STEP]
            if (len(steps) != 1 or steps[0].get("status") != "completed"
                    or steps[0].get("conclusion") != "success"):
                raise RuntimeError("Required RSS gate missing or unsuccessful: " + MAC_RSS_STEP)
            gates[MAC_RSS_STEP] = dict(conclusion="success", url=job["html_url"])
        else:
            gates[name] = dict(conclusion="success", url=job["html_url"])
    return gates


def rss_workflow_head(commit, verify_candidate):
    # GitHub's PR job head_sha is the source branch SHA, not the synthetic
    # merge checkout GITHUB_SHA (already checked independently in main).
    if not verify_candidate:
        return commit
    try:
        payload = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
        head = payload["pull_request"]["head"]["sha"]
        if not isinstance(head, str) or len(head) != 40 or any(c not in "0123456789abcdef" for c in head):
            raise ValueError("invalid PR head SHA")
        return head
    except (KeyError, TypeError, ValueError, OSError) as error:
        raise RuntimeError("Cannot establish RSS candidate head identity") from error


def modern_release(version):
    """Keep all gates enabled from v1.4.8 onward, including letter suffixes."""
    return tuple(map(int, version.rstrip('abcdefghijklmnopqrstuvwxyz').split('.'))) >= (1, 4, 8)


def stage_public_assets(internal, public, version, qt_source):
    """Move only named downloads out of the verified staging directory."""
    names = sorted([
        f'SParamView_Windows_x64_v{version}.zip',
        f'SParamView_Windows_ARM64_v{version}.zip',
        f'SParamView_macOS_AppleSilicon_arm64_v{version}.dmg',
        qt_source,
    ])
    if len(set(names)) != len(names) or any(
            Path(name).name != name or not (internal/name).is_file()
            or (internal/name).is_symlink() or not (internal/name).stat().st_size
            for name in names):
        raise RuntimeError('Invalid public package inventory')
    public.mkdir(exist_ok=False)
    hashes = {}
    for name in names:
        path = (internal/name).rename(public/name)
        hashes[name] = sha(path)
    checksums = public/'SHA256SUMS.txt'
    checksums.write_bytes(''.join(f'{digest}  {name}\n' for name, digest in hashes.items()).encode())
    hashes[checksums.name] = sha(checksums)
    return hashes


def check_remote_inventory(items, expected, *, complete):
    assets = {item['name']: item for item in items}
    if (len(assets) != len(items) or assets.keys() - expected.keys()
            or (complete and assets.keys() != expected.keys())):
        raise RuntimeError('Unexpected release inventory; draft retained')
    return assets


def main(*, verify_candidate=False, promotion=None):
    version, commit, repo = (os.environ[k] for k in
                             ('SPARAMVIEW_VERSION', 'GITHUB_SHA', 'GITHUB_REPOSITORY'))
    if verify_candidate:
        if (os.environ.get('GITHUB_EVENT_NAME') != 'pull_request'
                or os.environ.get('GITHUB_BASE_REF') != 'main'
                or not os.environ.get('GITHUB_REF', '').startswith('refs/pull/')):
            raise RuntimeError('Candidate verification requires a pull request to main')
    elif os.environ.get('GITHUB_REF') != 'refs/heads/main' or os.environ.get('GITHUB_EVENT_NAME') != 'push':
        raise RuntimeError('Official publication requires a validated main push')
    actual = subprocess.check_output(['git', 'rev-parse', 'HEAD'], text=True).strip()
    if actual != commit:
        raise RuntimeError('Checkout and build commit differ')
    require_022_release_qualification(version)
    tag = 'v' + version
    endpoint = f'repos/{repo}'
    existing = api(f'{endpoint}/releases/tags/{tag}', missing=True)
    ref = api(f'{endpoint}/git/ref/tags/{tag}', missing=True)
    if verify_candidate and (existing is not None or ref is not None):
        raise RuntimeError('Candidate version already has a release or tag')
    if ref and (ref['object']['type'] != 'commit' or ref['object']['sha'] != commit) and (not existing or existing['draft']):
        raise RuntimeError('Existing release tag points to another object; refusing replacement')
    ci_only_maintenance = False
    if existing and not existing['draft']:
        ci_only_maintenance = (
            validated_ci_only_v124a(endpoint, repo, version, existing, ref, commit)
            or validated_docs_only_v130(endpoint, repo, version,
                                        existing, ref, commit)
            or validated_ci_only_v131(endpoint, repo, version,
                                      existing, ref, commit)
        )
        if not ci_only_maintenance:
            raise RuntimeError('This official release already exists; use a new version. No asset was changed.')
    if existing and not ref:
        raise RuntimeError('Existing draft has no pinned tag; manual inspection required')

    build = promotion['build_commit'] if promotion else commit
    build_run = str(promotion['run_id']) if promotion else os.environ['GITHUB_RUN_ID']
    jobs = api(f'{endpoint}/actions/runs/{build_run}/jobs?per_page=100')['jobs']
    required = ['Version and release consistency', 'Core quality gates', 'Windows x64',
                'Windows ARM64', 'Native Windows ARM64 packaged-binary gate', 'macOS Apple Silicon arm64']
    if (version in ORIGINAL_019_REPLAY_RELEASES or modern_release(version)):
        required.append('Original 019 Linux GUI and export replay')
    gates = {}
    if promotion:
        required.extend(['Release CodeQL / CodeQL (' + lang + ')' for lang in ('actions', 'python', 'c-cpp')])
        required.append(f'v{version} read-only candidate package qualification')
    for name in required:
        matching = [job for job in jobs if job['name'] == name]
        if len(matching) != 1 or matching[0]['conclusion'] != 'success':
            raise RuntimeError('Required gate did not succeed: ' + name)
        if promotion and (matching[0]['status'] != 'completed'
                          or matching[0]['run_attempt'] != promotion['attempt']
                          or matching[0]['run_id'] != promotion['run_id']
                          or matching[0]['head_sha'] != promotion['head_sha']):
            raise RuntimeError('Candidate job identity mismatch: ' + name)
        gates[name] = dict(conclusion='success', url=matching[0]['html_url'])

    if (version in RSS_REQUIRED_RELEASES or modern_release(version)) and not ci_only_maintenance:
        try:
            run_id = int(build_run)
            run_attempt = promotion["attempt"] if promotion else int(os.environ["GITHUB_RUN_ATTEMPT"])
            if run_id <= 0 or run_attempt <= 0:
                raise ValueError("invalid run identity")
        except (KeyError, ValueError) as error:
            raise RuntimeError("Cannot establish RSS workflow run identity") from error
        head = promotion["head_sha"] if promotion else rss_workflow_head(commit, verify_candidate)
        gates.update(require_rss_gates(jobs, run_id, head,
                                      run_attempt))

    if ci_only_maintenance:
        print('Validated repository-only maintenance of a published SParamView release. '
              'Existing tag, release ID, source commit and SHA-256 assets remain unchanged.')
        return

    output = Path('release-internal')
    public = Path('release-assets')
    SOURCE_NAME = None
    output.mkdir(exist_ok=False)
    if (version in QT_SOURCE_VERIFIED_RELEASES or modern_release(version)):
        from qt_release_runtime import SOURCE_NAME, verify_zip, qt, source as kit
        source = Path('package/macos') / SOURCE_NAME
        source_receipt = json.loads(source.with_name(SOURCE_NAME+'.json').read_text(encoding='utf-8'))
        if (source_receipt.get('inputs') != kit.inputs()
                or source_receipt.get('qt') != qt.VERSION
                or source_receipt.get('post') != qt.POST
                or source_receipt.get('commit') != build
                or source_receipt.get('run_id') != build_run
                or source_receipt.get('asset') != SOURCE_NAME
                or source_receipt.get('sha256') != sha(source)
                or source_receipt.get('bytes') != source.stat().st_size):
            raise RuntimeError('Missing exact corresponding Qt source archive')
        import shutil
        shutil.copyfile(source, output/SOURCE_NAME)
        shutil.copyfile(source.with_name(SOURCE_NAME+'.json'), output/(SOURCE_NAME+'.json'))
    for arch in ('x64', 'ARM64'):
        folder = Path('package/windows-' + arch.lower())
        user, qa = verify_windows_candidate(folder, version, build, arch)
        if (version in QT_SOURCE_VERIFIED_RELEASES or modern_release(version)):
            for package in (user, qa):
                verify_zip(package, 'windows-'+arch.lower(), build, build_run, source_receipt)
        evidence_root = Path('package/evidence')
        receipts = [json.loads(p.read_text(encoding='utf-8')) for p in evidence_root.rglob('user-package-smoke.json')]
        matching = [r for r in receipts if r.get('platform') == arch]
        if len(matching) != 1 or matching[0].get('commit') != build or matching[0].get('version') != version or matching[0].get('sha256') != sha(user) or matching[0].get('exit') != 0:
            raise RuntimeError('Missing exact user ZIP native execution receipt: '+arch)
        if (version in NATIVE_STARTUP_VERIFIED_RELEASES or modern_release(version)):
            trials = matching[0].get('interactive_startup', [])
            expected_trials = 5 if arch == 'x64' else 2
            if len(trials) != expected_trials or any(r.get('visible_responsive') is not True or r.get('exit') != 0 for r in trials):
                raise RuntimeError('Missing interactive native startup/exit qualification: '+arch)
        import shutil
        shutil.copyfile(user, output/user.name)
        shutil.copyfile(qa, output/qa.name)
    import shutil
    mac_receipts = list(Path('package/evidence').rglob('mac-user-package-smoke.json'))
    if len(mac_receipts) != 1:
        raise RuntimeError('Missing unique macOS ZIP/DMG native execution receipt')
    mac = json.loads(mac_receipts[0].read_text(encoding='utf-8'))
    check_provenance(mac, version, build)
    if mac.get('machine') != 'arm64' or mac.get('zip_exit') != 0 or mac.get('dmg_exit') != 0:
        raise RuntimeError('macOS ZIP/DMG native execution failed')
    for extension in ('zip', 'dmg'):
        name = f'SParamView_macOS_AppleSilicon_arm64_v{version}.{extension}'
        source = Path('package/macos')/name
        expected = mac['packages'][name]
        if expected['sha256'] != sha(source) or expected['bytes'] != source.stat().st_size:
            raise RuntimeError('macOS package receipt mismatch: '+name)
        shutil.copyfile(source, output/name)
    with zipfile.ZipFile(output/f'SParamView_macOS_AppleSilicon_arm64_v{version}.zip') as archive:
        check_provenance(json.loads(archive.read('SParamView.app/Contents/Resources/build-provenance.json')), version, build)
    if (version in QT_SOURCE_VERIFIED_RELEASES or modern_release(version)):
        verify_zip(output/f'SParamView_macOS_AppleSilicon_arm64_v{version}.zip', 'macos-arm64', build, build_run, source_receipt)
    for language in ('EN', 'KO'):
        shutil.copyfile(f'docs/USER_GUIDE_{language}.md', output/f'SParamView_User_Guide_{language}_v{version}.md')
    shutil.copyfile('README_FIRST.txt', output/f'README_FIRST_v{version}.txt')
    write_validation_evidence(output/f'SParamView_v{version}_Validation_Evidence.zip',
                              [Path('package/evidence'), Path('docs/validation-v124')])
    if not SOURCE_NAME:
        raise RuntimeError('Publication requires a verified Qt source archive')
    public_hashes = stage_public_assets(output, public, version, SOURCE_NAME)
    hashes = {**public_hashes, **{path.name: sha(path) for path in sorted(output.iterdir())}}
    status = dict(application='SParamView', version=version, release_commit=commit,
                  tag=tag, workflow_run=os.environ['GITHUB_RUN_ID'],
                  platforms=['Windows x64','Windows ARM64','macOS Apple Silicon arm64'],
                  automated_platform_gates='PASS', gates=gates, asset_sha256=hashes,
                  public_sha256=public_hashes,
                  limitations=['macOS ad-hoc signed; not notarized', 'Quick TDR remains Preview',
                               'Excel desktop round-trip UNVERIFIED: execution environment unavailable',
                               'Windows/macOS Calc interactive import/save dialogs UNVERIFIED; see per-platform results for API round-trip',
                               'Injected bad_alloc is not real OOM; arbitrary callback exceptions are not exhaustively verified',
                               'Automated GUI tests do not establish physical display or instrument acceptance',
                               'COM archived and excluded from calculation. Generic ILD/ICN and simulated NRZ Eye are engineering references, not compliance or measured BER',
                               'Private S36P final-package workflows, exhaustive HiDPI, long-duration memory and runtime localization inventory not certified'])
    if verify_candidate:
        event = json.loads(Path(os.environ['GITHUB_EVENT_PATH']).read_text(encoding='utf-8'))
        status.update(pull_request=event['pull_request']['number'], head_sha=head,
                      run_attempt=int(os.environ['GITHUB_RUN_ATTEMPT']))
    if promotion:
        if hashes != promotion['asset_sha256']:
            raise RuntimeError('Release files differ from qualified candidate')
        status['candidate'] = {k: v for k, v in promotion.items() if k != 'asset_sha256'}
    status_path = output/f'SParamView_v{version}_Release_Status_FINAL.json'
    status_path.write_text(json.dumps(status, indent=2)+'\n', encoding='utf-8')
    if verify_candidate:
        print('PASS: exact candidate packages, provenance, required gates and SHA-256; no remote publication')
        return
    if not ref:
        api(f'{endpoint}/git/refs', dict(ref='refs/tags/'+tag,sha=commit))
    if not existing:
        existing = api(f'{endpoint}/releases',dict(tag_name=tag,target_commitish=commit,
            name=f'SParamView {tag} — Windows x64 + Windows ARM64 + macOS Apple Silicon',
            body=Path(f'docs/Release_{version}.md').read_text(encoding='utf-8'),draft=True,prerelease=False))
    assets = check_remote_inventory(existing['assets'], public_hashes, complete=False)
    for name in public_hashes:
        path = public/name
        if path.name in assets:
            with tempfile.TemporaryDirectory() as temp:
                gh('release','download',tag,'--repo',repo,'--pattern',path.name,'--dir',temp)
                if sha(Path(temp)/path.name) != sha(path):
                    raise RuntimeError('Retry asset differs; draft retained without overwriting: '+path.name)
        else:
            gh('release','upload',tag,'--repo',repo,str(path))
    final = api(f'{endpoint}/releases/{existing["id"]}')
    remote = check_remote_inventory(final['assets'], public_hashes, complete=True)
    for name, digest in public_hashes.items():
        path = public/name
        item = remote.get(path.name)
        if not item or item['size'] != path.stat().st_size or item.get('digest') != 'sha256:'+digest:
            raise RuntimeError('Uploaded asset verification failed: '+path.name)
    if api(f'{endpoint}/git/ref/tags/{tag}')['object']['sha'] != commit:
        raise RuntimeError('Tag moved during publication')
    gh('api','--method','PATCH',f'{endpoint}/releases/{existing["id"]}',
       payload=dict(draft=False,prerelease=False,make_latest='true'))
    retire_v124_after_v124a_published(endpoint, repo, version, commit,
                                     set(public_hashes))
    print(final['html_url'])


if __name__ == '__main__':
    import sys
    if len(sys.argv) > 1 and sys.argv[1] == '--stage-windows':
        stage_windows_packages(Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4], sys.argv[5])
    elif len(sys.argv) > 1 and sys.argv[1] == '--smoke-windows':
        smoke_windows_candidate(Path(sys.argv[2]), sys.argv[3], sys.argv[4], Path(sys.argv[5]))
    elif len(sys.argv) == 2 and sys.argv[1] == '--verify-candidate':
        main(verify_candidate=True)
    else:
        main()
