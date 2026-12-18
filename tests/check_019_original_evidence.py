"""Re-run the byte-identical 019 audit inputs and record exact preservation hashes."""
import csv
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

cli, probe, output, fault = map(lambda p: Path(p).resolve(), sys.argv[1:5])
baseline = sys.argv[5] == "baseline"
original = Path(__file__).resolve().parent / "audit_019_original"
output.mkdir(parents=True, exist_ok=True)
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None
def run(*cmd, **kw):
    return subprocess.run(list(map(str,cmd)), text=True, capture_output=True, timeout=60, **kw)
def check(cond, msg):
    if not cond:
        raise AssertionError(msg)
hashes={
    "core_probe.cpp":"76a3ab5491417342d2c687db083e2b9bf62ba8c06d2a3bd56443d6f2bdd3a846",
    "gui/asymmetric.s4p":"bf3c3631acacf2fbfec1995a7f4f7910cd8abf39fce7401148adf3a1277cea32",
    "cli_file_check.py":"4948c93ac76354cf51834fd10f0cc662a642e4975274335277994c12189be87f",
    "probe.py":"55ebebd787d4a5f11cb160ec196ecbd892626437352e1c74b2d91c579c97e4e1"}
# The shared CLI replay omits one unused import. Restore the historical
# line only in the disposable copy, then verify the original digest.
cli_source = original.parent / "audit022/application/cli_file_check.py"
original_cli = cli_source.read_bytes().replace(
    b"import tempfile,subprocess,sys,csv", b"import tempfile,hashlib,subprocess,sys,csv", 1)
records=[]
normal={}
def record(case, path, before, result):
    row=dict(case=case,before=before,after=sha(path),returncode=result.returncode,
             bytes_after=path.stat().st_size if path.exists() else None,
             stderr=result.stderr.strip())
    row["preserved"]=row["before"]==row["after"]
    records.append(row)
    print(json.dumps(row),flush=True)
    return row
with tempfile.TemporaryDirectory(prefix="sparamview-original-019-") as tmp:
    root=Path(tmp)
    scratch=root/"original"
    shutil.copytree(original,scratch)
    (scratch/"cli_file_check.py").write_bytes(original_cli)
    for name, expected in hashes.items():
        check(sha(scratch/name)==expected, "audit source bytes changed: "+name)
    r=run(sys.executable,scratch/"cli_file_check.py",cli)
    check(r.returncode==0,r.stderr)
    shutil.copyfile(scratch/"cli-file-results.csv",output/"cli-file-results.csv")
    r=run(sys.executable,scratch/"probe.py",probe,output/"core-results.csv")
    print(r.stdout,flush=True)
    check(r.returncode==0,r.stderr)
    cli_rows={x["test_id"]:x["verdict"] for x in csv.DictReader((output/"cli-file-results.csv").open())}
    core_rows={x["test_id"]:x["verdict"] for x in csv.DictReader((output/"core-results.csv").open())}
    check(cli_rows=={"CLI-SOURCE-0":"PASS","CLI-SOURCE-1":"FAIL" if baseline else "PASS"},str(cli_rows))
    for name, verdict in core_rows.items():
        if name.startswith("APP-X"):
            expected="FAIL" if baseline and name in ("APP-X01","APP-X08") else "PASS"
            check(verdict==expected,(name,verdict,expected))
    # Other audit findings are intentionally not gated by this scoped fix.
    print("Original non-export audit findings:",{k:v for k,v in core_rows.items() if k.startswith("APP-F") and v!="PASS"})
    src=root/"source.s4p"; dst=root/"trace.csv"
    shutil.copyfile(original/"gui/asymmetric.s4p",src)
    before=sha(src)
    r=run(cli,"channel",src,1,2,3,4,"IL",dst)
    check(r.returncode==0 and sha(src)==before,r.stderr)
    normal["cli"]=sha(dst)
    r=run(cli,"channel",src,1,2,3,4,"IL",src)
    x=record("original CLI-SOURCE-1",src,before,r)
    check((r.returncode==0 and not x["preserved"]) if baseline else
          (r.returncode!=0 and x["preserved"]),"original source")
    sibling=root/"trace.csv.tmp"
    sibling.write_bytes(b"preexisting user work\n")
    before=sha(sibling)
    r=run(probe,"raw",root)
    check(r.returncode==0,r.stderr)
    x=record("original APP-X01",sibling,before,r)
    check(not x["preserved"] if baseline else x["preserved"],"original sibling")
    normal["raw"]=sha(dst)
    mapping=root/"mapping.csv"
    r=run(probe,"mapping",root)
    check(r.returncode==0,r.stderr)
    before=sha(mapping)
    normal["mapping"]=before
    check(mapping.stat().st_size==124,"original mapping size changed")
    r=run(probe,"mapping-short",root)
    x=record("original APP-X07/X08",mapping,before,r)
    check(r.returncode==10 and r.stderr.strip()=="CSV write failed","original short write error")
    check((x["bytes_after"]==28 and not x["preserved"]) if baseline else
          (x["bytes_after"]==124 and x["preserved"]),"original mapping preservation")
    check(run(probe,"mapping",root).returncode==0,"normal mapping overwrite")
    if not baseline:
        env=os.environ.copy()
        env.update(LD_PRELOAD=str(fault),SPARAMVIEW_TEST_RENAME_TARGET=str(mapping))
        r=run(probe,"mapping",root,env=env)
        x=record("original fixture final replacement failure",mapping,before,r)
        check(r.returncode==10 and "RENAME_FAULT_INJECTED" in r.stderr and x["preserved"],"replacement failure")
    check(not list(root.glob(".sparamview-export-*")),"staging leak")
summary=dict(audit_zip_sha256="8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9",
             source_hashes=hashes,cli_results=cli_rows,core_results=core_rows,
             records=records,normal=normal,baseline=baseline)
(output/"sha256-summary.json").write_text(json.dumps(summary,indent=2),encoding="utf-8")
print("PASS original audit reproduction and hashes",flush=True)
