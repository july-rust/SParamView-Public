"""Run the original physical-file oracle locally; never publish customer data.

Usage: python run_local.py PROBE PRIVATE_DIR ORIGINAL_019_ZIP NEW_PRIVATE_OUTPUT
The original archive is used only for its pinned identity and physical hashes.
No file is uploaded. The wrapper rejects substitute inputs, missing assertions,
and an output path inside the repository or source directory.
"""
import csv, hashlib, json, os, pathlib, subprocess, sys, zipfile
probe, source, evidence, out = (pathlib.Path(x).resolve() for x in sys.argv[1:5])
repo=pathlib.Path(__file__).resolve().parents[3]
def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()
if len(sys.argv)!=5 or not probe.is_file() or not source.is_dir():
    raise SystemExit('Usage: run_local.py PROBE PRIVATE_DIR ORIGINAL_019_ZIP NEW_PRIVATE_OUTPUT')
if out.exists() or out.is_relative_to(repo) or out.is_relative_to(source):
    raise SystemExit('Choose a new private output directory outside the repository and input directory')
if digest(evidence)!='8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9':
    raise SystemExit('Original 019 evidence archive SHA-256 differs')
with zipfile.ZipFile(evidence) as z:
    original=json.loads(z.read('physical/physical-summary.json'))
    for filename in ('probe.cpp','reference.py'):
        if (pathlib.Path(__file__).parent/filename).read_bytes()!=z.read('physical/'+filename):
            raise SystemExit('Original oracle source differs: '+filename)
files=sorted(source.rglob('*.S36P'))
if len(files)!=2:
    raise SystemExit('Exactly two original uppercase .S36P files are required')
found={}
for path in files:
    label='B' if 'FMC' in path.name else 'A'
    if label in found or label not in original or digest(path)!=original[label]['sha256']:
        raise SystemExit('Input does not match original 019 file '+label)
    found[label]=path
if set(found)!={'A','B'}: raise SystemExit('Both A/B originals required')
out.mkdir(parents=True,mode=0o700)
commit=subprocess.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()
dirty=subprocess.check_output(['git','-C',str(repo),'status','--porcelain','--untracked-files=no'],text=True).strip()
if dirty: raise SystemExit('Tracked source changes: rebuild from a clean candidate checkout')
receipt={'checkout_commit':commit,'probe_sha256':digest(probe),'original_archive_sha256':digest(evidence),
         'status':'INCOMPLETE','scope':'local physical replay; not hardware instrument correlation or proof of probe build provenance'}
(out/'private-replay-receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
subprocess.run([sys.executable,str(pathlib.Path(__file__).with_name('reference.py')),
                str(probe),str(source),str(out)],check=True,timeout=600)
with (out/'numerics.csv').open(newline='') as f:
    rows=list(csv.DictReader(f))
ids=sorted(r['test_id'] for r in rows)
id_hash=hashlib.sha256(('\n'.join(ids)+'\n').encode()).hexdigest()
if len(ids)!=76 or len(set(ids))!=76 or id_hash!='9c6488c5cbb30663c737709fa94bf21f65e5806296777f24ea8eb876bebaec4f':
    raise SystemExit('Physical original ID-set mismatch')
if any(r['verdict']!='PASS' for r in rows):
    raise SystemExit('Physical numerical replay has failures')
summary=json.loads((out/'physical-summary.json').read_text())
if set(summary)!={'A','B'} or any(summary[k]['sha256']!=original[k]['sha256'] or
       summary[k]['points']!=original[k]['points'] or summary[k]['channels']!=original[k]['channels']
       for k in original):
    raise SystemExit('Physical replay input identity mismatch')
receipt.update(status='PASS',original_ids=76,id_sha256=id_hash,numerics_sha256=digest(out/'numerics.csv'),
               summary_sha256=digest(out/'physical-summary.json'))
(out/'private-replay-receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
print('PASS: 76 original physical numerical assertions; evidence retained locally only')
