"""019 CLI-01 / APP-01 / APP-02. Synthetic data only; no user files."""
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile

ap = argparse.ArgumentParser()
ap.add_argument("cli", type=Path)
ap.add_argument("probe", type=Path)
ap.add_argument("--fault", type=Path)
ap.add_argument("--baseline", action="store_true")
ap.add_argument("--summary", type=Path)
args = ap.parse_args()
cli, probe = args.cli.resolve(), args.probe.resolve()
records = []
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None
def run(exe, *a, **kw):
    return subprocess.run([str(exe), *map(str,a)], capture_output=True,
                          text=True, timeout=30, **kw)
def require(ok, message):
    if not ok:
        raise AssertionError(message)
def record(case, p, before, result, expected):
    after = digest(p)
    row = dict(case=case, before=before, after=after,
               returncode=result.returncode, preserved=before==after,
               stderr=result.stderr.strip(), expectation=expected)
    records.append(row)
    print(json.dumps(row), flush=True)
    return after
def s4p(p):
    # Full 4-port RI matrix in column-major Touchstone order.
    row = " ".join(f"{0.8 if (i,j) in [(2,0),(3,1),(0,2),(1,3)] else 0.1 if i==j else 0} 0"
                   for j in range(4) for i in range(4))
    p.write_text("# Hz S RI R 50\n" + "".join(f"{f} {row}\n" for f in (1e6,2e6,3e6)), encoding="ascii")
def channel(src, dest):
    return run(cli, "channel", src, 1, 2, 3, 4, "IL", dest)
def check_stages(root):
    require(not list(root.glob(".sparamview-export-*")), "staging directory leaked")
with tempfile.TemporaryDirectory(prefix="sparamview-019-") as tmp:
    root = Path(tmp)
    source = root/"same.s4p"
    s4p(source); before = digest(source)
    r = channel(source, source)
    after = record("CLI-01 same pathname", source, before, r, "reject and preserve")
    require((r.returncode==0 and after!=before) if args.baseline else
            (r.returncode!=0 and after==before), "same pathname behavior")
    source = root/"normal.s4p"
    s4p(source); before = digest(source)
    dest = root/"normal.csv"
    r = channel(source, dest)
    require(r.returncode==0 and dest.is_file(), r.stderr)
    require(record("CLI-01 separate output", source, before, r, "normal export")==before, "normal input changed")
    normal_cli = digest(dest)
    # Existing hard-link and symlink aliases have a .csv extension, so they
    # specifically exercise identity checking rather than extension rejection.
    for kind in ("hardlink", "symlink"):
        alias = root/(kind+".csv")
        try:
            if kind=="hardlink": os.link(source, alias)
            else: alias.symlink_to(source)
        except OSError as e:
            print(json.dumps(dict(case=kind, skipped=str(e))), flush=True)
            continue
        r = channel(source, alias)
        after = record("CLI-01 "+kind, source, before, r, "reject and preserve alias")
        require(after==before, "source changed through alias")
        if not args.baseline:
            require(r.returncode!=0 and os.path.samefile(source,alias) and digest(alias)==before, "alias not preserved")
    raw = root/"trace.csv"; sibling = root/"trace.csv.tmp"
    sibling.write_bytes(b"unrelated user bytes\x00\xff\r\n")
    before = digest(sibling); r = run(probe,"raw",raw)
    after = record("APP-01 existing sibling",sibling,before,r,"normal export, sibling unchanged")
    require(r.returncode==0 and raw.is_file(),r.stderr)
    require(after is None if args.baseline else after==before,"raw sibling preservation")
    normal_raw = digest(raw)
    if not args.baseline:
        old = digest(raw)
        r = run(probe,"raw-cancel",raw)
        require(r.returncode!=0 and record("APP-01 cancellation",raw,old,r,"cancel and preserve")==old and digest(sibling)==before,"raw cancellation")
        with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
            results=list(pool.map(lambda _:run(probe,"raw",raw),range(8)))
        require(all(r.returncode==0 for r in results) and digest(raw)==old and digest(sibling)==before,
                "concurrent export: "+repr([(r.returncode,r.stderr) for r in results]))
        print(json.dumps(dict(case="APP-01 8 concurrent saves",before=before,after=digest(sibling),preserved=True,returncodes=[r.returncode for r in results])),flush=True)
    mapping = root/"mapping.csv"
    r = run(probe,"mapping",mapping)
    require(r.returncode==0,r.stderr)
    before = digest(mapping); normal_mapping = before
    if sys.platform.startswith("linux"):
        import resource
        def limit():
            signal.signal(signal.SIGXFSZ,signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE,(28,28))
        r=run(probe,"mapping-large",mapping,preexec_fn=limit)
        after=record("APP-02 28-byte short write",mapping,before,r,"error and preserve")
        require(r.returncode!=0 and "CSV write failed" in r.stderr,"short write not reported")
        require((after!=before and mapping.stat().st_size==28) if args.baseline else after==before,"short write preservation")
        require(run(probe,"mapping",mapping).returncode==0,"restore synthetic mapping fixture")
        before=digest(mapping)
        if args.fault:
            env=os.environ.copy()
            env.update(LD_PRELOAD=str(args.fault.resolve()),SPARAMVIEW_TEST_RENAME_TARGET=str(mapping))
            r=run(probe,"mapping-large",mapping,env=env)
            after=record("APP-02 final rename failure",mapping,before,r,"error and preserve")
            if args.baseline:
                require(r.returncode==0 and after!=before,"baseline direct write")
            else:
                require(r.returncode!=0 and "RENAME_FAULT_INJECTED" in r.stderr and after==before,"final replacement not preserved")
        else:
            print("SKIP final rename fault: no fault library")
    else:
        print("SKIP Linux resource-limit and rename interposer cases")
    # Successful overwrite remains functional.
    r=run(probe,"mapping-large",mapping)
    require(r.returncode==0 and digest(mapping)!=normal_mapping,r.stderr)
    normal_mapping_overwrite=digest(mapping)
    check_stages(root)
summary=dict(mode="baseline" if args.baseline else "candidate",records=records,
             normal_cli=normal_cli,normal_raw=normal_raw,normal_mapping=normal_mapping,
             normal_mapping_overwrite=normal_mapping_overwrite)
if args.summary: args.summary.write_text(json.dumps(summary,indent=2),encoding="utf-8")
print("PASS expected baseline reproduction" if args.baseline else "PASS 019 file preservation")
