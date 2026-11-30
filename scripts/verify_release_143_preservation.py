"""Read-only v1.4.3 predecessor release identity guard."""
import json
import os
from pathlib import Path
from publish_release import api

def main():
    expected=json.loads((Path(__file__).resolve().parents[1]/'docs/qualification/v1.4.3-preservation.json').read_text(encoding='utf-8'))
    repo=os.environ['GITHUB_REPOSITORY']
    release=api(f'repos/{repo}/releases/tags/{expected["tag"]}')
    ref=api(f'repos/{repo}/git/ref/tags/{expected["tag"]}')
    actual=sorted(({k:a[k] for k in ('name','id','size','digest')} for a in release['assets']),key=lambda x:x['name'])
    if (release['id']!=expected['release_id'] or release['draft'] or release['prerelease']
            or release['tag_name']!=expected['tag'] or release['target_commitish']!=expected['commit']
            or ref['object']['type']!='commit' or ref['object']['sha']!=expected['commit']
            or actual!=sorted(expected['assets'],key=lambda x:x['name'])):
        raise RuntimeError('v1.4.3 predecessor identity or asset digest changed')
    print('PASS: v1.4.3 tag, release ID and all 22 asset IDs, sizes and SHA-256 digests unchanged')

if __name__=='__main__':
    main()
