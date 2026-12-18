"""Verify the exact original audit IDs, not just row counts.

Original ID-set hashes computed from the recovered 019 numerical matrix
(SHA256 0e487921fa51acbed33fb6d8cc5cece154dc1e45380f7804aace9b2aab85d053).
No customer file names, samples or physical measurements are committed.
"""
import csv, hashlib, json, pathlib, sys
ROOT = pathlib.Path(sys.argv[2])
scope = sys.argv[1]
# Original full matrix: 570 distinct IDs. 76 physical-file IDs require
# the private original source data. Two COM cases are archived. The 492 active IDs are checked
# in the two CI jobs. Four Eye extra rows include a new warning assertion
# and a deliberate fail-closed replacement for the old delay criterion.
def fingerprint(ids):
    return hashlib.sha256(('\n'.join(sorted(ids))+'\n').encode()).hexdigest()
def read(name, field, verdict, count, expected, *, select=None, prefix='', replacements=None, additional=()):
    with (ROOT/name).open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f))
    if select is not None:
        rows=[r for r in rows if select(r[field])]
    if any(r[verdict]!='PASS' for r in rows):
        raise SystemExit(f'{name}: non-PASS rows')
    actual=[prefix+r[field] for r in rows]
    if len(actual)!=len(set(actual)): raise SystemExit(f'{name}: duplicate IDs')
    for item in additional:
        if item not in actual: raise SystemExit(f'{name}: missing supplemental ID {item}')
        actual.remove(item)
    if replacements:
        actual=[replacements.get(i,i) for i in actual]
    if len(actual)!=count or fingerprint(actual)!=expected:
        raise SystemExit(f'{name}: original ID-set mismatch: {len(actual)} {fingerprint(actual)}')
    print(f'PASS: {name}: {count} exact original IDs (plus {len(additional)} supplemental)')
    return {'file':name,'original_ids':count,'id_sha256':expected,
            'status':'PASS','additional':list(additional),
            'replacement_criteria':replacements or {}}
if scope=='core':
    results=[
        read('audit022/advanced/results.csv','test_id','verdict',106,'5e6e11826bf1c6d30013a521d4c2862fa0c10b8544b654e59b6a97e98f26612c'),
        read('audit022/eye/results.csv','Test ID','Verdict',140,'71f38fcb5a7d2a5426cfbfcf0159aa5573773c8a46d8ffeb7ac2cf38624833a9'),
        read('audit022/eye/mapping-results.csv','Test ID','Verdict',13,'537709f621b521328159adbb7c0d3552c74926132105710e917794d05078ee7b'),
        read('audit022/eye/extra-results.csv','Test ID','Verdict',3,'133afa957bfff2e4c28acbca634eedd9cb696d2bdbb882e0dc271869fa0f72be',
             replacements={'EYE-delay-alias-resolved':'EYE-delay-alias-resolvedDelaySec'},
             additional=('EYE-hidden-pole-limitationWarning',)),
        read('audit022/network/tests.csv','test_id','verdict',107,'459730bea58d6e3296c4eda0d00b771d3a0279005733b2a441c781ab7f59ee94'),
        read('021_Original_Audit_Replay.csv','test_id','verdict',17,'198341d1fbd5e8d06eec66730f85f352156ba4222c0e2362b44f14746942479e',select=lambda i:i.startswith('APP-')),
        read('audit022/doc-examples.csv','doc_case','verdict',13,'2282adc70d82f9c50e915c844b9bcaf6045b1359d4c45c28348312a2fee6d826',prefix='DOC-')
    ]
elif scope=='gui':
    results=[
        read('replay/gui-results.csv','test_id','verdict',91,'c615deba1c5ae116d1ec536c2afbf515ecff2e1069fdf4f3d56c6ef5fc7451ae'),
        read('replay/cli-file-results.csv','test_id','verdict',2,'c78993094d9afb1a816a74eb7a91b73ccacd0ae9d3306c2419329b6706a96ed4')
    ]
else:
    raise SystemExit('Invalid replay scope')
total=sum(r['original_ids'] for r in results)
assert total=={'core':399,'gui':93}[scope]
(ROOT/'022_Original_ID_Traceability.json').write_text(json.dumps({
    'scope':scope,'original_matrix_rows':570,'original_ids_verified_in_this_job':total,
    'archived_ids':['COM-known','COM-unknown'],
    'physical_rows_not_executed_in_public_CI':76,'results':results},indent=2)+'\n')
