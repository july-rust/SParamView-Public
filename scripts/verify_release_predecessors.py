"""Read-only protection of all official predecessor tags/releases/assets."""
import json
import os
from pathlib import Path
from publish_release import api, publication_needed

def main():
    root = Path(__file__).resolve().parents[1]
    expected = json.loads((root/'docs/qualification/022_predecessor_releases.json').read_text(encoding='utf-8'))
    repo = os.environ['GITHUB_REPOSITORY']
    hotfix = root/'docs/qualification/029_v145_predecessor.json'
    if hotfix.is_file():
        expected['releases'].append(json.loads(hotfix.read_text(encoding='utf-8')))
    v146 = root/'docs/qualification/031_05_v146_predecessor.json'
    if v146.is_file():
        expected['releases'].append(json.loads(v146.read_text(encoding='utf-8')))
    v147 = root/'docs/qualification/032_14_v147_predecessor.json'
    if v147.is_file():
        expected['releases'].append(json.loads(v147.read_text(encoding='utf-8')))
    elif os.environ.get('SPARAMVIEW_VERSION') in ('1.4.8', '1.4.9'):
        raise RuntimeError('Missing mandatory v1.4.7 predecessor snapshot')
    v148 = root/'docs/qualification/034_01_v148_predecessor.json'
    if v148.is_file():
        expected['releases'].append(json.loads(v148.read_text(encoding='utf-8')))
    elif os.environ.get('SPARAMVIEW_VERSION') == '1.4.9':
        raise RuntimeError('Missing mandatory v1.4.8 predecessor snapshot')
    v149 = root/'docs/qualification/037_v149_predecessor.json'
    expected['releases'].append(json.loads(v149.read_text(encoding='utf-8')))
    previous = root/'docs/qualification/039_10_v1410_predecessor.json'
    expected['releases'].append(json.loads(previous.read_text(encoding='utf-8')))
    seen = set()
    total = 0
    for entry in expected['releases']:
        tag = entry['tag']
        if tag in seen:
            raise RuntimeError('Duplicate baseline tag: ' + tag)
        seen.add(tag)
        release = api(f'repos/{repo}/releases/tags/{tag}')
        ref = api(f'repos/{repo}/git/ref/tags/{tag}')['object']
        actual = sorted(({k:a.get(k) for k in ('name','id','size','digest')} for a in release['assets']), key=lambda a:a['name'])
        if (release['id'] != entry['release_id'] or release['tag_name'] != tag
                or release['draft'] != entry['draft'] or release['prerelease'] != entry['prerelease']
                or release['target_commitish'] != entry['target_commitish']
                or {k:ref[k] for k in ('type','sha')} != entry['ref']
                or actual != entry['assets']):
            raise RuntimeError('Predecessor release, tag or assets changed: ' + tag)
        total += len(actual)
        print(f'PASS: {tag}: release identity, tag object, {len(actual)} asset metadata/digests unchanged')
    # Exercise the actual API-backed decision from the publishing workflow,
    # not a mock. The older 695 failure must now take the CI-only branch.
    for version in (('1.4.3', '1.4.4')
                    + (('1.4.5',) if hotfix.is_file() else ())
                    + (('1.4.6',) if v146.is_file() else ())
                    + (('1.4.7',) if v147.is_file() else ())
                    + (('1.4.8',) if v148.is_file() else ())
                    + ('1.4.9', '1.4.10')):
        if publication_needed(repo, version):
            raise RuntimeError('Existing official release must not be republished: '+version)
        print('PASS: existing v'+version+' publication_needed=False (read-only)')
    print(f'PASS: {len(seen)} predecessor releases, {total} assets')

if __name__ == '__main__':
    main()
