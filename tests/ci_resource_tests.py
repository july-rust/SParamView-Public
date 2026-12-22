"""Exercise the actual release scope step offline, without building Qt or the app."""
import contextlib
import io
import json
import os
from pathlib import Path
import re
import runpy
import sys
import tempfile
import textwrap
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
WORKFLOW = '.github/workflows/release-3platform.yml'
SOURCE = (ROOT / WORKFLOW).read_text(encoding='utf-8')
JOBS = dict(re.findall(r'^  ([\w-]+):\n((?:    .*\n|\n)+)', SOURCE.split('\njobs:\n')[1], re.M))
PRODUCT = 'src/core.cpp'


class ResourceContracts(unittest.TestCase):
    def scope(self, event, paths, unpublished=False):
        # Use the checked-in heredoc. Replace only Git and the publication API.
        step = JOBS['prepare'].split('id: scope\n')[1]
        program = step.split("python3 - <<'PY'\n")[1].split('\n          PY\n')[0]
        base = {'ref': 'main', 'sha': 'a' * 40}
        payload = {'before': base['sha'], 'pull_request': {'base': base}}
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            script = root / 'scope.py'
            script.write_text(textwrap.dedent(program), encoding='utf-8')
            (root / 'event').write_text(json.dumps(payload), encoding='utf-8')
            env = dict(GITHUB_REPOSITORY='example/project', SPARAMVIEW_VERSION='1.5.0',
                       GITHUB_REF='refs/heads/main' if event == 'push' else 'refs/pull/1/merge',
                       GITHUB_EVENT_NAME=event, GITHUB_EVENT_PATH=str(root / 'event'),
                       GITHUB_OUTPUT=str(root / 'output'), GITHUB_STEP_SUMMARY=str(root / 'summary'))
            diff = b''.join(p.encode() + b'\0' for p in paths)
            with patch.dict(os.environ, env), patch('subprocess.check_output', return_value=diff), \
                    patch('scripts.publish_release.publication_needed', return_value=unpublished), \
                    contextlib.redirect_stdout(io.StringIO()):
                runpy.run_path(str(script))
            flags = dict(line.split('=') for line in (root / 'output').read_text().splitlines())
            self.assertEqual(set(flags), {'full_ci', 'rss_ci', 'candidate', 'promote', 'calc_ci',
                                          'routing', 'sdk_ci', 'modern'})
            self.assertLessEqual(set(flags.values()), {'true', 'false'})
            self.assertEqual(flags.pop('modern'), 'true')
            return {key for key, value in flags.items() if value == 'true'}

    def test_new_version_builds_once(self):
        for paths in ([PRODUCT], ['docs/Release_1.5.0.md'], [WORKFLOW]):
            with self.subTest(paths=paths):
                self.assertEqual(self.scope('pull_request', paths, True),
                                 {'full_ci', 'rss_ci', 'candidate'})
                self.assertEqual(self.scope('push', paths, True), {'promote'})

    def test_published_version(self):
        for event in ('pull_request', 'push'):
            for paths, expected in [
                    (['docs/README.md'], set()),
                    ([WORKFLOW, 'tests/ci_resource_tests.py'], {'routing'}),
                    ([WORKFLOW, ".github/workflows/qt6121-app.yml", "scripts/qt6121_app.py",
                      "scripts/qt6121_package.py", "cmake/Qt6121.cmake"], {"routing"}),
                    (['.github/workflows/qt-sdk.yml'], {'sdk_ci'}),
                    ([PRODUCT, WORKFLOW], {'full_ci', 'rss_ci'}),
                    ([], {'full_ci', 'rss_ci'})]:
                with self.subTest(event=event, paths=paths):
                    self.assertEqual(self.scope(event, paths), expected)

    def test_missing_calc_is_unverified_and_blocks_ci(self):
        script = ROOT / 'tests/run_calc_qualification.py'
        with tempfile.TemporaryDirectory() as directory, patch.dict(os.environ, GITHUB_ACTIONS='true'), \
                patch('shutil.which', return_value=None), patch.object(Path, 'exists', return_value=False), \
                patch.object(sys, 'argv', [str(script), str(script), directory]), \
                contextlib.redirect_stdout(io.StringIO()), self.assertRaises(SystemExit) as result:
            runpy.run_path(str(script))
        self.assertEqual(result.exception.code, 2)

    def test_calc_scope(self):
        for path in ('.github/actions/setup-calc/action.yml', 'tests/run_calc_qualification.py'):
            for event in ('pull_request', 'push'):
                self.assertEqual(self.scope(event, [path, WORKFLOW]), {'routing', 'calc_ci'})
                self.assertEqual(self.scope(event, [path, PRODUCT]), {'full_ci', 'rss_ci'})
            self.assertEqual(self.scope('pull_request', [path], True),
                             {'full_ci', 'rss_ci', 'candidate'})
        focused = JOBS['calc-check']
        self.assertIn("if: needs.prepare.outputs.calc_ci == 'true'", focused)
        self.assertIn('-DSI_BUILD_GUI=OFF', focused)
        self.assertIn('--target si_spreadsheet_probe', focused)
        for job in ('windows', 'macos-arm64', 'calc-check'):
            self.assertEqual(JOBS[job].count('uses: ./.github/actions/setup-calc'), 1)
            self.assertEqual(JOBS[job].count('tests/run_calc_qualification.py'), 1)
            self.assertIn('timeout-minutes: 8\n        uses: ./.github/actions/setup-calc', JOBS[job])
        self.assertNotIn('setup-calc', JOBS['windows-arm64-native'])
        self.assertNotIn('setup-calc', JOBS['release'])

    def test_codeql_cpp_extraction(self):
        scan = (ROOT / '.github/workflows/codeql-cpp.yml').read_text(encoding='utf-8')
        build = scan.split('Build all C++ targets for CodeQL extraction', 1)[1].split('\n      - name:', 1)[0]
        for option in ('-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG',
                       '-DSI_BUILD_GUI=ON', 'workers=$(nproc)', 'if (( workers > 4 )); then workers=4; fi'):
            self.assertIn(option, build)
        commands = [line.strip() for line in build.splitlines() if line.strip().startswith('cmake --build')]
        extra_targets = 'si_audit022_physical si_codeql_qualification_sources si_codeql_windows_short_write_sources'
        self.assertEqual(commands, [
            'cmake --build build-codeql --parallel "$workers"',
            f'cmake --build build-codeql --target {extra_targets} --parallel "$workers"',
        ])
        for guard in ("'manual'", 'queries: security-and-quality', 'if missing:', 'if failures:'):
            self.assertIn(guard, scan)

    def test_codeql_automation_scope(self):
        workflow = '.github/workflows/codeql-cpp.yml'
        for path, flag in [(workflow, 'routing'), ('scripts/promote_candidate.py', 'routing'),
                           ('tests/run_calc_qualification.py', 'routing'),
                           ('.github/workflows/qt-sdk.yml', 'sdk_ci')]:
            with self.subTest(path=path):
                focused = self.scope('pull_request', [path, WORKFLOW, 'docs/CI.md'])
                self.assertIn(flag, focused)
                self.assertFalse(focused & {'full_ci', 'rss_ci', 'candidate', 'promote'})
                for extra in (PRODUCT, 'include/si/core.hpp', 'CMakeLists.txt', 'unknown'):
                    self.assertEqual(self.scope('pull_request', [path, extra]), {'full_ci', 'rss_ci'})
                self.assertEqual(self.scope('pull_request', [path], True),
                                 {'full_ci', 'rss_ci', 'candidate'})
        self.assertEqual(self.scope('pull_request', ['scripts/stress_test.py']), {'rss_ci'})
        self.assertEqual(self.scope('workflow_dispatch', []), {'full_ci', 'rss_ci'})

        caller = ' '.join(JOBS['release-codeql'].split())
        self.assertIn("github.event_name == 'schedule'", caller)
        self.assertIn("automation_pr: >- ${{ github.event_name == 'pull_request' && github.base_ref == 'main' && "
                      "needs.prepare.outputs.full_ci == 'false' && needs.prepare.outputs.rss_ci == 'false' && "
                      "needs.prepare.outputs.candidate == 'false' && needs.prepare.outputs.promote == 'false' && "
                      "(needs.prepare.outputs.routing == 'true' || needs.prepare.outputs.sdk_ci == 'true') }}", caller)
        scan = ' '.join((ROOT / workflow).read_text(encoding='utf-8').split())
        self.assertIn('automation_pr: type: boolean default: false', scan)
        self.assertIn("""fromJSON(github.event_name == 'pull_request' && github.base_ref == 'main' && """
                      """inputs.automation_pr == true && '["python","actions"]' || '["c-cpp","python","actions"]')""", scan)
        self.assertIn("build-mode: ${{ matrix.language == 'c-cpp' && 'manual' || 'none' }}", scan)
        for required in ('queries: security-and-quality', 'category: /language:${{ matrix.language }}',
                         'wait-for-processing: true', 'set(latest) != {(key, category) for category in expected}',
                         '("actions", "python", "c-cpp")', 'if missing:', 'if failures:'):
            self.assertIn(required, scan)

    def test_expensive_jobs_are_gated(self):
        for name in ('windows', 'windows-arm64-native', 'macos-arm64', 'quality', 'audit022-linux-gui'):
            self.assertRegex(JOBS[name], r"(?m)^    if: needs.prepare.outputs.full_ci == 'true'$")
        self.assertIn("if: needs.prepare.outputs.rss_ci == 'true'", JOBS['rss-measurement'])
        self.assertIn("needs.prepare.outputs.candidate == 'true'", JOBS['candidate-qualification'])
        self.assertIn("needs.prepare.outputs.promote == 'true'", JOBS['release-codeql'])
        self.assertIn("needs.release-codeql.result == 'success'", JOBS['release'])
        self.assertIn("needs.prepare.outputs.promote == 'true'", JOBS['release'])
        self.assertIn('run: python3 scripts/promote_candidate.py', JOBS['release'])
        self.assertNotRegex(JOBS['release'], r'qt_685_native_build|cmake|build_windows|qt_sdk_reuse')

    def test_sdk_lookup_precedes_native_build(self):
        for name in ('windows', 'macos-arm64'):
            job = JOBS[name]
            lookup = job.split('      - name: Require verified Qt SDK\n')[1].split('\n      - ')[0]
            self.assertNotRegex(lookup, r'\bif:|continue-on-error')
            self.assertIn('scripts/qt6121.py restore', lookup)
            build = 'build_windows.ps1' if name == 'windows' else 'Configure Apple Silicon build'
            self.assertLess(job.index('qt6121.py restore'), job.index(build))
            self.assertNotRegex(job, r'qt_685_native_build|qt6121\.py (build|refresh)')
            self.assertIn('needs: [prepare, quality, qt-source]', job)
            self.assertIn('name: qt6121-legal', job)
        self.assertIn('python rebuild.py verify', JOBS['qt-source'])


if __name__ == '__main__':
    unittest.main()
