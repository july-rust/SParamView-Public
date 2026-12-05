"""Run the unchanged 019 physical oracle from a freshly built, exact Git tree.

No private data is uploaded. Use a trusted checkout and a local private disk.
"""
import argparse
import csv
import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

ARCHIVE_SHA = '8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9'
IDS_SHA = '9c6488c5cbb30663c737709fa94bf21f65e5806296777f24ea8eb876bebaec4f'
ORACLE = pathlib.Path(__file__).resolve().parent
REPO = ORACLE.parents[2]


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def git(*args):
    return subprocess.check_output(['git', '-C', str(REPO), *args], text=True).strip()


def verify_inputs(source, evidence, out):
    if not source.is_dir() or not evidence.is_file():
        raise ValueError('Original private input directory and evidence ZIP required')
    if source.is_relative_to(REPO) or evidence.is_relative_to(REPO):
        raise ValueError('Keep all private inputs outside the repository')
    if out.exists() or out.is_relative_to(REPO) or out.is_relative_to(source):
        raise ValueError('Choose a new private output directory outside the repository and input directory')
    if digest(evidence) != ARCHIVE_SHA:
        raise ValueError('Original 019 evidence archive SHA-256 differs')
    with zipfile.ZipFile(evidence) as z:
        original = json.loads(z.read('physical/physical-summary.json'))
        for filename in ('probe.cpp', 'reference.py'):
            if (ORACLE / filename).read_bytes() != z.read('physical/' + filename):
                raise ValueError('Original oracle source differs: ' + filename)
    files = sorted(source.rglob('*.S36P'))
    if len(files) != 2 or set(original) != {'A', 'B'}:
        raise ValueError('Exactly two original uppercase .S36P files are required')
    found = {}
    for path in files:
        label = 'B' if 'FMC' in path.name else 'A'
        if label in found or digest(path) != original[label]['sha256']:
            raise ValueError('Input does not match original 019 file ' + label)
        found[label] = path
    if set(found) != {'A', 'B'}:
        raise ValueError('Both A/B originals required')
    return original, found


def build_probe(tree, work, out):
    build = work / 'build'
    binary = work / 'bin'
    commands = [
        ['cmake', '-S', str(tree), '-B', str(build), '-DSI_BUILD_GUI=OFF',
         '-DSI_SANITIZE=OFF', '-DCMAKE_BUILD_TYPE=Release',
         '-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=' + str(binary),
         '-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE=' + str(binary)],
        ['cmake', '--build', str(build), '--config', 'Release',
         '--target', 'si_audit022_physical', '--parallel', '2'],
    ]
    with (out / 'build.log').open('wb') as log:
        for command in commands:
            log.write((json.dumps(command) + '\n').encode())
            log.flush()
            subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=1200)
    probes = [p for p in (binary / 'si_audit022_physical', binary / 'si_audit022_physical.exe') if p.is_file()]
    if len(probes) != 1:
        raise ValueError('Freshly built physical probe not found')
    return probes[0]


