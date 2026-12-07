"""024_28: full DefaultMallocZone histograms; bounded address-specific history, not a census."""
from memory_lifecycle_02419 import *
import allocation_generation_02421 as gen
import collections,time,re

BASE="20827eedb5f1e98ae0ccac69bc5ae7ead6ec42d4"
FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
TREE="76f320f2a7873fda37659ac9839288af401eb479"
BRANCH="qualification/02428-default-zone"
PROBE=ROOT/"tests/audit022/default_zone_02428.cpp"
FILES={"tests/audit022/default_zone_02428.cpp","tests/audit022/default_zone_02428.py","tests/audit022/allocation_generation_02421.py","tests/audit022/allocation_generation_control_02421.c",".github/workflows/qualification-02428-default-zone.yml"}
POINTS=((0,"initial"),(8,"reset2"),(28,"reset2"),(48,"reset2"),(49,"postclose"),(49,"shutdown"))
LIMITS=(16,32,64,128,256,512,1024,4096,16384)
CAP=12

def stem(point):
    return f"checkpoint-{point[0]}-{point[1]}"
def bucket(n):
    return next((i for i,x in enumerate(LIMITS) if n<=x),len(LIMITS))
def read_ranges(p):
    lines=p.read_text().splitlines()
    h=lines[0].split(",")
    if len(h)!=4 or h[0]!="Z":raise ValueError("Range header")
    z,n,b=int(h[1],16),int(h[2]),int(h[3])
    result={}
    for line in lines[1:]:
        f=line.split(",")
        if len(f)!=3 or f[0]!="R":raise ValueError("Range row")
        a,s=int(f[1],16),int(f[2])
        if a<=0 or s<=0 or a in result:raise ValueError("Invalid or duplicate range")
        result[a]=s
    if not z or len(result)!=n or sum(result.values())!=b:raise ValueError("Range totals")
    return z,result
def hist(r):
    exact=collections.Counter(r.values())
    h=[[0,0] for _ in range(10)]
    for n,c in exact.items():
        h[bucket(n)][0]+=c;h[bucket(n)][1]+=n*c
    if sum(x[0] for x in h)!=len(r) or sum(x[1] for x in h)!=sum(r.values()):raise ValueError("Histogram totals")
    return h,dict(sorted(exact.items()))
def top(a,b):
    ha,hb=hist(a)[0],hist(b)[0]
    ranked=[]
    for k in (0,1):
        ranked.extend(sorted((i for i in range(10) if hb[i][k]>ha[i][k]),key=lambda i:(-(hb[i][k]-ha[i][k]),i))[:3])
    return list(dict.fromkeys(ranked))
def selection(a,b,picks,cap):
    # At most one changed address per top class per checkpoint. Deterministic, not random.
    added=[]
    for i in top(a,b):
        candidates=[x for x,n in b.items() if bucket(n)==i and a.get(x)!=n and x not in picks and x not in added]
        if candidates and len(added)<cap:
            added.append(min(candidates,key=lambda x:(-b[x],x)))
    return added
def history(pid,a,point,d):
    try:
        p=subprocess.run(["malloc_history",str(pid),f"0x{a:x}"],capture_output=True,timeout=12)
        h=d/"history";h.mkdir(exist_ok=True)
        key=h/f"{stem(point)}-{a:x}"
        key.with_suffix(".stdout.txt").write_bytes(p.stdout)
        key.with_suffix(".stderr.txt").write_bytes(p.stderr)
        if p.returncode:raise ValueError(f"malloc_history exit {p.returncode}")
        text=p.stdout.decode("utf-8","replace")
        events=gen.parse_event_blocks(text,a)
        if re.search(r"(?im)^\s*(?:REALLOC|VM_ALLOC|VM_DEALLOC)\s+0x"+f"{a:x}"+r"(?:-|[\s])",text):raise ValueError("Other event kind at exact address")
        if re.search(r"(?i)(truncat|log.*(?:lost|incomplete)|failed to read|unable to read)",p.stderr.decode("utf-8","replace")):raise ValueError("History warning")
        return dict(status="CAPTURED",events=events)
    except (ValueError,RuntimeError,subprocess.SubprocessError) as e:
        return dict(status="NOT_VERIFIED",reason=str(e))
def sequence(rec):
    if not rec or rec.get("status")!="CAPTURED":return None
    s=[(e["kind"],e["block"].splitlines()[0].strip()) for e in rec["events"]]
    return s if s and s[0][0]=="ALLOC" and all(x[0]!=y[0] for x,y in zip(s,s[1:])) else None
