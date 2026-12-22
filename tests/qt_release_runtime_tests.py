"""Local synthetic fail-closed tests; no real native binary is certified here."""
import hashlib
import json
from pathlib import Path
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
        inputs = dict(qt.source.inputs(), target=target,
                      flags=qt.qt.FLAGS + (qt.qt.MAC if mac else qt.qt.WIN))
        sdk = dict(inputs=inputs, producer='c'*40, run='456', commit='a'*40, run_id='123')
        names = (['Contents/Frameworks/Qt'+m+'.framework/Versions/A/Qt'+m
                  for m in ('Core','Gui','Widgets','Svg')] + ['Contents/PlugIns/platforms/libqcocoa.dylib']
                 if mac else ['Qt6'+m+'.dll' for m in ('Core','Gui','Widgets','Network','Svg')]
                 + ['platforms/qwindows.dll'])
        binary = bytes.fromhex('cffaedfe') if mac else b'MZ'
        files = {name: binary+name.encode() for name in names}
        rows = [dict(path=name, sha256=hashlib.sha256(data).hexdigest(),
                     sdk_sha256=hashlib.sha256(data).hexdigest()) for name,data in files.items()]
        return files, dict(sdk_receipt=sdk, source_asset=qt.SOURCE_NAME, runtime=rows)

    def check(self, target, files, receipt, extra=(), error=None, source=None):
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
                    qt.verify_zip(path,target,'a'*40,'123',source)
            else:
                qt.verify_zip(path,target,'a'*40,'123',source)

    def test_valid_windows_and_mac(self):
        for target in ('windows-x64','macos-arm64'):
            self.check(target,*self.fixture(target))

    def test_source_binding(self):
        target = 'windows-arm64'
        files, receipt = self.fixture(target)
        name = 'Qt-LICENSES/LGPL-3.0-only.txt'
        source = dict(sha256='f'*64, licenses={name: hashlib.sha256(b'license').hexdigest()})
        files['third_party/' + name] = b'license'
        files['third_party/' + qt.SOURCE_NAME + '.json'] = json.dumps(source)
        files['third_party/qt-sdk.json'] = json.dumps(receipt['sdk_receipt'])
        files['third_party/NOTICE.txt'] = 'SHA-256 ' + source['sha256']
        self.check(target, files, receipt, source=source)
        self.check(target, files, receipt, source=dict(source, sha256='e'*64),
                   error='corresponding source')
        files['third_party/' + name] = b'altered'
        self.check(target, files, receipt, source=source, error='license mismatch')

    def test_wrong_machine(self):
        files, receipt = self.fixture('windows-x64')
        receipt['sdk_receipt']['inputs']['target'] = 'windows-arm64'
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
        self.assertEqual(text.count('printf \'QT_ROOT=%s\\n\' "$RUNNER_TEMP/qt6121/verified/sdk" >> "$GITHUB_ENV"'),1)
        self.assertEqual(text.count('scripts/qt6121.py restore'), 2)
        self.assertNotIn('aqt install-qt',text)
        self.assertLess(text.index('>> "$GITHUB_ENV"',text.index('Restore pinned Qt SDK and exact corresponding source archive')),
                        text.index('Configure Apple Silicon build'))


if __name__ == '__main__':
    unittest.main()
