"""Read-only full predecessor release asset byte audit (no uploads or mutations)."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
from verify_release_predecessors import main as verify_metadata

BASELINE = Path(__file__).resolve().parents[1] / 'docs/qualification/022_predecessor_releases.json'


def verify_downloads(folder, assets):
    expected = {a['name']: a for a in assets}
    if len(expected) != len(assets) or any(Path(n).name != n or n in ('.', '..') or '\\' in n for n in expected):
        raise ValueError('Unsafe or duplicate baseline asset names')
    actual = {p.name: p for p in folder.iterdir()}
    if set(actual) != set(expected):
        raise ValueError('Downloaded asset set differs from baseline')
    results = []
    for name, a in sorted(expected.items()):
        p = actual[name]
        if p.is_symlink() or not p.is_file():
            raise ValueError('Not an ordinary downloaded file: ' + name)
        if not re.fullmatch(r'sha256:[0-9a-f]{64}', a['digest']):
            raise ValueError('Unusable baseline digest: ' + name)
        with p.open('rb') as f:
            got = 'sha256:' + hashlib.file_digest(f, 'sha256').hexdigest()
        size = p.stat().st_size
        row = dict(name=name, asset_id=a['id'], expected_bytes=a['size'], actual_bytes=size,
                   expected_digest=a['digest'], actual_digest=got,
                   status='PASS' if size == a['size'] and got == a['digest'] else 'FAIL')
        results.append(row)
    return results


def run(out):
    repo = os.environ['GITHUB_REPOSITORY']
    if repo != 'july-rust/SParamView-Public':
        raise ValueError('Unexpected repository')
    if out.exists():
        raise ValueError('Use a new output directory')
    out.mkdir(parents=True)
    summary = out / 'summary.json'
    baseline = json.loads(BASELINE.read_text(encoding='utf-8'))
    releases = baseline['releases']
    tags = [r['tag'] for r in releases]
    if len(tags) != 8 or len(set(tags)) != 8 or sum(len(r['assets']) for r in releases) != 155:
        raise ValueError('Unexpected baseline scope')
    state = dict(status='INCOMPLETE', repo=repo, commit=os.environ.get('GITHUB_SHA'),
                 baseline_sha256=hashlib.sha256(BASELINE.read_bytes()).hexdigest(),
                 expected_releases=8, expected_assets=155, verified_assets=0, verified_bytes=0)
    def save():
        summary.write_text(json.dumps(state, indent=2)+'\n', encoding='utf-8')
    save()
    verify_metadata()
    fields = ['tag', 'name', 'asset_id', 'expected_bytes', 'actual_bytes', 'expected_digest', 'actual_digest', 'status']
    with (out/'asset-bytes.csv').open('w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        for release in releases:
            tag = release['tag']
            if not re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+', tag):
                raise ValueError('Unexpected tag syntax')
            with tempfile.TemporaryDirectory(prefix='022-release-bytes-') as tmp:
                subprocess.run(['gh','release','download',tag,'--repo',repo,'--dir',tmp,'--pattern','*'],
                               check=True, timeout=240)
                rows = verify_downloads(Path(tmp), release['assets'])
                for row in rows:
                    writer.writerow(dict(tag=tag, **row))
                    if row['status'] == 'PASS':
                        state['verified_assets'] += 1
                        state['verified_bytes'] += row['actual_bytes']
                f.flush()
                save()
                if any(r['status'] != 'PASS' for r in rows):
                    state['status'] = 'FAIL'
                    save()
                    raise ValueError('Downloaded bytes differ: ' + tag)
            print(f'PASS: {tag}: {len(rows)} downloaded asset hashes and sizes', flush=True)
    verify_metadata()
    if state['verified_assets'] != 155 or state['verified_bytes'] != sum(a['size'] for r in releases for a in r['assets']):
        raise ValueError('Incomplete asset byte coverage')
    state['status'] = 'PASS'
    save()
    print(json.dumps(state, indent=2))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    run(p.parse_args().output.resolve())
