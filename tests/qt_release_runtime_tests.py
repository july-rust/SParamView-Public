"""Local synthetic fail-closed tests; no real native binary is certified here."""
import hashlib
import json
from pathlib import Path
import re
import sys
import tempfile
import unittest
import warnings
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import qt_release_runtime as qt


class QtReleaseRuntime(unittest.TestCase):
    def fixture(self, target):
        mac = target == 'macos-arm64'
        sdk = dict(status='PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS', target=target,
                   machine='arm64' if mac else 'amd64', qt_version='6.8.5', patches=35,
                   upstream_ctest_count=8, svg_deeply_nested_rows=8,
                   source_diff_sha256_normalized=qt.DIFFS.copy(), commit='a'*40, run_id='123')
        names = (['Contents/Frameworks/Qt'+m+'.framework/Versions/A/Qt'+m
                  for m in ('Core','Gui','Widgets','Svg')] + ['Contents/PlugIns/platforms/libqcocoa.dylib']
                 if mac else ['Qt6'+m+'.dll' for m in ('Core','Gui','Widgets','Network','Svg')]
                 + ['platforms/qwindows.dll'])
        binary = bytes.fromhex('cffaedfe') if mac else b'MZ'
        files = {name: binary+name.encode() for name in names}
        rows = [dict(path=name, sha256=hashlib.sha256(data).hexdigest(),
                     sdk_sha256=hashlib.sha256(data).hexdigest()) for name,data in files.items()]
        return files, dict(sdk_receipt=sdk, source_asset=qt.SOURCE_NAME, runtime=rows)

    def check(self, target, files, receipt, extra=(), error=None):
        mac = target == 'macos-arm64'
        prefix = 'SParamView.app/' if mac else ''
        key = prefix + ('Contents/Resources/' if mac else '') + qt.RECEIPT
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'package.zip'
            with warnings.catch_warnings():
                warnings.simplefilter('ignore', UserWarning)
                with zipfile.ZipFile(path, 'w') as z:
                    z.writestr(key, json.dumps(receipt))
                    for name,data in list(files.items())+list(extra):
                        z.writestr(prefix+name,data)
            if error:
                with self.assertRaisesRegex(ValueError, error):
                    qt.verify_zip(path,target,'a'*40,'123')
            else:
                qt.verify_zip(path,target,'a'*40,'123')

    def test_valid_windows_and_mac(self):
        for target in ('windows-x64','macos-arm64'):
            self.check(target,*self.fixture(target))

    def test_wrong_machine(self):
        files, receipt = self.fixture('windows-x64')
        receipt['sdk_receipt']['machine'] = 'arm64'
        self.check('windows-x64',files,receipt,error='Invalid pinned Qt SDK')

    def test_missing_network_receipt(self):
        files, receipt = self.fixture('windows-x64')
        receipt['runtime'] = [r for r in receipt['runtime'] if r['path'] != 'Qt6Network.dll']
        self.check('windows-x64',files,receipt,error='Missing or duplicate')

    def test_unrecorded_windows_plugin(self):
        files, receipt = self.fixture('windows-x64')
        files['platforms/extra.dll'] = b'MZ'
        self.check('windows-x64',files,receipt,error='inventory differs')

    def test_unrecorded_mac_plugin(self):
        files, receipt = self.fixture('macos-arm64')
        files['Contents/PlugIns/imageformats/extra.dylib'] = bytes.fromhex('cffaedfe')
        self.check('macos-arm64',files,receipt,error='inventory differs')

    def test_missing_binary(self):
        files, receipt = self.fixture('macos-arm64')
        del files[next(iter(files))]
        self.check('macos-arm64',files,receipt,error='inventory differs')

    def test_changed_binary(self):
        files, receipt = self.fixture('windows-x64')
        files['Qt6Core.dll'] = b'MZ altered'
        self.check('windows-x64',files,receipt,error='hash mismatch')

    def test_duplicate_zip_member(self):
        files, receipt = self.fixture('windows-x64')
        self.check('windows-x64',files,receipt,extra=[('qt6core.DLL',b'MZ')],error='Duplicate package')

    def test_stale_commit(self):
        files, receipt = self.fixture('windows-x64')
        receipt['sdk_receipt']['commit'] = 'b'*40
        self.check('windows-x64',files,receipt,error='Invalid pinned Qt SDK')

    def test_workflow_route(self):
        text = (ROOT/'.github/workflows/release-3platform.yml').read_text()
        self.assertNotRegex(text,r'(?m)^ {6}\w+:.*\$\{\{\s*runner\.')
        self.assertEqual(text.count('printf \'QT_ROOT=%s\\n\' "$RUNNER_TEMP/qt-release-build/sdk" >> "$GITHUB_ENV"'),1)
        self.assertEqual(text.count('--sdk-only'),2)
        self.assertNotIn('aqt install-qt',text)
        self.assertLess(text.index('>> "$GITHUB_ENV"',text.index('Build pinned Qt SDK and exact corresponding source archive')),
                        text.index('Configure Apple Silicon build'))


if __name__ == '__main__':
    unittest.main()
