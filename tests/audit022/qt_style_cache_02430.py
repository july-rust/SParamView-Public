"""024_30: bounded QHash/QRenderRule prospective lifecycle contrast, not direct owner proof."""
from memory_lifecycle_02419 import *
import allocation_generation_02421 as gen
import collections,time,re,hashlib

BASE="c4c23553d84c23ba166f17e84f1f3a67df0cbeff"
FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
TREE="76f320f2a7873fda37659ac9839288af401eb479"
BRANCH="qualification/02430-qt-style-cache"
PROBE=ROOT/"tests/audit022/qt_style_cache_02430.cpp"
FILES={"tests/audit022/qt_style_cache_02430.cpp","tests/audit022/qt_style_cache_02430.py",".github/workflows/qualification-02430-qt-style-cache.yml"}
POINTS=((0,"initial"),(8,"reset2"),(18,"reset2"),(28,"reset2"),(29,"postclose"),(29,"shutdown"),(30,"application-p5"))
LIMITS=(16,32,64,128,256,512,1024,4096,16384)
CAP=8
DISCOVERY=16
QUERY_CAP=48
SEED='SParamView-02430-v1'
PER_BIN=8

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
def selection(a,b):
    # Deterministic discovery sample; not a census. Exact enumerated size 48.
    candidates=[x for x,n in b.items() if n==48 and a.get(x)!=n]
    return sorted(candidates,key=lambda x:(hashlib.sha256(f"{SEED}:{x:x}".encode()).hexdigest(),x))[:DISCOVERY]
def target(rec,n):
    if n!=48 or not sequence(rec) or sequence(rec)[-1][0]!="ALLOC":return False
    block=rec["events"][-1]["block"]
    line=block.splitlines()[0]
    # Darwin malloc_history emits requested size in brackets, typically [size=40] or [40].
    # If the header does not establish it, do not guess from allocator range size.
    return bool(re.search(r"\[\s*(?:size\s*=\s*)?40\s*(?:bytes?)?\s*\]",line,re.I)
                and re.search(r"QHash",block) and re.search(r"QRenderRule",block))
def history(pid,a,point,d):
    h=d/"history";h.mkdir(exist_ok=True)
    key=h/f"{stem(point)}-{a:x}"
    started=time.monotonic_ns()
    try:
        p=subprocess.run(["malloc_history",str(pid),f"0x{a:x}"],capture_output=True,timeout=12)
        key.with_suffix(".stdout.txt").write_bytes(p.stdout)
        key.with_suffix(".stderr.txt").write_bytes(p.stderr)
        if p.returncode:raise ValueError(f"malloc_history exit {p.returncode}")
        text=p.stdout.decode("utf-8","replace")
        events=gen.parse_event_blocks(text,a)
        if re.search(r"(?im)^\s*(?:REALLOC|VM_ALLOC|VM_DEALLOC)\s+0x"+f"{a:x}"+r"(?:-|[\s])",text):raise ValueError("Other event kind at exact address")
        if re.search(r"(?i)(truncat|log.*(?:lost|incomplete)|failed to read|unable to read)",p.stderr.decode("utf-8","replace")):raise ValueError("History warning")
        return dict(status="CAPTURED",events=events,started_ns=started,ended_ns=time.monotonic_ns())
    except subprocess.TimeoutExpired as e:
        key.with_suffix(".stdout.txt").write_bytes(e.stdout or b"")
        key.with_suffix(".stderr.txt").write_bytes(e.stderr or b"")
        return dict(status="NOT_VERIFIED",reason=str(e),started_ns=started,ended_ns=time.monotonic_ns())
    except (ValueError,RuntimeError,subprocess.SubprocessError) as e:
        return dict(status="NOT_VERIFIED",reason=str(e),started_ns=started,ended_ns=time.monotonic_ns())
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
    discovery={}
    if index==2:
        _,a=read_ranges(d/(stem(POINTS[1])+".ranges"))
        candidates=selection(a,r)
        discovery={str(x):history(pid,x,point,d)|{"range_size":r[x]} for x in candidates}
        picks.extend(x for x in candidates if target(discovery[str(x)],r[x]))
        del picks[CAP:]
        result={str(x):discovery[str(x)] for x in picks}
    else:
        result={str(x):history(pid,x,point,d)|{"range_size":r.get(x,0)} for x in picks}
    if len(set(picks))!=len(picks) or len(picks)>CAP:raise ValueError("Selection cap")
    dump(d/(stem(point)+".json"),dict(zone=hex(z),addresses=list(picks),histories=result,discovery=discovery))