def transition(a,b,n0,n1):
    x,y=sequence(a),sequence(b)
    if not x or not y or y[:len(x)]!=x:return "GENERATION_UNKNOWN"
    if (x[-1][0]=="ALLOC")!=bool(n0) or (y[-1][0]=="ALLOC")!=bool(n1):return "GENERATION_UNKNOWN"
    if n0 and n1:
        if x==y:return "SAME_GENERATION_RETAINED" if n0==n1 else "GENERATION_UNKNOWN"
        return "ADDRESS_REUSED"
    if n0 and not n1:return "FREED"
    if not n0 and n1:return "NEW_ALLOCATION"
    return "ABSENT_AT_BOTH"
def path_hint(rec,n):
    s=sequence(rec)
    if not n or not s or s[-1][0]!="ALLOC":return "UNATTRIBUTED",[]
    text=rec["events"][-1]["block"]
    patterns={"APPLICATION_PATH":r"MainWindow::|AnalysisWindowManager::|PlotWidget::|si::gui::",
              "QT_FRAMEWORK_PATH":r"QtCore|QtGui|QtWidgets|QCocoa|QImageData::|QWidget::|QObject::",
              "MACOS_FRAMEWORK_PATH":r"CoreFoundation|AppKit|CoreText|ViewBridge|NSTextInputContext|_CFX",
              "DIAGNOSTIC_PATH":r"zoneSnapshot|countRanges|WorkspaceProbe::sample|Range28"}
    hits=[k for k,v in patterns.items() if re.search(v,text)]
    # Mixed call paths are deliberately not collapsed into an alleged owner.
    return (hits[0] if len(hits)==1 else "UNATTRIBUTED"),hits
def capture(pid,d,point,picks):
    z,r=read_ranges(d/(stem(point)+".ranges"))
    index=POINTS.index(point)
    if index==1:
        h=hist(r)[0]
        for i in sorted(range(10),key=lambda i:(-h[i][0],i))[:3]:
            xs=[x for x,n in r.items() if bucket(n)==i]
            if xs:picks.append(min(xs))
    if index in (2,3):
        _,a=read_ranges(d/(stem(POINTS[1])+".ranges"))
        picks.extend(selection(a,r,picks,min(3 if index==2 else 6,CAP-len(picks))))
    if len(set(picks))!=len(picks) or len(picks)>CAP:raise ValueError("Selection cap")
    result={str(a):history(pid,a,point,d)|{"range_size":r.get(a,0)} for a in picks}
    dump(d/(stem(point)+".json"),dict(zone=hex(z),addresses=list(picks),histories=result))