def run(source, evidence, out, expected_commit):
    original, found = verify_inputs(source, evidence, out)
    if not re.fullmatch(r'[0-9a-f]{40}', expected_commit) or git('rev-parse', 'HEAD') != expected_commit:
        raise ValueError('Checkout does not match the explicitly requested candidate commit')
    if git('status', '--porcelain', '--untracked-files=no'):
        raise ValueError('Tracked source changes: use a clean candidate checkout')
    tree_id = git('rev-parse', expected_commit + '^{tree}')
    out.mkdir(parents=True, mode=0o700)
    receipt_path = out / 'private-replay-receipt.json'
    receipt = {'checkout_commit': expected_commit, 'git_tree': tree_id,
               'original_archive_sha256': digest(evidence), 'status': 'INCOMPLETE',
               'scope': 'fresh local build and physical replay; not hardware instrument correlation or final package qualification'}

    def save_receipt():
        receipt_path.write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')

    save_receipt()
    # Snapshot tracked source only; the user's build directory or any supplied
    # executable cannot be substituted for the newly built probe.
    with tempfile.TemporaryDirectory(prefix='private-work-', dir=out) as tmp:
        work = pathlib.Path(tmp)
        archive = work / 'source.zip'
        subprocess.run(['git', '-C', str(REPO), 'archive', '--format=zip',
                        '--output=' + str(archive), expected_commit], check=True, timeout=120)
        receipt['source_archive_sha256'] = digest(archive)
        tree = work / 'source'
        with zipfile.ZipFile(archive) as z:
            z.extractall(tree)
        restored = tree / 'tests/audit022/physical'
        for filename in ('probe.cpp', 'reference.py'):
            if (restored / filename).read_bytes() != (ORACLE / filename).read_bytes():
                raise ValueError('Archived oracle differs from verified oracle: ' + filename)
        probe = build_probe(tree, work, out)
        receipt['probe_sha256'] = digest(probe)
        receipt['build_log_sha256'] = digest(out / 'build.log')
        save_receipt()
        # Use private immutable snapshots with neutral names; do not modify
        # the original files, or depend on their names beyond A/B identity.
        inputs = work / 'inputs'
        inputs.mkdir(mode=0o700)
        for label, path in found.items():
            dest = inputs / ('A.S36P' if label == 'A' else 'B_FMC.S36P')
            shutil.copyfile(path, dest)
            if digest(dest) != original[label]['sha256']:
                raise ValueError('Private snapshot SHA-256 differs: ' + label)
        with (out / 'oracle.log').open('wb') as log:
            subprocess.run([sys.executable, '-E', '-B', str(restored / 'reference.py'),
                            str(probe), str(inputs), str(out)], stdout=log,
                           stderr=subprocess.STDOUT, check=True, timeout=600,
                           env=dict(os.environ, TMPDIR=str(work), TMP=str(work), TEMP=str(work)))
        if digest(probe) != receipt['probe_sha256']:
            raise ValueError('Probe changed during execution')
        for label, path in found.items():
            dest = inputs / ('A.S36P' if label == 'A' else 'B_FMC.S36P')
            if digest(path) != original[label]['sha256'] or digest(dest) != original[label]['sha256']:
                raise ValueError('Original or private snapshot changed: ' + label)
        with (out / 'numerics.csv').open(newline='') as f:
            rows = list(csv.DictReader(f))
        ids = sorted(r['test_id'] for r in rows)
        id_hash = hashlib.sha256(('\n'.join(ids) + '\n').encode()).hexdigest()
        if len(ids) != 76 or len(set(ids)) != 76 or id_hash != IDS_SHA:
            raise ValueError('Physical original ID-set mismatch')
        if any(r['verdict'] != 'PASS' for r in rows):
            raise ValueError('Physical numerical replay has failures')
        summary = json.loads((out / 'physical-summary.json').read_text())
        if set(summary) != {'A', 'B'} or any(
                summary[k][field] != original[k][field]
                for k in original for field in ('sha256', 'points', 'channels')):
            raise ValueError('Physical replay input identity mismatch')
        receipt.update(original_ids=76, id_sha256=id_hash,
                       numerics_sha256=digest(out / 'numerics.csv'),
                       summary_sha256=digest(out / 'physical-summary.json'))
    # A failure to delete the private temporary snapshots leaves INCOMPLETE.
    receipt['status'] = 'PASS'
    save_receipt()
    print('PASS: 76 original physical numerical assertions; evidence retained locally only')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('source', 'evidence', 'out'):
        parser.add_argument(name, type=pathlib.Path)
    parser.add_argument('--commit', required=True)
    args = parser.parse_args()
    try:
        run(args.source.resolve(), args.evidence.resolve(), args.out.resolve(), args.commit)
    except (OSError, ValueError, KeyError, subprocess.SubprocessError, zipfile.BadZipFile) as exc:
        parser.exit(1, 'Physical qualification incomplete: ' + str(exc) + '\n')


if __name__ == '__main__':
    main()
