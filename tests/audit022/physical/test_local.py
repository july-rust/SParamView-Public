"""Synthetic negative controls: no private source or fake qualification PASS."""
import json
import pathlib
import tempfile
import unittest
import zipfile
from unittest.mock import patch
import run_local as r


class PhysicalLocalTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='audit022-local-tests-')
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.source = self.root / 'inputs'
        self.source.mkdir()
        self.out = self.root / 'output'
        self.evidence = self.root / '019.zip'
        self.a = self.source / 'A.S36P'
        self.b = self.source / 'B_FMC.S36P'
        self.a.write_bytes(b'synthetic A')
        self.b.write_bytes(b'synthetic B')
        original = {k: {'sha256': r.digest(p), 'points': 1, 'channels': 1}
                    for k, p in (('A', self.a), ('B', self.b))}
        with zipfile.ZipFile(self.evidence, 'w') as z:
            z.writestr('physical/physical-summary.json', json.dumps(original))
            for filename in ('probe.cpp', 'reference.py'):
                z.write(r.ORACLE / filename, 'physical/' + filename)
        self.synthetic_sha = r.digest(self.evidence)

    def reject(self, text, out=None, commit='a'*40):
        with patch.object(r, 'build_probe') as build:
            with self.assertRaisesRegex(ValueError, text):
                r.run(self.source, self.evidence, out or self.out, commit)
            build.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_archive_identity(self):
        self.reject('archive SHA-256 differs')

    def test_wrong_input_hash(self):
        with patch.object(r, 'ARCHIVE_SHA', self.synthetic_sha):
            self.a.write_bytes(b'wrong bytes')
            self.reject('Input does not match')

    def test_missing_input(self):
        with patch.object(r, 'ARCHIVE_SHA', self.synthetic_sha):
            self.b.unlink()
            self.reject('Exactly two')

    def test_output_inside_source(self):
        self.reject('new private output', self.source / 'nested')

    def test_existing_output(self):
        existing = self.root / 'existing'
        existing.mkdir()
        self.reject('new private output', existing)
        self.assertEqual(list(existing.iterdir()), [])

    def test_checkout_identity(self):
        # The synthetic archive is permitted only in this negative test.
        with patch.object(r, 'ARCHIVE_SHA', self.synthetic_sha), patch.object(r, 'git', return_value='b'*40):
            self.reject('requested candidate commit')

    def test_dirty_checkout(self):
        with patch.object(r, 'ARCHIVE_SHA', self.synthetic_sha), patch.object(r, 'git', side_effect=['a'*40, ' M src/core.cpp']):
            self.reject('Tracked source changes')


if __name__ == '__main__':
    unittest.main()
