"""Exercise the real byte checker using synthetic assets only."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
from verify_predecessor_bytes import verify_downloads


class AssetByteChecks(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.file = self.root / 'test.zip'
        self.file.write_bytes(b'abc')
        self.assets = [dict(name=self.file.name, id=123, size=3,
                            digest='sha256:' + hashlib.sha256(b'abc').hexdigest())]

    def test_match(self):
        self.assertEqual(verify_downloads(self.root, self.assets)[0]['status'], 'PASS')

    def test_same_size_tamper(self):
        self.file.write_bytes(b'abd')
        self.assertEqual(verify_downloads(self.root, self.assets)[0]['status'], 'FAIL')

    def test_size_tamper(self):
        self.file.write_bytes(b'abcd')
        self.assertEqual(verify_downloads(self.root, self.assets)[0]['status'], 'FAIL')

    def test_missing(self):
        self.file.unlink()
        with self.assertRaises(ValueError):
            verify_downloads(self.root, self.assets)

    def test_extra(self):
        (self.root / 'unexpected').write_bytes(b'')
        with self.assertRaises(ValueError):
            verify_downloads(self.root, self.assets)

    def test_symlink(self):
        self.file.unlink()
        self.file.symlink_to(self.root / 'missing')
        with self.assertRaises(ValueError):
            verify_downloads(self.root, self.assets)

    def test_duplicate_baseline(self):
        with self.assertRaises(ValueError):
            verify_downloads(self.root, self.assets * 2)

    def test_unsafe_baseline(self):
        self.assets[0]['name'] = '../test.zip'
        with self.assertRaises(ValueError):
            verify_downloads(self.root, self.assets)


if __name__ == '__main__':
    unittest.main()