def reconcile(out):
    result={};reg=[]
    for mode in ("teardown","control"):
        d=out/mode
        raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,29) for p in PHASES]+[(29,"postclose"),(29,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected or len({x["pid"] for x in raw})!=1:raise ValueError("Phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("workers","results","revisions"))) for x in raw):raise ValueError("Raw state")
        if any(a["elapsed_ms"]>b["elapsed_ms"] for a,b in zip(raw,raw[1:])):raise ValueError("Clock")
        if [(x["cycle"],x["phase"]) for x in raw if "malloc_zones" in x]!=list(POINTS[:-1]):raise ValueError("Zone coverage")
        ranges=[];captures=[];zones=[];snapshots=[]
        for i,point in enumerate(POINTS):
            z,r=read_ranges(d/(stem(point)+".ranges"));ranges.append(r);zones.append(z)
            if i<6:
                row=next(x for x in raw if (x["cycle"],x["phase"])==point)
                zz=row["malloc_zones"]
                if any(v["enumeration_status"]!=0 for v in zz):raise ValueError("Zone enumeration failure")
                default=[v for v in zz if v["name"]=="DefaultMallocZone"]
                if len(default)!=1 or (default[0]["enumerated_blocks"],default[0]["enumerated_bytes"])!=(len(r),sum(r.values())):raise ValueError("Default snapshot mismatch")
            rec=json.loads((d/(stem(point)+".json")).read_text())
            if rec["zone"]!=hex(z) or len(rec["addresses"])>CAP or set(rec["histories"])!=set(map(str,rec["addresses"])):raise ValueError("Capture receipt")
            if any(v["range_size"]!=r.get(int(a),0) for a,v in rec["histories"].items()):raise ValueError("Range/history mismatch")
            captures.append(rec);snapshots.append(dict(point=point,count=len(r),bytes=sum(r.values())))
        if len(set(zones))!=1:raise ValueError("Default zone identity drift")
        picks=captures[2]["addresses"];disc=captures[2]["discovery"]
        candidates=selection(ranges[1],ranges[2])
        if set(disc)!=set(map(str,candidates)) or any(v["range_size"]!=ranges[2].get(int(a),0) for a,v in disc.items()):raise ValueError("Discovery integrity")
        expected_picks=[a for a in candidates if target(disc[str(a)],ranges[2][a])][:CAP]
        if picks!=expected_picks or any(c["addresses"] for c in captures[:2]) or any(c["addresses"]!=picks for c in captures[2:]) or any(c["discovery"] for i,c in enumerate(captures) if i!=2):raise ValueError("Fixed cohort")
        queries=len(disc)+sum(len(c["histories"]) for c in captures[3:])
        if queries>QUERY_CAP:raise ValueError("History cap")
        life=json.loads((d/(stem(POINTS[-1])+".lifecycle.json")).read_text())
        final=json.loads((d/"checkpoint-30-application-final.json").read_text())
        ident=json.loads((d/"style-identity.json").read_text())
        if life["pid"]!=raw[0]["pid"] or life["mode"]!=mode or life["application_destroyed"]!=(mode=="teardown") or final["pid"]!=life["pid"] or final["application_destroyed"] is not True or not ident["stylesheet_nonempty"]:raise ValueError("Lifecycle witness")
        for a in picks:
            sizes=[r.get(a,0) for r in ranges]
            records=[v["histories"].get(str(a)) for v in captures]
            tr=[transition(records[i],records[i+1],sizes[i],sizes[i+1]) for i in range(len(POINTS)-1)]
            # Lifecycle association is interval-local; replacement generations are separate.
            reg.append(dict(mode=mode,address=hex(a),sizes=sizes,transitions=tr,history_status=[v.get("status") if v else "NOT_REQUESTED" for v in records],paths=[path_hint(v,n) for v,n in zip(records,sizes)],retaining_owner="OWNER_UNKNOWN"))
        result[mode]=dict(pid=raw[0]["pid"],phase_rows=len(raw),snapshots=snapshots,discovery_count=len(disc),discovery_captured=sum(v["status"]=="CAPTURED" for v in disc.values()),cohort_count=len(picks),cohort_status="SELECTED" if picks else "NOT_REPRODUCED_IN_BOUNDED_SAMPLE",history_queries=queries,life=life,final=final,style=ident)
    if result["teardown"]["pid"]==result["control"]["pid"]:raise ValueError("Distinct process required")
    dump(out/"generation-register.json",reg)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",modes=result,seed=SEED,
        limitations=["Bounded exact-48-byte P1 discovery sample; missing matches are not absence", "Requested size and stack must match; original addresses not reused across processes", "Static source plus lifecycle timing is not direct retaining ownership", "One fixed-order process pair; no bound or leak verdict", "P5 uses C/allocator APIs only; snapshots non-atomic", "Qt runtime hash receipts, not independently rehashed binaries"]))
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
    assert transition(c,a,16,16)=="GENERATION_UNKNOWN"
    assert selection({}, {i:48 for i in range(1,25)})==selection({}, {i:48 for i in reversed(range(1,25))})
    assert len(selection({}, {i:48 for i in range(1,25)}))==DISCOVERY
    assert selection({1:48},{1:48,2:64})==[]
    t={"status":"CAPTURED","events":[{"kind":"ALLOC","block":"ALLOC 0xabc-0xad4 [size=40]\nQHash<QRenderRule>"}]}
    assert target(t,48) and not target(t,64) and not target({"status":"CAPTURED","events":[{"kind":"ALLOC","block":"ALLOC 0xabc [size=48]\nQHash<QRenderRule>"}]},48)
    assert DISCOVERY+4*CAP==QUERY_CAP
    dump(out/"preflight30.json",dict(status="PASS",points=POINTS,cap=CAP,discovery=DISCOVERY,query_cap=QUERY_CAP,files=sorted(FILES),harness=sha(PROBE)))

def native(sdk,out):
    sdk=sdk.resolve();out=out.resolve()
    if sys.platform!="darwin" or platform.machine()!="arm64" or git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or git("rev-parse",FIX+"^{tree}")!=TREE:raise ValueError("Native provenance")
    control_receipt=json.loads((out/"generation-control/validation.json").read_text())
    if control_receipt["status"]!="CONTROL_QUALIFIED" or any(v!="PASS" for v in control_receipt["checks"].values()):raise ValueError("Generation control gate")
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!="macos-arm64" or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    fixture(out/"fixture.s4p");shutil.copyfile(PROBE,out/"harness.cpp");shutil.copyfile(__file__,out/"harness.py")
    env=dict(os.environ)
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH","MALLOCSTACKLOGGING","MALLOCSTACKLOGGINGNOCOMPACT"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="cocoa";env["MallocStackLoggingNoCompact"]="1"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem30";work.mkdir();src=work/"src";build=work/"build"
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
        for mode in ("teardown","control"):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p");picks=[]
            with (d/"execution.log").open("wb") as log:
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,mode])),env=env,stdout=log,stderr=subprocess.STDOUT)
                try:
                    for point,budget in zip(POINTS,(120,360,360,360,120,120,120)):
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
            if before!=sha(out/"fixture.s4p") or cleanup["source_sha256"]!=before or cleanup["project_sha256"]!=sha(d/"fixture.siproject") or cleanup["cycles"]!=28 or cleanup["mode"]!="event" or not cleanup["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Input or cleanup")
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
        gen.finalize(out/"generation-control")
        v=json.loads((out/"generation-control/validation.json").read_text())
        if v["status"]!="CONTROL_QUALIFIED" or any(x!="PASS" for x in v["checks"].values()):raise ValueError("Control finalization failed")
    elif cmd=="run":native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p!=out/"manifest.json"})
    else:raise SystemExit("preflight|control|run SDK OUTPUT|manifest OUTPUT")
