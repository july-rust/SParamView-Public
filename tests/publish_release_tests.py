"""Release safety gates must stop before any package or remote mutation."""
import importlib.util
import json
import os
import tempfile
import zipfile
from pathlib import Path
import unittest
from unittest.mock import patch

spec=importlib.util.spec_from_file_location('publisher',Path(__file__).parents[1]/'scripts/publish_release.py')
publisher=importlib.util.module_from_spec(spec)
spec.loader.exec_module(publisher)

class ReleaseSafety(unittest.TestCase):
    def test_public_inventory_and_checksums(self):
        qt = 'SParamView_Qt_6.12.1_Corresponding_Source.tar.gz'
        downloads = {qt, 'SParamView_Windows_x64_v1.5.1.zip',
                     'SParamView_Windows_ARM64_v1.5.1.zip',
                     'SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg'}
        evidence = {qt+'.json', 'SParamView_Windows_x64_QA_v1.5.1.zip',
                    'SParamView_macOS_AppleSilicon_arm64_v1.5.1.zip',
                    'report.json', 'unexpected.sha256'}
        with tempfile.TemporaryDirectory() as temp:
            internal, public = Path(temp)/'internal', Path(temp)/'public'
            internal.mkdir()
            for name in downloads | evidence:
                (internal/name).write_bytes(name.encode())
            with self.assertRaises(RuntimeError):
                publisher.stage_public_assets(internal, public, '1.5.1', 'missing.tar.gz')
            self.assertFalse(public.exists())
            result = publisher.stage_public_assets(internal, public, '1.5.1', qt)
            self.assertEqual(set(result), downloads | {'SHA256SUMS.txt'})
            self.assertEqual(result, {p.name: publisher.sha(p) for p in public.iterdir()})
            self.assertEqual({p.name for p in internal.iterdir()}, evidence)
            self.assertEqual((public/'SHA256SUMS.txt').read_bytes(),
                             ''.join(f'{result[n]}  {n}\n' for n in sorted(downloads)).encode())

    def test_reject_extra_duplicate_and_missing_remote_assets(self):
        expected = {'app.zip': 'digest'}
        app = {'name': 'app.zip'}
        publisher.check_remote_inventory([], expected, complete=False)
        publisher.check_remote_inventory([app], expected, complete=True)
        for items in ([app, {'name': 'qa.zip'}], [app, app], []):
            with self.assertRaises(RuntimeError):
                publisher.check_remote_inventory(items, expected, complete=True)
        with self.assertRaises(RuntimeError):
            publisher.check_remote_inventory([{'name': 'qa.zip'}], expected, complete=False)

    def test_022_missing_receipt_blocks_new_version_before_remote_write(self):
        with tempfile.TemporaryDirectory() as folder:
            missing = str(Path(folder)/'absent-receipt.json')
            with patch.object(publisher,'AUDIT_022_RECEIPT',missing):
                self.stopped([], '022 final qualification receipt missing',
                             {'SPARAMVIEW_VERSION':'1.4.5'})

    def test_022_qualification_requires_exact_ids_verdicts_and_tree(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'receipt.json'
            def entries(ids,status):
                return {i:dict(status=status,evidence='test-only receipt') for i in ids}
            receipt=dict(schema=1,version='1.4.5',status='QUALIFIED',source_tree_sha256='a'*64,
                         defects=entries(publisher.AUDIT_022_DEFECTS,'PASS'),
                         physical_limitations=entries(publisher.AUDIT_022_LIMITS,'LIMITATION_QUALIFIED'),
                         gates=entries(publisher.AUDIT_022_GATES,'PASS'))
            with patch.object(publisher,'qualification_tree_fingerprint',return_value='a'*64):
                path.write_text(json.dumps(receipt))
                publisher.require_022_release_qualification('1.4.5',path)
                for key in ('private_s36p_replay','full_source_audit'):
                    receipt['gates'][key]['status']='BLOCKED'
                    path.write_text(json.dumps(receipt))
                    with self.assertRaisesRegex(RuntimeError,key):
                        publisher.require_022_release_qualification('1.4.5',path)
                    receipt['gates'][key]['status']='PASS'
                receipt['defects']['ADV-01']['evidence']=''
                path.write_text(json.dumps(receipt))
                with self.assertRaisesRegex(RuntimeError,'ADV-01'):
                    publisher.require_022_release_qualification('1.4.5',path)
                receipt['defects']['ADV-01']['evidence']='test-only receipt'
                receipt['source_tree_sha256']='b'*64
                path.write_text(json.dumps(receipt))
                with self.assertRaisesRegex(RuntimeError,'source tree differs'):
                    publisher.require_022_release_qualification('1.4.5',path)
                publisher.require_022_release_qualification('1.4.4',path)

    def test_021_ci_only_existing_release(self):
        official = dict(draft=False, prerelease=False, tag_name='v1.4.3',
                        target_commitish='a'*40)
        ref = dict(object=dict(type='commit', sha='a'*40))
        with patch.object(publisher, 'api', side_effect=[official, ref]) as api:
            self.assertFalse(publisher.publication_needed('owner/repo', '1.4.3'))
            self.assertEqual(api.call_count, 2)
            for call in api.call_args_list:
                self.assertEqual(len(call.args), 1)
                self.assertEqual(call.kwargs, {'missing': True})
        for bad_ref in (None, dict(object=dict(type='commit', sha='b'*40))):
            with patch.object(publisher, 'api', side_effect=[official, bad_ref]):
                with self.assertRaisesRegex(RuntimeError, 'identity'):
                    publisher.publication_needed('owner/repo', '1.4.3')

    def test_021_ci_new_or_draft_release_and_api_error(self):
        for existing in (None, dict(draft=True)):
            with patch.object(publisher, 'api', return_value=existing):
                self.assertTrue(publisher.publication_needed('owner/repo', '1.4.4'))
        with patch.object(publisher, 'api', side_effect=RuntimeError('HTTP 403')):
            with self.assertRaisesRegex(RuntimeError, '403'):
                publisher.publication_needed('owner/repo', '1.4.4')


    def test_gui_and_csv_evidence_survives_release_packaging(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)/'evidence'; root.mkdir()
            samples = {'dialog.png': b'PNG evidence', 'source.csv': b'original,00123\r\n',
                       'saved.csv': b'original,00123\n', 'cells.tsv': b'1\t2\tSTRING',
                       'results.json': b'{"status":"PASS"}'}
            for name, data in samples.items(): (root/name).write_bytes(data)
            (root/'profile').mkdir(); (root/'profile'/'private.json').write_text('{}')
            archive=Path(folder)/'evidence.zip'
            publisher.write_validation_evidence(archive,[root])
            with zipfile.ZipFile(archive) as z:
                self.assertEqual({Path(n).name for n in z.namelist()},set(samples))
                for name in z.namelist(): self.assertEqual(z.read(name),samples[Path(name).name])

    def test_windows_user_and_qa_packages_are_distinct(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)/'full'; root.mkdir()
            output = Path(folder)/'out'
            samples = {'SParamView.exe': b'app', 'tools/si_cli.exe': b'cli',
                       'tests/si_v130_touchstone_tests.exe': b'test',
                       'tests/fonts/font.ttf': b'font', 'Run_Windows_Verification.cmd': b'qa',
                       'platforms/qwindows.dll': b'plugin', 'LICENSE': b'license',
                       'COPYRIGHT.txt': b'copyright', 'build-provenance.json': b'{"version":"1.3.5","commit":"abc"}'}
            for name, data in samples.items():
                path=root/name; path.parent.mkdir(parents=True, exist_ok=True); path.write_bytes(data)
            with patch.dict(os.environ, {'GITHUB_SHA':'abc'}):
                inventory=publisher.stage_windows_packages(root,output,'1.3.5','x64')
            user,qa=publisher.verify_windows_candidate(output,'1.3.5','abc','x64')
            with zipfile.ZipFile(user) as z:
                self.assertEqual(set(z.namelist()),{n for n in samples if not n.startswith('tests/') and n!='Run_Windows_Verification.cmd'})
            with zipfile.ZipFile(qa) as z:
                self.assertEqual(set(z.namelist()),set(samples))
            self.assertLess(inventory['user_uncompressed_bytes'],inventory['full_uncompressed_bytes'])
            user.write_bytes(user.read_bytes()+b'tampered')
            with self.assertRaisesRegex(RuntimeError,'digest mismatch'):
                publisher.verify_windows_candidate(output,'1.3.5','abc','x64')

    def stopped(self, answers, message, environment=None):
        env=dict(SPARAMVIEW_VERSION='1.2.4a',GITHUB_SHA='a'*40,GITHUB_REPOSITORY='owner/repo',
                 GITHUB_REF='refs/heads/main',GITHUB_EVENT_NAME='push',GITHUB_RUN_ID='42')
        env.update(environment or {})
        with patch.dict(os.environ,env), patch.object(publisher.subprocess,'check_output',return_value='a'*40), \
             patch.object(publisher,'api',side_effect=answers) as api:
            with self.assertRaisesRegex(RuntimeError,message):publisher.main()
            for call in api.call_args_list:
                self.assertEqual(len(call.args),1,'A failed gate attempted a remote write')
    def test_foreign_tag(self):
        self.stopped([None,{'object':{'type':'commit','sha':'b'*40}}],'another object')
    def test_published_release_immutable(self):
        self.stopped([{'draft':False},{'object':{'type':'commit','sha':'a'*40}}],'already exists')
    def test_unpinned_draft(self):
        self.stopped([{'draft':True},None],'no pinned tag')
    def test_skipped_gate_not_pass(self):
        self.stopped([None,None,{'jobs':[]}],'did not succeed')
    def test_pr_never_publishes(self):
        self.stopped([],'main push',{'GITHUB_EVENT_NAME':'pull_request'})
    def test_provenance(self):
        publisher.check_provenance({'version':'1.2.4a','commit':'abc'},'1.2.4a','abc')
        for data in [{'version':'1.2.3','commit':'abc'},{'version':'1.2.4a','commit':'def'}]:
            with self.assertRaises(RuntimeError):publisher.check_provenance(data,'1.2.4a','abc')


    def test_legacy_release_retirement_requires_verified_new_assets(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        replacement = {'draft': True, 'prerelease': False,
                       'tag_name': 'v1.2.4a', 'target_commitish': 'a'*40,
                       'assets': [{'name': 'sample.zip'}]}
        with patch.object(publisher, 'api', side_effect=[
                replacement, {'object': {'sha': 'a'*40}}]), \
             patch.object(publisher, 'gh') as gh:
            with self.assertRaisesRegex(RuntimeError, 'not fully verified'):
                publisher.retire_v124_after_v124a_published(
                    endpoint, 'july-rust/SParamView-Public',
                    '1.2.4a', 'a'*40, {'sample.zip'})
            gh.assert_not_called()

    def test_legacy_release_retirement_requires_pinned_old_tag(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        replacement = {'draft': False, 'prerelease': False,
                       'tag_name': 'v1.2.4a', 'target_commitish': 'a'*40,
                       'assets': [{'name': 'sample.zip'}]}
        old = {'id': 411355784, 'tag_name': 'v1.2.4'}
        old_ref = {'object': {'sha': 'b'*40, 'type': 'commit'}}
        with patch.object(publisher, 'api', side_effect=[
                replacement, {'object': {'sha': 'a'*40}}, old, old_ref]), \
             patch.object(publisher, 'gh') as gh:
            with self.assertRaisesRegex(RuntimeError, 'tag that moved'):
                publisher.retire_v124_after_v124a_published(
                    endpoint, 'july-rust/SParamView-Public',
                    '1.2.4a', 'a'*40, {'sample.zip'})
            gh.assert_not_called()

    def test_legacy_retirement_deletes_release_then_tag(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        replacement = {'draft': False, 'prerelease': False,
                       'tag_name': 'v1.2.4a', 'target_commitish': 'a'*40,
                       'assets': [{'name': 'sample.zip'}]}
        old = {'id': 411355784, 'tag_name': 'v1.2.4'}
        old_ref = {'object': {'type': 'commit',
                             'sha': '92fe88c83fd1171c8171b04660c95bfebc723264'}}
        with patch.object(publisher, 'api', side_effect=[
                replacement, {'object': {'sha': 'a'*40}},
                old, old_ref, None, None]), \
             patch.object(publisher, 'gh') as gh:
            publisher.retire_v124_after_v124a_published(
                endpoint, 'july-rust/SParamView-Public',
                '1.2.4a', 'a'*40, {'sample.zip'})
            self.assertEqual(gh.call_count, 2)
            self.assertEqual(gh.call_args_list[0].args,
                             ('api', '--method', 'DELETE', endpoint+'/releases/411355784'))
            self.assertEqual(gh.call_args_list[1].args,
                             ('api', '--method', 'DELETE', endpoint+'/git/refs/tags/v1.2.4'))


    def test_existing_v124a_is_preserved_for_ci_only_changes(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        old = '139b05fb112aec3aba4637a32eec48d1cc796672'
        existing = dict(id=411430037,tag_name='v1.2.4a',draft=False,
                        target_commitish=old)
        ref = {'object': {'type':'commit','sha':old}}
        changed = {'status':'ahead','files': [
            {'status':'modified','filename':'tests/open_tests.cpp'},
            {'status':'modified','filename':'.github/workflows/release-3platform.yml'}]}
        with patch.object(publisher,'api',return_value=changed) as api:
            self.assertTrue(publisher.validated_ci_only_v124a(
                endpoint,'july-rust/SParamView-Public','1.2.4a',
                existing,ref,'b'*40))
            self.assertEqual(api.call_count,1)

    def test_existing_v124a_allows_repository_only_guide_updates(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        old = '139b05fb112aec3aba4637a32eec48d1cc796672'
        existing = dict(id=411430037,tag_name='v1.2.4a',draft=False,
                        target_commitish=old)
        ref = {'object': {'type':'commit','sha':old}}
        updated = {'status':'ahead','files': [
            {'status':'modified','filename':'docs/USER_GUIDE_KO.md'},
            {'status':'modified','filename':'docs/USER_GUIDE_EN.md'},
            {'status':'modified','filename':'docs/Revision_History.md'},
            {'status':'modified','filename':'docs/Release_1.2.4a.md'},
            {'status':'modified','filename':'README.md'}]}
        with patch.object(publisher,'api',return_value=updated):
            self.assertTrue(publisher.validated_ci_only_v124a(
                endpoint,'july-rust/SParamView-Public','1.2.4a',
                existing,ref,'b'*40))
        updated['files'].append({'status':'modified','filename':'README_FIRST.txt'})
        with patch.object(publisher,'api',return_value=updated):
            self.assertFalse(publisher.validated_ci_only_v124a(
                endpoint,'july-rust/SParamView-Public','1.2.4a',
                existing,ref,'b'*40))

    def test_existing_v124a_rejects_binary_changes_and_moved_tag(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        old = '139b05fb112aec3aba4637a32eec48d1cc796672'
        existing = dict(id=411430037,tag_name='v1.2.4a',draft=False,
                        target_commitish=old)
        ref = {'object': {'type':'commit','sha':old}}
        changed = {'status':'ahead','files': [
            {'status':'modified','filename':'src/tdr.cpp'}]}
        with patch.object(publisher,'api',return_value=changed):
            self.assertFalse(publisher.validated_ci_only_v124a(
                endpoint,'july-rust/SParamView-Public','1.2.4a',
                existing,ref,'b'*40))
        with patch.object(publisher,'api') as api:
            self.assertFalse(publisher.validated_ci_only_v124a(
                endpoint,'july-rust/SParamView-Public','1.2.4a',
                existing,{'object':{'type':'commit','sha':'c'*40}},'b'*40))
            api.assert_not_called()


    def test_published_ci_only_main_succeeds_without_release_mutation(self):
        old = '139b05fb112aec3aba4637a32eec48d1cc796672'
        new = 'b'*40
        repo = 'july-rust/SParamView-Public'
        env = dict(SPARAMVIEW_VERSION='1.2.4a',GITHUB_SHA=new,
                   GITHUB_REPOSITORY=repo,GITHUB_REF='refs/heads/main',
                   GITHUB_EVENT_NAME='push',GITHUB_RUN_ID='42')
        release = dict(id=411430037,tag_name='v1.2.4a',
                       draft=False,target_commitish=old)
        ref = {'object': {'type':'commit','sha':old}}
        comparison = {'status':'ahead','files': [
            {'status':'modified','filename':'tests/open_tests.cpp'}]}
        jobs = {'jobs': [dict(name=name,conclusion='success',html_url='https://example.invalid')
                         for name in ['Version and release consistency','Core quality gates',
                                      'Windows x64','Windows ARM64',
                                      'Native Windows ARM64 packaged-binary gate',
                                      'macOS Apple Silicon arm64']]}
        with patch.dict(os.environ,env), \
             patch.object(publisher.subprocess,'check_output',return_value=new), \
             patch.object(publisher,'api',side_effect=[release,ref,comparison,jobs]) as api, \
             patch.object(publisher,'gh') as gh:
            publisher.main()
            self.assertEqual(api.call_count,4)
            for call in api.call_args_list:
                self.assertEqual(len(call.args),1)
            gh.assert_not_called()


    def test_v130_docs_only_keeps_existing_release_immutable(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        old = 'dd4354367c49dc25912ed83bbeb41b284e29f616'
        release = dict(id=427408966, tag_name='v1.3.0', draft=False,
                       prerelease=False, target_commitish=old)
        ref = {'object': {'type': 'commit', 'sha': old}}
        changed = {'status': 'ahead', 'files': [
            {'status': 'modified', 'filename': 'README.md'},
            {'status': 'modified', 'filename': 'README_FIRST.txt'},
            {'status': 'modified', 'filename': 'docs/USER_GUIDE_KO.md'},
            {'status': 'modified', 'filename': 'docs/Release_1.3.0.md'},
            {'status': 'modified', 'filename': 'scripts/publish_release.py'},
            {'status': 'modified', 'filename': 'tests/publish_release_tests.py'}]}
        with patch.object(publisher, 'api', return_value=changed):
            self.assertTrue(publisher.validated_docs_only_v130(
                endpoint, 'july-rust/SParamView-Public', '1.3.0',
                release, ref, 'b'*40))
        changed['files'].append({'status': 'modified', 'filename': 'src/touchstone.cpp'})
        with patch.object(publisher, 'api', return_value=changed):
            self.assertFalse(publisher.validated_docs_only_v130(
                endpoint, 'july-rust/SParamView-Public', '1.3.0',
                release, ref, 'b'*40))
        changed['files'].pop()
        with patch.object(publisher, 'api', return_value=changed) as api:
            self.assertFalse(publisher.validated_docs_only_v130(
                endpoint, 'july-rust/SParamView-Public', '1.3.0',
                release, {'object': {'type': 'commit', 'sha': 'c'*40}}, 'b'*40))
            api.assert_not_called()

    def test_v130_docs_only_main_does_not_republish_assets(self):
        old = 'dd4354367c49dc25912ed83bbeb41b284e29f616'
        new = 'b'*40
        env = dict(SPARAMVIEW_VERSION='1.3.0', GITHUB_SHA=new,
                   GITHUB_REPOSITORY='july-rust/SParamView-Public',
                   GITHUB_REF='refs/heads/main', GITHUB_EVENT_NAME='push',
                   GITHUB_RUN_ID='42')
        release = dict(id=427408966,tag_name='v1.3.0', draft=False,
                       prerelease=False,target_commitish=old)
        ref = {'object': {'type': 'commit', 'sha': old}}
        comparison = {'status': 'ahead', 'files': [
            {'status': 'modified', 'filename': 'docs/Release_1.3.0.md'}]}
        jobs = {'jobs': [dict(name=name, conclusion='success',
                             html_url='https://example.invalid')
                         for name in ['Version and release consistency',
                                      'Core quality gates','Windows x64',
                                      'Windows ARM64',
                                      'Native Windows ARM64 packaged-binary gate',
                                      'macOS Apple Silicon arm64']]}
        with patch.dict(os.environ,env), \
             patch.object(publisher.subprocess,'check_output',return_value=new), \
             patch.object(publisher,'api',side_effect=[release,ref,comparison,jobs]) as api, \
             patch.object(publisher,'gh') as gh:
            publisher.main()
            self.assertEqual(api.call_count,4)
            self.assertTrue(all(len(call.args)==1 for call in api.call_args_list))
            gh.assert_not_called()

    def test_v131_ci_only_maintenance_is_pinned_and_immutable(self):
        endpoint = 'repos/july-rust/SParamView-Public'
        tagged = '54f0fd40173dd60f452096832adcfb736d21b4f1'
        release = dict(id=427525263, tag_name='v1.3.1', draft=False,
                       prerelease=False, target_commitish=tagged)
        ref = {'object': {'type': 'commit', 'sha': tagged}}
        changes = {'status': 'ahead', 'files': [
            {'status': 'modified', 'filename': '.github/workflows/release-3platform.yml'},
            {'status': 'modified', 'filename': 'scripts/publish_release.py'},
            {'status': 'modified', 'filename': 'tests/publish_release_tests.py'}]}
        with patch.object(publisher, 'api', return_value=changes):
            self.assertTrue(publisher.validated_ci_only_v131(
                endpoint, 'july-rust/SParamView-Public', '1.3.1',
                release, ref, 'b'*40))
        changes['files'].append({'status': 'modified', 'filename': 'src/cache_session.hpp'})
        with patch.object(publisher, 'api', return_value=changes):
            self.assertFalse(publisher.validated_ci_only_v131(
                endpoint, 'july-rust/SParamView-Public', '1.3.1',
                release, ref, 'b'*40))
        changes['files'].pop()
        with patch.object(publisher, 'api') as api:
            self.assertFalse(publisher.validated_ci_only_v131(
                endpoint, 'july-rust/SParamView-Public', '1.3.1',
                release, {'object': {'type': 'commit', 'sha': 'c'*40}}, 'b'*40))
            api.assert_not_called()

    def test_v131_ci_only_main_cannot_mutate_release(self):
        old = '54f0fd40173dd60f452096832adcfb736d21b4f1'
        new = 'b'*40
        env = dict(SPARAMVIEW_VERSION='1.3.1', GITHUB_SHA=new,
                   GITHUB_REPOSITORY='july-rust/SParamView-Public',
                   GITHUB_REF='refs/heads/main', GITHUB_EVENT_NAME='push',
                   GITHUB_RUN_ID='42')
        release = dict(id=427525263, tag_name='v1.3.1', draft=False,
                       prerelease=False, target_commitish=old)
        ref = {'object': {'type': 'commit', 'sha': old}}
        changes = {'status': 'ahead', 'files': [
            {'status': 'modified', 'filename': 'tests/publish_release_tests.py'}]}
        jobs = {'jobs': [dict(name=name, conclusion='success',
                              html_url='https://example.invalid')
                         for name in ['Version and release consistency',
                                      'Core quality gates', 'Windows x64',
                                      'Windows ARM64',
                                      'Native Windows ARM64 packaged-binary gate',
                                      'macOS Apple Silicon arm64']]}
        with patch.dict(os.environ, env), patch.object(
                publisher.subprocess, 'check_output', return_value=new), patch.object(
                publisher, 'api', side_effect=[release, ref, changes, jobs]) as api, patch.object(
                publisher, 'gh') as gh:
            publisher.main()
            self.assertEqual(api.call_count, 4)
            self.assertTrue(all(len(call.args) == 1 for call in api.call_args_list))
            gh.assert_not_called()

    def test_031_05_v147_release_inherits_required_package_gates(self):
        self.assertIn('1.4.7', publisher.ORIGINAL_019_REPLAY_RELEASES)
        self.assertIn('1.4.7', publisher.QT_SOURCE_VERIFIED_RELEASES)
        self.assertIn('1.4.7', publisher.NATIVE_STARTUP_VERIFIED_RELEASES)

    def test_031_05_v146_predecessor_snapshot_is_pinned(self):
        root = Path(__file__).resolve().parents[1]
        entry = json.loads((root/'docs/qualification/031_05_v146_predecessor.json').read_text(encoding='utf-8'))
        self.assertEqual(entry['tag'], 'v1.4.6')
        self.assertEqual(entry['release_id'], 474858857)
        self.assertEqual(entry['ref']['sha'], '7947e81808b9ab3729b2f4734bcdd0a2b913c0d6')
        self.assertEqual(len(entry['assets']), 26)
        names = [asset['name'] for asset in entry['assets']]
        self.assertEqual(names, sorted(names))
        self.assertTrue(all(asset['digest'].startswith('sha256:') for asset in entry['assets']))

    def test_032_14_v148_release_gates_and_pinned_predecessor(self):
        for gates in (publisher.ORIGINAL_019_REPLAY_RELEASES,
                      publisher.QT_SOURCE_VERIFIED_RELEASES,
                      publisher.NATIVE_STARTUP_VERIFIED_RELEASES):
            self.assertIn('1.4.7', gates)
            self.assertIn('1.4.8', gates)
        root = Path(__file__).resolve().parents[1]
        entry = json.loads((root/'docs/qualification/032_14_v147_predecessor.json').read_text(encoding='utf-8'))
        self.assertEqual(entry['tag'], 'v1.4.7')
        self.assertEqual(entry['release_id'], 479136738)
        self.assertEqual(entry['ref'], dict(type='commit', sha='ef9d747c917f9993d0cf32193d48c555a9d55356'))
        self.assertEqual(entry['target_commitish'], entry['ref']['sha'])
        self.assertFalse(entry['draft'])
        self.assertFalse(entry['prerelease'])
        self.assertEqual(len(entry['assets']), 26)
        self.assertEqual(len({a['id'] for a in entry['assets']}), 26)
        self.assertEqual([a['name'] for a in entry['assets']], sorted(a['name'] for a in entry['assets']))
        self.assertTrue(all(a['size'] > 0 and a['digest'].startswith('sha256:') and len(a['digest']) == 71 for a in entry['assets']))

    def test_034_01_v149_release_gates_and_pinned_predecessor(self):
        self.assertIn("1.4.9", publisher.RSS_REQUIRED_RELEASES)
        for gates in (publisher.ORIGINAL_019_REPLAY_RELEASES,
                      publisher.QT_SOURCE_VERIFIED_RELEASES,
                      publisher.NATIVE_STARTUP_VERIFIED_RELEASES):
            self.assertIn('1.4.8', gates)
            self.assertIn('1.4.9', gates)
        root = Path(__file__).resolve().parents[1]
        entry = json.loads((root/'docs/qualification/034_01_v148_predecessor.json').read_text(encoding='utf-8'))
        self.assertEqual(entry['tag'], 'v1.4.8')
        self.assertEqual(entry['release_id'], 486008108)
        self.assertEqual(entry['ref'], dict(type='commit', sha='acf3caff37891ce44a0e821ffddd16805448336c'))
        self.assertEqual(entry['target_commitish'], entry['ref']['sha'])
        self.assertFalse(entry['draft'])
        self.assertFalse(entry['prerelease'])
        self.assertEqual(len(entry['assets']), 26)
        self.assertEqual(len({a['id'] for a in entry['assets']}), 26)
        self.assertEqual([a['name'] for a in entry['assets']], sorted(a['name'] for a in entry['assets']))
        self.assertTrue(all(a['size'] > 0 and a['digest'].startswith('sha256:') and len(a['digest']) == 71 for a in entry['assets']))

    def test_032_14_candidate_rejects_existing_tag_and_missing_replay(self):
        env = dict(SPARAMVIEW_VERSION='1.4.8', GITHUB_SHA='a'*40,
                   GITHUB_REPOSITORY='owner/repo', GITHUB_REF='refs/pull/1/merge',
                   GITHUB_BASE_REF='main', GITHUB_EVENT_NAME='pull_request',
                   GITHUB_RUN_ID='1')
        with patch.dict(os.environ, env, clear=True), patch.object(publisher.subprocess, 'check_output', return_value='a'*40), patch.object(publisher, 'gh') as gh:
            with patch.object(publisher, 'api', side_effect=[None, {'object': {'sha': 'a'*40}}]) as api:
                with self.assertRaisesRegex(RuntimeError, 'already has a release or tag'):
                    publisher.main(verify_candidate=True)
                self.assertEqual(api.call_count, 2)
            names = ['Version and release consistency', 'Core quality gates', 'Windows x64',
                     'Windows ARM64', 'Native Windows ARM64 packaged-binary gate', 'macOS Apple Silicon arm64']
            jobs = {'jobs': [dict(name=n, conclusion='success', html_url='https://example.invalid') for n in names]}
            with patch.object(publisher, 'api', side_effect=[None, None, jobs]) as api:
                with self.assertRaisesRegex(RuntimeError, 'Original 019 Linux GUI and export replay'):
                    publisher.main(verify_candidate=True)
                self.assertEqual(api.call_count, 3)
                self.assertTrue(all(len(c.args) == 1 for c in api.call_args_list))
            with self.assertRaisesRegex(RuntimeError, 'validated main push'):
                publisher.main()
            gh.assert_not_called()

    def test_rss_runners_match_release_gate_and_mac_package(self):
        workflow = Path(__file__).resolve().parents[1] / ".github/workflows/release-3platform.yml"
        source = workflow.read_text(encoding="utf-8")
        rss = source.split("  rss-measurement:", 1)[1].split("  release-codeql:", 1)[0]
        mac = source.split("  macos-arm64:", 1)[1].split("  rss-measurement:", 1)[0]
        self.assertIn("runs-on: macos-15", mac)
        runners = ("ubuntu-latest", "windows-latest")
        self.assertIn('["ubuntu-latest","windows-latest"]', rss)
        self.assertIn('["ubuntu-latest","windows-latest","macos-15"]', rss)
        self.assertIn("name: " + publisher.MAC_RSS_STEP, mac)
        self.assertIn('python -m unittest discover -s tests -p "test_stress_test.py"', mac)
        self.assertEqual(publisher.RSS_REQUIRED_JOBS,
                         tuple(f"Stress-test RSS regression ({os_name})" for os_name in runners))

    def test_032_16b_rss_gate_exact_matrix_and_identity(self):
        jobs = [dict(name=name, status="completed", conclusion="success", run_id=42,
                     head_sha="a"*40, run_attempt=1, html_url="https://example.invalid")
                for name in publisher.RSS_REQUIRED_JOBS]
        step = dict(name=publisher.MAC_RSS_STEP, status="completed", conclusion="success")
        mac = dict(jobs[0], name=publisher.MAC_PACKAGE_JOB, steps=[step])
        for steps in (None, [], [step, step], [dict(step, status="in_progress")],
                      [dict(step, conclusion="skipped")], [dict(step, conclusion="failure")]):
            with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                publisher.require_rss_gates(jobs + [dict(mac, steps=steps)], 42, "a"*40, 1)
        jobs.append(mac)
        self.assertEqual(set(publisher.require_rss_gates(jobs, 42, "a"*40, 1)),
                         set(publisher.RSS_REQUIRED_JOBS) | {publisher.MAC_RSS_STEP})
        for index, job in enumerate(jobs):
            for changes in ({"conclusion": "failure"}, {"conclusion": "cancelled"},
                            {"conclusion": "skipped"}, {"conclusion": None},
                            {"status": "in_progress"}, {"run_id": 43},
                            {"head_sha": "b"*40}, {"run_attempt": 2}):
                with self.subTest(job=job["name"], changes=changes):
                    bad = [dict(j) for j in jobs]
                    bad[index].update(changes)
                    with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                        publisher.require_rss_gates(bad, 42, "a"*40, 1)
            with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                publisher.require_rss_gates(jobs[:index]+jobs[index+1:], 42, "a"*40, 1)
        with self.assertRaisesRegex(RuntimeError, "duplicated"):
            publisher.require_rss_gates(jobs + [jobs[0]], 42, "a"*40, 1)

    def test_032_16b_both_publisher_paths_block_before_package_or_remote_write(self):
        existing_names = ["Version and release consistency", "Core quality gates", "Windows x64",
                          "Windows ARM64", "Native Windows ARM64 packaged-binary gate",
                          "macOS Apple Silicon arm64", "Original 019 Linux GUI and export replay"]
        existing_jobs = [dict(name=n, conclusion="success", html_url="https://example.invalid")
                         for n in existing_names]
        with tempfile.TemporaryDirectory() as folder:
            event_path = Path(folder)/"event.json"
            event_path.write_text(json.dumps({"pull_request": {"head": {"sha": "b"*40}}}),
                                  encoding="utf-8")
            for candidate in (False, True):
                env = dict(SPARAMVIEW_VERSION="1.4.8", GITHUB_SHA="a"*40,
                           GITHUB_REPOSITORY="owner/repo", GITHUB_RUN_ID="42", GITHUB_RUN_ATTEMPT="1",
                           GITHUB_EVENT_NAME="pull_request" if candidate else "push",
                           GITHUB_REF="refs/pull/1/merge" if candidate else "refs/heads/main",
                           GITHUB_BASE_REF="main", GITHUB_EVENT_PATH=str(event_path))
                head = "b"*40 if candidate else "a"*40
                rss = [dict(name=n, status="completed", conclusion="success", run_id=42,
                            head_sha=head, run_attempt=1, html_url="https://example.invalid")
                       for n in publisher.RSS_REQUIRED_JOBS]
                mac = next(j for j in existing_jobs if j["name"] == publisher.MAC_PACKAGE_JOB)
                mac.update(status="completed", run_id=42, head_sha=head, run_attempt=1,
                           steps=[dict(name=publisher.MAC_RSS_STEP, status="completed", conclusion="success")])
                with patch.dict(os.environ, env, clear=True), \
                     patch.object(publisher.subprocess, "check_output", return_value="a"*40), \
                     patch.object(publisher, "gh") as gh:
                    for index in range(len(rss)):
                        for conclusion in ("failure", "cancelled", "skipped", None):
                            bad = [dict(j) for j in rss]
                            bad[index]["conclusion"] = conclusion
                            with self.subTest(candidate=candidate, index=index, conclusion=conclusion):
                                with patch.object(publisher, "api", side_effect=[None, None, {"jobs": existing_jobs+bad}]) as api:
                                    with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                                        publisher.main(verify_candidate=candidate)
                                    self.assertEqual(api.call_count, 3)
                        with patch.object(publisher, "api", side_effect=[None, None, {"jobs": existing_jobs+rss[:index]+rss[index+1:]}]):
                            with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                                publisher.main(verify_candidate=candidate)
                    for field, value in (("run_id", 41), ("head_sha", "c"*40), ("run_attempt", 2)):
                        bad = [dict(j) for j in rss]
                        bad[0][field] = value
                        with patch.object(publisher, "api", side_effect=[None, None, {"jobs": existing_jobs+bad}]):
                            with self.assertRaisesRegex(RuntimeError, "Required RSS gate"):
                                publisher.main(verify_candidate=candidate)
                    # Stop deliberately at the next package step: proves the
                    # exact successful RSS matrix permits existing verification,
                    # without performing any publication or package mutation.
                    with patch.object(publisher, "api", side_effect=[None, None, {"jobs": existing_jobs+rss}]), \
                         patch.object(publisher.Path, "mkdir", side_effect=RuntimeError("package boundary")):
                        with self.assertRaisesRegex(RuntimeError, "package boundary"):
                            publisher.main(verify_candidate=candidate)
                    gh.assert_not_called()

    def test_documentation_current_release_links_and_artifacts(self):
        """The release version cannot advance without synchronized user docs.

        The expected version is read from the same public C++ header used by
        the application, instead of being hardcoded into this regression test.
        """
        import re

        root = Path(__file__).resolve().parents[1]
        core = (root/'include/si/core.hpp').read_text(encoding='utf-8')
        version_match = re.search(
            r'inline constexpr const char \*version = "([0-9]+\.[0-9]+\.[0-9]+[a-z]?)"',
            core)
        self.assertIsNotNone(version_match, 'Cannot read application version')
        version = version_match.group(1)

        headings = {
            'README.md': (f'Release for this source: **[v{version}]' if version == '1.4.6' or publisher.modern_release(version) else f'Current official release: **[v{version}]'),
            'README_EN.md': f'# SParamView v{version}',
            'README_KO.md': f'# SParamView v{version}',
            'README_FIRST.txt': f'SParamView v{version}',
            'docs/USER_GUIDE_EN.md': f'**Applies to:** SParamView **v{version}',
            'docs/USER_GUIDE_KO.md': f'**적용 기준:** SParamView **v{version}',
            'docs/Revision_History.md': (f'Release for this source: [v{version}]' if version == '1.4.6' or publisher.modern_release(version) else f'Current official release: [v{version}]'),
            f'docs/Release_{version}.md': f'# SParamView v{version}',
            'docs/Temporary_Cache_Cleanup.md': f'# SParamView v{version}',
            'docs/images/README.md': f'current v{version}',
        }
        for path, marker in headings.items():
            content = (root/path).read_text(encoding='utf-8')
            self.assertIn(marker, content, path)

        for path in ('README.md', 'README_EN.md', 'README_KO.md',
                     'README_FIRST.txt', 'docs/USER_GUIDE_EN.md',
                     'docs/USER_GUIDE_KO.md', 'docs/Revision_History.md'):
            text = (root/path).read_text(encoding='utf-8')
            self.assertIn(f'v{version}', text, path)
        for path in ('README.md', 'README_EN.md', 'README_KO.md',
                     'README_FIRST.txt'):
            text = (root/path).read_text(encoding='utf-8')
            self.assertIn(f'releases/tag/v{version}', text, path)
            if version == '1.4.6':
                self.assertIn('https://github.com/july-rust/SParamView-Public/releases/latest', text, path)

        for path in ('README.md', 'README_EN.md', 'README_KO.md',
                     'docs/USER_GUIDE_EN.md', 'docs/USER_GUIDE_KO.md',
                     'docs/Revision_History.md'):
            body = (root/path).read_text(encoding='utf-8')
            for link in re.findall(r'(?<!!)\[[^\]]+\]\(([^)]+)\)', body):
                if link.startswith(('http://', 'https://', '#', 'mailto:')):
                    continue
                target = (root/path).parent / link.split('#', 1)[0]
                self.assertTrue(target.is_file(),
                                f'Broken Markdown link: {path} -> {link}')

if __name__=='__main__':unittest.main()
