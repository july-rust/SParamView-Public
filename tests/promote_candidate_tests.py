"""Offline promotion tests. No release, network, or SDK required."""
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import promote_candidate as promotion

pub = promotion.publisher
REPO, HEAD, BASE, MAIN, BUILD, TREE = 'org/repo', 'a'*40, 'b'*40, 'c'*40, 'd'*40, 'e'*40
VERSION = '1.4.10'


class Promotion(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(folder.name)
        self.pr = dict(merged_at='today', merge_commit_sha=MAIN, number=11,
                       head=dict(sha=HEAD, ref='candidate', repo=dict(full_name=REPO)),
                       base=dict(ref='main', repo=dict(full_name=REPO)))
        self.run = dict(id=20, run_attempt=2, path=promotion.WORKFLOW, event='pull_request',
                        head_repository=dict(full_name=REPO), head_sha=HEAD, head_branch='candidate',
                        pull_requests=[self.pr], status='completed', conclusion='success')
        self.jobs = [dict(name=n, status='completed', conclusion='success', run_attempt=2,
                          run_id=20, head_sha=HEAD) for n in promotion.CODEQL +
                     [f'v{VERSION} read-only candidate package qualification']]
        names = [*promotion.PACKAGES, *(key+'-validation' for key in promotion.EVIDENCE),
                 'candidate-release-manifest']
        self.items = [dict(name=f'SParamView-v{VERSION}-'+name, id=i+1, expired=False,
                           digest='sha256:'+'a'*64, workflow_run=self.run) for i, name in enumerate(names)]
        self.source = dict(sha=BUILD, tree=dict(sha=TREE), parents=[dict(sha=BASE), dict(sha=HEAD)])
        self.receipt = dict(release_commit=BUILD, version=VERSION, workflow_run='20', run_attempt=2,
                            pull_request=11, head_sha=HEAD, asset_sha256={'user.zip': 'abc'})

    def resolve(self):
        def download(endpoint, item, dest):
            if dest.name == 'candidate-manifest':
                dest.mkdir(exist_ok=True)
                (dest/f'SParamView_v{VERSION}_Release_Status_FINAL.json').write_text(json.dumps(self.receipt))
        replies = [[self.pr], dict(total_count=1, workflow_runs=[self.run]), dict(jobs=self.jobs),
                   dict(total_count=len(self.items), artifacts=self.items), self.source]
        with patch.object(pub, 'api', side_effect=replies), patch.object(promotion, 'restore', download), \
                patch('subprocess.check_output', return_value=TREE):
            return promotion.resolve(REPO, MAIN, VERSION, BASE)

    def test_exact_squash(self):
        result = self.resolve()
        self.assertTrue(pub.modern_release(VERSION))
        self.assertEqual((result['build_commit'], result['tree'], len(result['artifacts'])), (BUILD, TREE, 10))

    def test_merged_run_without_pr_links(self):
        self.run['pull_requests'] = []
        self.assertEqual(self.resolve()['pull_request'], 11)
        for obj, key, value in [(self.receipt, 'pull_request', 12),
                                (self.run, 'head_branch', 'other'),
                                (self.source['parents'][1], 'sha', BASE),
                                (self.source['tree'], 'sha', HEAD),
                                (self.run, 'pull_requests', [dict(self.pr, number=12)])]:
            with self.subTest(key=key), patch.dict(obj, {key: value}), self.assertRaises(RuntimeError):
                self.resolve()

    def test_mismatches_stop(self):
        for obj, key, value in [(self.pr, 'merge_commit_sha', BASE), (self.pr['head']['repo'], 'full_name', 'fork'),
                                (self.run, 'event', 'push'), (self.run, 'path', 'other'),
                                (self.run, 'conclusion', 'failure'), (self.jobs[0], 'run_attempt', 1),
                                (self.jobs[-1], 'conclusion', 'skipped'), (self.items[0], 'expired', True),
                                (self.items[2], 'digest', None), (self.receipt, 'run_attempt', 1),
                                (self.receipt, 'version', '1.4.9'), (self.receipt, 'head_sha', MAIN),
                                (self.source['tree'], 'sha', HEAD), (self.source['parents'][0], 'sha', MAIN)]:
            with self.subTest(key=key), patch.dict(obj, {key: value}), self.assertRaises(RuntimeError):
                self.resolve()
        self.items.append(self.items[0])
        with self.assertRaises(RuntimeError):
            self.resolve()
        self.items.clear()
        with self.assertRaises(RuntimeError):
            self.resolve()

    def test_hash_before_extraction(self):
        with zipfile.ZipFile('test.zip', 'w') as z:
            z.writestr('user.zip', b'qualified')
        data = Path('test.zip').read_bytes()
        with patch('subprocess.run', side_effect=lambda *a, **kw: kw['stdout'].write(data)):
            with self.assertRaises(RuntimeError):
                promotion.restore('repo', self.items[0], Path('bad'))
            self.assertFalse(Path('bad/user.zip').exists())
            self.items[0]['digest'] = 'sha256:' + hashlib.sha256(data).hexdigest()
            promotion.restore('repo', self.items[0], Path('good'))
            self.assertEqual(Path('good/user.zip').read_bytes(), b'qualified')

    def test_no_republish(self):
        with patch.dict(os.environ, GITHUB_EVENT_NAME='push', GITHUB_REF='refs/heads/main',
                        GITHUB_REPOSITORY=REPO, GITHUB_SHA=MAIN, SPARAMVIEW_VERSION=VERSION), \
                patch.object(pub, 'publication_needed', return_value=False), patch.object(pub, 'main') as write:
            promotion.main()
            write.assert_not_called()


if __name__ == '__main__':
    unittest.main()