def reconcile(out):
    result={};reg=[];histrows=[]
    for mode in ("event","idle"):
        d=out/mode
        raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,49) for p in PHASES]+[(49,"postclose"),(49,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected or len({x["pid"] for x in raw})!=1:raise ValueError("Phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("workers","results","revisions"))) for x in raw):raise ValueError("Raw state")
        if any(a["elapsed_ms"]>b["elapsed_ms"] for a,b in zip(raw,raw[1:])):raise ValueError("Clock")
        if [(x["cycle"],x["phase"]) for x in raw if "malloc_zones" in x]!=list(POINTS):raise ValueError("Zone coverage")
        ranges=[];captures=[];zones=[];snapshots=[]
        for point in POINTS:
            z,r=read_ranges(d/(stem(point)+".ranges"));ranges.append(r);zones.append(z)
            row=next(x for x in raw if (x["cycle"],x["phase"])==point)
            zz=row["malloc_zones"]
            if any(v["enumeration_status"]!=0 for v in zz):raise ValueError("Zone enumeration failure")
            default=[v for v in zz if v["name"]=="DefaultMallocZone"]
            if len(default)!=1 or (default[0]["enumerated_blocks"],default[0]["enumerated_bytes"])!=(len(r),sum(r.values())):raise ValueError("Default snapshot mismatch")
            h,exact=hist(r);snapshots.append(dict(point=point,count=len(r),bytes=sum(r.values()),histogram=h,exact=exact))
            for i,(n,b) in enumerate(h):histrows.append((mode,stem(point),i,n,b))
            rec=json.loads((d/(stem(point)+".json")).read_text())
            if rec["zone"]!=hex(z) or len(rec["addresses"])>CAP or set(rec["histories"])!=set(map(str,rec["addresses"])):raise ValueError("Capture receipt")
            if any(v["range_size"]!=r.get(int(a),0) for a,v in rec["histories"].items()):raise ValueError("Range/history mismatch")
            captures.append(rec)
        if len(set(zones))!=1:raise ValueError("Default zone identity drift")
        picks=captures[-1]["addresses"]
        if len(set(picks))!=len(picks) or any(c["addresses"]!=picks[:len(c["addresses"])] for c in captures):raise ValueError("Selection consistency")
        for a in picks:
            sizes=[r.get(a,0) for r in ranges]
            records=[v["histories"].get(str(a)) for v in captures]
            paths=[path_hint(rec,n) for rec,n in zip(records,sizes)]
            tr=[transition(records[i],records[i+1],sizes[i],sizes[i+1]) for i in range(len(POINTS)-1)]
            reg.append(dict(mode=mode,address=hex(a),sizes=sizes,transitions=tr,paths=paths,retaining_owner="NOT_VERIFIED"))
        a,b=ranges[1],ranges[3]
        # Exact snapshot deltas, NOT allocation/free event counts.
        gross_new={x:n for x,n in b.items() if a.get(x)!=n}
        gross_gone={x:n for x,n in a.items() if b.get(x)!=n}
        if len(gross_new)-len(gross_gone)!=len(b)-len(a) or sum(gross_new.values())-sum(gross_gone.values())!=sum(b.values())-sum(a.values()):raise ValueError("Delta reconciliation")
        sampled={x:n for x,n in gross_new.items() if x in picks}
        result[mode]=dict(pid=raw[0]["pid"],phase_rows=len(raw),snapshots=snapshots,top_classes=top(a,b),
            delta_count=len(b)-len(a),delta_bytes=sum(b.values())-sum(a.values()),
            changed_or_new_count=len(gross_new),changed_or_new_bytes=sum(gross_new.values()),changed_or_absent_count=len(gross_gone),changed_or_absent_bytes=sum(gross_gone.values()),
            sampled_changed_or_new_count=len(sampled),sampled_changed_or_new_bytes=sum(sampled.values()),sampled_addresses=len(picks),
            unqueried_changed_or_new_count=len(gross_new)-len(sampled),unqueried_changed_or_new_bytes=sum(gross_new.values())-sum(sampled.values()))
    if result["event"]["pid"]==result["idle"]["pid"]:raise ValueError("Distinct process required")
    with (out/"size-class.csv").open("w",newline="") as f:
        w=csv.writer(f);w.writerow(["mode","checkpoint","class_index","count","bytes"]);w.writerows(histrows)
    dump(out/"generation-register.json",reg)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",modes=result,
         limitations=["Full histogram, address history capped at 12 per process; no generation census",
                      "No generation inference from address alone; unqueried histories and retrospective transitions unknown",
                      "Reallocation not separately established without explicit evidence; mixed/unknown stack paths retained",
                      "Allocation path is not retaining owner; no boundedness or leak verdict",
                      "Single fixed-order pair; non-atomic snapshots, diagnostic instrumentation perturbs allocator",
                      "Basic and ILD workload only; Qt runtime hash receipts, not independent original module bytes"]))

def preflight(out):
    gen.EXPECTED_BRANCH=BRANCH;gen.EXPECTED_PARENT=BASE;gen.EXPECTED_FILES=FILES
    gen.check_repository(out)
    assert hist({1:16,2:17,3:16385})[0][0]==[1,16]
    assert hist({1:16,2:17,3:16385})[0][-1]==[1,16385]
    assert top({1:16},{1:16,2:32,3:128})==[1,3]
    def rec(kinds):return {"status":"CAPTURED","events":[{"kind":k,"block":k+" event "+str(i)} for i,k in enumerate(kinds)]}
    a=rec(["ALLOC"]);b=rec(["ALLOC","FREE"]);c=rec(["ALLOC","FREE","ALLOC"])
    assert transition(a,a,16,16)=="SAME_GENERATION_RETAINED"
    assert transition(a,b,16,0)=="FREED"
    assert transition(a,c,16,16)=="ADDRESS_REUSED"
    assert transition(b,c,0,16)=="NEW_ALLOCATION"
    assert transition(None,c,0,16)=="GENERATION_UNKNOWN"
    assert transition(a,a,16,32)=="GENERATION_UNKNOWN"
    dump(out/"preflight28.json",dict(status="PASS",points=POINTS,cap=CAP,files=sorted(FILES),harness=sha(PROBE)))
def native(sdk,out):
    sdk=sdk.resolve();out=out.resolve()
    if sys.platform!="darwin" or platform.machine()!="arm64" or git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or git("rev-parse",FIX+"^{tree}")!=TREE:raise ValueError("Native provenance")
    if json.loads((out/"generation-control/validation.json").read_text())["status"]!="CONTROL_QUALIFIED":raise ValueError("Generation control gate")
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!="macos-arm64" or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    fixture(out/"fixture.s4p");shutil.copyfile(PROBE,out/"harness.cpp");shutil.copyfile(__file__,out/"harness.py")
    env=dict(os.environ)
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH","MALLOCSTACKLOGGING","MALLOCSTACKLOGGINGNOCOMPACT"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="cocoa";env["MallocStackLoggingNoCompact"]="1"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem28";work.mkdir();src=work/"src";build=work/"build"
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(PROBE,src/"tests/workspace_tests.cpp")
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic scope")
        runlog(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=RelWithDebInfo","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"],env,out/"configure.log",600)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",1200)
        exe=build/"si_workspace_tests";machine(exe,"macos-arm64");shutil.copyfile(exe,out/"probe")
        runlog(["dsymutil",exe,"-o",out/"probe.dSYM"],env,out/"dsym.log",180)
        a=gen.run_capture(["dwarfdump","--uuid",exe]);b=gen.run_capture(["dwarfdump","--uuid",out/"probe.dSYM"])
        if a.split()[1]!=b.split()[1]:raise ValueError("Executable/dSYM mismatch")
        dump(out/"uuid.json",dict(executable=a,dsym=b))
        runtime=None;pids=set()
        for mode in ("event","idle"):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p");picks=[]
            with (d/"execution.log").open("wb") as log:
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,mode])),env=env,stdout=log,stderr=subprocess.STDOUT)
                try:
                    for point,budget in zip(POINTS,(120,360,720,720,120,120)):
                        ready=d/(stem(point)+".ready");deadline=time.monotonic()+budget
                        while not ready.exists():
                            if p.poll() is not None:raise ValueError(f"Process exit {p.returncode} before {point}")
                            if time.monotonic()>deadline:raise TimeoutError(f"Checkpoint {point} in {mode}")
                            time.sleep(.1)
                        capture(p.pid,d,point,picks)
                        (d/(stem(point)+".ack")).touch(exist_ok=False)
                    if p.wait(timeout=30)!=0:raise ValueError("Native process exit")
                finally:
                    if p.poll() is None:p.kill();p.wait()
            ident=json.loads((d/"identity.json").read_text());cleanup=json.loads((d/"cleanup.json").read_text())
            current={pathlib.Path(x).resolve().relative_to(sdk).as_posix():sha(pathlib.Path(x).resolve()) for x in ident["modules"]}
            if runtime is not None and runtime!=current:raise ValueError("Runtime drift")
            runtime=current
            if ident["pid"]!=p.pid or p.pid in pids or ident["qpa"]!="cocoa" or ident["qt_version"]!="6.8.5":raise ValueError("Native identity")
            pids.add(p.pid)
            if before!=sha(out/"fixture.s4p") or cleanup["source_sha256"]!=before or cleanup["project_sha256"]!=sha(d/"fixture.siproject") or cleanup["cycles"]!=48 or cleanup["mode"]!=mode or not cleanup["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Input or cleanup")
            dump(d/"post.json",dict(commit=FIX,tree=TREE,harness=sha(PROBE),exe=sha(exe),runtime=current,session_absent=True,process_exit_code=0))
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"] or sha(src/"tests/workspace_tests.cpp")!=sha(PROBE):raise ValueError("Scope changed")
        reconcile(out)
    finally:git("worktree","remove","--force",str(src))

if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve();out.mkdir(parents=True,exist_ok=True)
    if cmd=="preflight":preflight(out)
    elif cmd=="control":
        gen.EXPECTED_BRANCH=BRANCH;gen.EXPECTED_PARENT=BASE;gen.EXPECTED_FILES=FILES
        gen.control(out/"generation-control")
    elif cmd=="run":native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p.name!="manifest.json"})
    else:raise SystemExit("preflight|control|run SDK OUTPUT|manifest OUTPUT")
