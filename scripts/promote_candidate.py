"""Resolve a merged candidate from GitHub and restore only digest-pinned artifacts."""
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

import publish_release as publisher

WORKFLOW = '.github/workflows/release-3platform.yml'
PACKAGES = {'Windows-x64-candidate': 'windows-x64',
            'Windows-ARM64-candidate': 'windows-arm64',
            'macOS-AppleSilicon-arm64': 'macos'}
EVIDENCE = ('core', 'audit022-linux-gui', 'x64', 'ARM64', 'Native-Windows-ARM64', 'macOS')
CODEQL = ['Release CodeQL / CodeQL (' + lang + ')' for lang in ('actions', 'python', 'c-cpp')]


def require(condition, reason):
    if not condition:
        raise RuntimeError(reason)


def unique(items, label):
    require(len(items) == 1, 'Missing or ambiguous ' + label)
    return items[0]


def resolve(repo, commit, version, before):
    endpoint = 'repos/' + repo
    pulls = publisher.api(f'{endpoint}/commits/{commit}/pulls?per_page=100')
    pr = unique([p for p in pulls if p['merged_at'] and p['merge_commit_sha'] == commit
                 and p['base']['ref'] == 'main' and p['base']['repo']['full_name'] == repo
                 and (p['head']['repo'] or {}).get('full_name') == repo], 'same-repository merged PR')
    head = pr['head']['sha']
    path = f'{endpoint}/actions/workflows/release-3platform.yml/runs'
    result = publisher.api(f'{path}?event=pull_request&head_sha={head}&per_page=100')
    require(result['total_count'] <= 100, 'Incomplete workflow history')
    matches = [r for r in result['workflow_runs']
               if r['event'] == 'pull_request' and r['path'] == WORKFLOW
               and r['head_sha'] == head and r['head_repository']['full_name'] == repo
               and r['head_branch'] == pr['head']['ref']]
    # After merge GitHub can return an empty pull_requests list (#203).
    # The digest-checked manifest must still bind the run to this PR,
    # and the checkout must have both exact parents and the merged tree.
    require(matches, 'No matching candidate run')
    run = max(matches, key=lambda r: r['id'])
    links = run['pull_requests']
    require(links == [] or any(p['number'] == pr['number'] and p['head']['sha'] == head
                               and p['base']['ref'] == 'main' for p in links),
            'Conflicting candidate PR association')
    require(run['status'] == 'completed' and run['conclusion'] == 'success',
            'Latest candidate did not succeed')
    run_id = run['id']
    attempt = run['run_attempt']
    jobs = publisher.api(f'{endpoint}/actions/runs/{run_id}/jobs?per_page=100')['jobs']
    for name in CODEQL + [f'v{version} read-only candidate package qualification']:
        job = unique([j for j in jobs if j['name'] == name], name)
        require(job['status'] == 'completed' and job['conclusion'] == 'success'
                and job['run_attempt'] == attempt and job['head_sha'] == head
                and job['run_id'] == run_id, 'Invalid candidate gate: ' + name)
    artifacts = publisher.api(f'{endpoint}/actions/runs/{run_id}/artifacts?per_page=100')
    require(artifacts['total_count'] <= 100, 'Incomplete artifact history')
    prefix = f'SParamView-v{version}-'
    targets = {prefix + k: Path('package', v) for k, v in PACKAGES.items()}
    for key in EVIDENCE:
        name = prefix + key + '-validation'
        targets[name] = Path('package/evidence', name)
    manifest = prefix + 'candidate-release-manifest'
    targets[manifest] = Path('candidate-manifest')
    selected = {}
    for name in targets:
        item = unique([a for a in artifacts['artifacts'] if a['name'] == name], name)
        require(item['expired'] is False and item['workflow_run']['id'] == run_id
                and item['workflow_run']['head_sha'] == head and type(item['id']) is int
                and re.fullmatch('sha256:[0-9a-f]{64}', item['digest'] or ''), 'Invalid ' + name)
        selected[name] = item
    restore(endpoint, selected[manifest], targets[manifest])
    status = targets[manifest] / f'SParamView_v{version}_Release_Status_FINAL.json'
    receipt = json.loads(status.read_text(encoding='utf-8'))
    build = receipt['release_commit']
    require(re.fullmatch('[0-9a-f]{40}', build) and receipt['version'] == version
            and receipt['workflow_run'] == str(run_id) and receipt['run_attempt'] == attempt
            and receipt['pull_request'] == pr['number'] and receipt['head_sha'] == head,
            'Candidate identity mismatch')
    source = publisher.api(f'{endpoint}/git/commits/{build}')
    tree = subprocess.check_output(['git', 'rev-parse', 'HEAD^{tree}'], text=True).strip()
    require(source['sha'] == build and source['tree']['sha'] == tree
            and [p['sha'] for p in source['parents']] == [before, head],
            'Candidate checkout differs from merged source or base')
    for name, dest in targets.items():
        if name != manifest:
            restore(endpoint, selected[name], dest)
    return dict(build_commit=build, tree=tree, head_sha=head, pull_request=pr['number'],
                run_id=run_id, attempt=attempt, asset_sha256=receipt['asset_sha256'],
                artifacts={name: dict(id=a['id'], digest=a['digest']) for name, a in selected.items()})


def restore(endpoint, item, dest):
    dest.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory() as tmp:
        archive = Path(tmp) / 'artifact.zip'
        with archive.open('wb') as output:
            subprocess.run(['gh', 'api', f"{endpoint}/actions/artifacts/{item['id']}/zip"],
                           check=True, stdout=output)
        require('sha256:' + publisher.sha(archive) == item['digest'], 'Artifact digest mismatch')
        with zipfile.ZipFile(archive) as bundle:
            for entry in bundle.infolist():
                path = Path(entry.filename)
                require(not path.is_absolute() and '..' not in path.parts, 'Unsafe archive entry')
            bundle.extractall(dest)


def main():
    env = os.environ
    require(env['GITHUB_REF'] == 'refs/heads/main' and env['GITHUB_EVENT_NAME'] == 'push',
            'Promotion requires a main push')
    repo, commit, version = env['GITHUB_REPOSITORY'], env['GITHUB_SHA'], env['SPARAMVIEW_VERSION']
    if not publisher.publication_needed(repo, version):
        print('Already published, leaving release untouched')
        return
    event = json.loads(Path(env['GITHUB_EVENT_PATH']).read_text(encoding='utf-8'))
    promotion = resolve(repo, commit, version, event['before'])
    require(publisher.api(f'repos/{repo}/git/ref/heads/main')['object']['sha'] == commit,
            'Main advanced during promotion')
    publisher.main(promotion=promotion)


if __name__ == '__main__':
    main()
