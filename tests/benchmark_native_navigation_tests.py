"""Synthetic tests of the disposable common-runtime comparison fixture."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent/'audit022'))
from benchmark_native_navigation import controlled_bundle, sha


class ControlledRuntime(unittest.TestCase):
    def fixture(self, root, executable, runtime):
        files = {'tests/si_navigation_tests.exe': executable,
                 'Qt6Core.dll': runtime, 'platforms/qwindows.dll': runtime,
                 'tests/fonts/NanumGothic-Regular.ttf': b'font1',
                 'tests/fonts/NotoSansJP-Variable.ttf': b'font2'}
        for name, data in files.items():
            path = root/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)

    def test_common_runtime_and_originals_preserved(self):
        with tempfile.TemporaryDirectory() as tmp:
            b,h,d = [Path(tmp)/name for name in ('base','head','control')]
            self.fixture(b,b'old executable',b'old Qt')
            self.fixture(h,b'new executable',b'new Qt')
            receipt = controlled_bundle(b,h,d)
            self.assertEqual((d/'tests/si_navigation_tests.exe').read_bytes(),b'old executable')
            self.assertEqual((h/'tests/si_navigation_tests.exe').read_bytes(),b'new executable')
            self.assertEqual((b/'Qt6Core.dll').read_bytes(),b'old Qt')
            self.assertEqual((d/'Qt6Core.dll').read_bytes(),b'new Qt')
            self.assertEqual(receipt['common_runtime_dll_hashes']['Qt6Core.dll'],sha(h/'Qt6Core.dll'))
            with self.assertRaisesRegex(ValueError,'Invalid controlled'):
                controlled_bundle(b,h,d)

    def test_mismatched_font_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            b,h,d = [Path(tmp)/name for name in ('base','head','control')]
            self.fixture(b,b'old',b'old Qt')
            self.fixture(h,b'new',b'new Qt')
            (b/'tests/fonts/NanumGothic-Regular.ttf').write_bytes(b'different')
            with self.assertRaisesRegex(ValueError,'Font bytes differ'):
                controlled_bundle(b,h,d)
            self.assertFalse(d.exists())

    def test_application_dll_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            b,h,d = [Path(tmp)/name for name in ('base','head','control')]
            self.fixture(b,b'old',b'old Qt')
            self.fixture(h,b'new',b'new Qt')
            (b/'si_core.dll').write_bytes(b'private')
            with self.assertRaisesRegex(ValueError,'Unexpected application DLL'):
                controlled_bundle(b,h,d)
            self.assertFalse(d.exists())


if __name__ == '__main__':
    unittest.main()
