"""024_24 scoped diagnostic, not a MEM-05 verdict."""
from allocation_ownership_02422 import *
import allocation_ownership_02422 as old
import font_reuse_02423 as font
import csv
POINTS=(8,18,19)
BASE="9b24e930fdcc26734a53ee514ed0d2f8bfc3cb4d"
BRANCH="qualification/02424-native-cf-observer-lifecycle"
FILES={"tests/audit022/cf_observer_02424.py","tests/audit022/cf_observer_02424.c",".github/workflows/qualification-02424-cf-observer.yml"}

def harness(out):
    p=old.harness(out)
    s=p.read_text()
    def change(a,b,n=1):
        nonlocal s
        if s.count(a)!=n:raise ValueError("Anchor drift: "+a)
        s=s.replace(a,b)
    change("cycle==8||cycle==28","cycle==8||cycle==18",2)
    change("if(i==28)","if(i==18)")
    change('sample(raw,29,"shutdown",nullptr)','sample(raw,19,"shutdown",nullptr)')
    change('{"cycles",28}','{"cycles",18}')
    change("#include <mach-o/dyld.h>","#include <mach-o/dyld.h>\n#include <dlfcn.h>")
    a='check(f.write(b)==b.size()&&f.flush(),"Sample write");'
    change(a,a+'''
#ifndef _WIN32
  auto mark=reinterpret_cast<void(*)(int,const char*)>(dlsym(RTLD_DEFAULT,"spv24_mark"));
  check(mark,"Observer interposer missing");mark(cycle,phase.toUtf8().constData());
#endif
''')
    p.write_text(s)
    return p

def preflight(out):
    import tempfile
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or os.environ["GITHUB_REF_NAME"]!=BRANCH or git("rev-parse","HEAD^")!=BASE:raise ValueError("Branch identity")
    if set(git("diff","--name-only",BASE,"HEAD").splitlines())!=FILES:raise ValueError("Diagnostic scope")
    with tempfile.TemporaryDirectory() as d:
        p=harness(pathlib.Path(d))
        dump(out/"preflight24.json",dict(points=POINTS,cycles=18,phase_rows_per_mode=128,candidate=FIX,tree=TREE,changed=sorted(FILES),harness=sha(p)))

def trace_env(env,lib,trace):
    e=dict(env)
    if e.get("DYLD_INSERT_LIBRARIES"):raise ValueError("Unexpected preexisting interposer")
    e["DYLD_INSERT_LIBRARIES"]=str(lib.resolve());e["SPV24_TRACE"]=str(trace.resolve())
    return e

def trace_read(p):
    rows=[];pending={};active={};overlaps=[];events=[]
    for i,r in enumerate(csv.reader(p.open()),1):
        if len(r)!=18 or int(r[0])!=i or int(r[17])!=0:raise ValueError("Trace sequence/loss")
        seq,clock,pid,tid=map(int,r[:4]);kind=r[4];call=int(r[5]);api=r[6]
        center,observer,name,obj,cb,caller,image,symbol=r[7:15]
        cycle=int(r[15]);phase=r[16]
        if rows and (clock<rows[-1]["clock"] or pid!=rows[0]["pid"]):raise ValueError("Trace clock/PID")
        row=dict(seq=seq,clock=clock,pid=pid,tid=tid,kind=kind,call=call,api=api,center=center,observer=observer,name=name,object=obj,callback=cb,caller=caller,image=image,symbol=symbol,cycle=cycle,phase=phase)
        rows.append(row)
        if kind=="M":
            if api!="MARK" or call!=0:raise ValueError("Marker")
        elif kind=="B":
            if call!=seq or api not in ("ADD","REMOVE","REMOVE_ALL"):raise ValueError("Begin")
            pending[call]=row
            for other in pending.values():
                if other is not row and (other["center"],other["observer"])==(center,observer):
                    overlaps.extend([call,other["call"]])
        elif kind=="E":
            b=pending.pop(call,None)
            if b is None or any(b[k]!=row[k] for k in ("tid","api","center","observer","object","callback")):raise ValueError("Call pair")
            b["end_seq"]=seq;events.append(b)
        else:raise ValueError("Event kind")
    if pending or not rows:raise ValueError("Incomplete trace")
    # Conservative ledger: observed registrations only. Duplicate adds and
    # overlapping calls cannot establish an exact registration count.
    ambiguous=set()
    for b in sorted(events,key=lambda x:x["end_seq"]):
        key=(b["center"],b["observer"]);k=key+(b["name"],b["object"],b["callback"])
        if b["call"] in overlaps or b["name"]=="!":ambiguous.add(key)
        if b["api"]=="ADD":
            if k in active:ambiguous.add(key);b["verdict"]="DUPLICATE_ADD_NOT_VERIFIED"
            else:b["verdict"]="OBSERVED_ADD"
            active[k]=b
        else:
            matches=[x for x in active if x[:2]==key and (b["api"]=="REMOVE_ALL" or ((b["name"]=="-" or x[2]==b["name"]) and (b["object"]=="0" or x[3]==b["object"])))]
            for x in matches:active.pop(x)
            b["matched"]=len(matches);b["verdict"]="OBSERVED_REMOVAL" if matches else "UNMATCHED_EVENT"
        if key in ambiguous:b["verdict"]="NOT_VERIFIED"
    return rows,events,[dict(registration=list(k),add_seq=b["seq"],status="NOT_VERIFIED" if k[:2] in ambiguous else "OBSERVED_ADD_WITHOUT_OBSERVED_REMOVAL") for k,b in active.items()],len(set(overlaps))

def control24(out):
    d=out/"observer-control";d.mkdir()
    source=pathlib.Path(__file__).with_suffix(".c")
    lib=d/"observer.dylib";exe=d/"control"
    flags=["clang","-std=c11","-arch","arm64","-mmacosx-version-min=12.0","-g","-O0","-Wall","-Wextra","-Werror","-Wno-deprecated-declarations"]
    runlog(flags+["-dynamiclib",source,"-framework","CoreFoundation","-o",lib],os.environ,d/"library-build.log",60)
    runlog(flags+["-DCONTROL",source,"-framework","CoreFoundation","-o",exe],os.environ,d/"control-build.log",60)
    machine(exe,"macos-arm64")
    trace=d/"observer.csv"
    runlog([exe],trace_env(os.environ,lib,trace),d/"callback.log",30)
    log=(d/"callback.log").read_text()
    m=re.search(r"(?m)^([0-9a-f]+),([0-9a-f]+)$",log)
    if not m or "CALLBACK_CONTROL_PASS" not in log:raise ValueError("Control callbacks")
    rows,ev,remaining,overlap=trace_read(trace)
    def ops(observer):return [(e["api"],e["name"],e.get("matched")) for e in ev if e["observer"]==observer]
    a="SParamView02424-A".encode().hex();b="SParamView02424-B".encode().hex()
    if ops(m[1])!=[("ADD",a,None),("ADD",b,None),("REMOVE",a,1),("REMOVE_ALL","-",1)] or ops(m[2])!=[("ADD",a,None)] or overlap:raise ValueError("Control trace correspondence")
    if any(r["registration"][1]==m[1] for r in remaining) or not any(r["registration"][1]==m[2] for r in remaining):raise ValueError("Retained control")
    if [(r["cycle"],r["phase"]) for r in rows if r["kind"]=="M"]!=[(0,"control-start"),(1,"control-end")]:raise ValueError("Control markers")
    dump(d/"receipt.json",dict(status="CONTROL_PASS",events=ev,remaining=remaining,library_sha256=sha(lib),exe_sha256=sha(exe)))

def capture_checkpoint(pid,d,cycle):
    rr=read_ranges(d/f"checkpoint-{cycle}.ranges");r=unique(rr)
    state=d/"selection.json";picks=json.loads(state.read_text()) if state.exists() else []
    if cycle==8:
        candidates=sorted(r,key=lambda a:(abs(r[a][1]-14336),a))
        picks=candidates[:2]
    elif cycle==18:
        prev=unique(read_ranges(d/"checkpoint-8.ranges"))
        candidates=sorted((a for a in r if a not in picks and prev.get(a)!=r[a]),key=lambda a:(abs(r[a][1]-14336),a))
        picks+=candidates[:1]
    if len(picks)>3:raise ValueError("Sample cap")
    dump(state,picks);result={}
    for a in picks:
        try:result[str(a)]={"events":gen.history_query(pid,a,str(cycle),f"{a:x}",d,"malloc_history"),"live":r.get(a),"status":"CAPTURED"}
        except (RuntimeError,subprocess.TimeoutExpired) as e:result[str(a)]={"status":"NOT_VERIFIED","reason":str(e),"live":r.get(a)}
    dump(d/f"events-{cycle}.json",result)

def reconcile24(out):
    summary={};register=[]
    for mode in ("event","idle"):
        d=out/mode
        raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,19) for p in PHASES]+[(19,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected or len({x["pid"] for x in raw})!=1:raise ValueError("Phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers"))) for x in raw):raise ValueError("Raw state")
        rows,events,remaining,overlap=trace_read(d/"observer.csv")
        if rows[0]["pid"]!=raw[0]["pid"] or [(x["cycle"],x["phase"]) for x in rows if x["kind"]=="M"]!=expected:raise ValueError("Trace phase identity")
        marker=(0,"startup")
        for r in rows:
            if r["kind"]=="M":marker=(r["cycle"],r["phase"])
            elif r["kind"]=="B":r["previous_phase_marker"]=marker
        dump(d/"observer-ledger.json",dict(events=events,remaining=remaining,overlapping_calls=overlap,scope="observed public API only"))
        snapshots=[read_ranges(d/f"checkpoint-{i}.ranges") for i in POINTS];maps=list(map(unique,snapshots))
        captures=[json.loads((d/f"events-{i}.json").read_text()) for i in POINTS]
        picks=json.loads((d/"selection.json").read_text())
        for a in picks:
            histories=[x.get(str(a)) for x in captures];live=[a in r for r in maps]
            paths=[];amb=[]
            for h,r,rr in zip(histories,maps,snapshots):
                ambiguous=a not in r and any(addr==a for z,addr in rr);amb.append(ambiguous)
                seq=old.seq(h)
                block=h["events"][-1]["block"] if h and old.valid_seq(seq) and seq[-1][0]=="ALLOC" and a in r and not ambiguous else ""
                block=re.split(r"(?m)^[ \t]*(?:VM_ALLOC|VM_DEALLOC|VM_FREE|REALLOC)[ \t]+0x",block,maxsplit=1)[0]
                paths.append("CF_NOTIFICATION_PATH" if re.search(r"CFNotificationCenter|__CFNotification|_CFXNotification",block,re.I) else "OTHER_OR_NOT_VERIFIED")
            transitions=[]
            for i in range(2):
                v="NOT_VERIFIED" if amb[i] or amb[i+1] else old.transition(histories[i],histories[i+1],live[i],live[i+1])
                if v=="SAME_GENERATION" and maps[i][a]!=maps[i+1][a]:v="NOT_VERIFIED"
                transitions.append(v)
            register.append(dict(mode=mode,address=hex(a),sizes=[r.get(a,(0,0))[1] for r in maps],paths=paths,transitions=transitions,observer_allocation_link="NOT_VERIFIED"))
        summary[mode]=dict(pid=raw[0]["pid"],phase_rows=len(raw),trace_rows=len(rows),api_calls=len(events),remaining_observed=len(remaining),overlaps=overlap,range_counts=[len(r) for r in snapshots],bytes=[sum(r.values()) for r in snapshots],samples=len(picks))
    dump(out/"observer-allocation-register.json",register)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",modes=summary,limitations=["Public API interposition does not prove internal framework coverage","Observed adds/removals are not a complete registration census","Pointer identity and temporal correlation do not establish allocation ownership","No direct retaining link established by this method","Basic+ILD only; non-atomic snapshots and instrumentation effects"]))
def native(sdk,out):
    out=out.resolve();sdk=sdk.resolve()
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or git("rev-parse",FIX+"^{tree}")!=TREE:raise ValueError("Git provenance")
    if json.loads((out/"control/receipt.json").read_text())["status"]!="CONTROL_PASS":raise ValueError("Control not qualified")
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!="macos-arm64" or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    fixture(out/"fixture.s4p");env=dict(os.environ)
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="cocoa"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem24";work.mkdir();src=work/"src";build=work/"build"
    generated=harness(out)
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(generated,src/"tests/workspace_tests.cpp")
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic scope")
        runlog(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=RelWithDebInfo","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"],env,out/"configure.log",300)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",900)
        exe=build/"si_workspace_tests";machine(exe,"macos-arm64");shutil.copyfile(exe,out/"probe")
        runlog(["dsymutil",exe,"-o",out/"probe.dSYM"],env,out/"dsym.log",180)
        a=gen.run_capture(["dwarfdump","--uuid",exe]);b=gen.run_capture(["dwarfdump","--uuid",out/"probe.dSYM"])
        if a.split()[1]!=b.split()[1]:raise ValueError("Executable/dSYM UUID mismatch")
        dump(out/"uuid.json",dict(executable=a,dsym=b))
        runtime=None;pids=set()
        for mode in ("event","idle"):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p")
            
            with (d/"execution.log").open("wb") as f:
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,mode])),env=trace_env(env_logged(env),out/"observer-control"/"observer.dylib",d/"observer.csv"),stdout=f,stderr=subprocess.STDOUT)
                try:
                    for cycle in POINTS:
                        ready=d/f"checkpoint-{cycle}.ready"
                        # 20 measured cycles each contain a 15-second settle plus phase overhead.
                        # Keep the original workflow/job caps and distinguish timeout from process exit.
                        budget={8:300,18:420,19:120}[cycle]
                        deadline=time.monotonic()+budget
                        while not ready.exists():
                            if p.poll() is not None:raise ValueError(f"Process exited {p.returncode} before checkpoint {cycle}")
                            if time.monotonic()>deadline:raise TimeoutError(f"Checkpoint {cycle} exceeded {budget}s in {mode}")
                            time.sleep(.1)
                        capture_checkpoint(p.pid,d,cycle)
                        (d/f"checkpoint-{cycle}.ack").touch(exist_ok=False)
                    if p.wait(timeout=30)!=0:raise ValueError("Native process failed")
                finally:
                    if p.poll() is None:p.kill();p.wait()
            ident=json.loads((d/"identity.json").read_text());c=json.loads((d/"cleanup.json").read_text())
            current={pathlib.Path(x).resolve().relative_to(sdk).as_posix():sha(pathlib.Path(x).resolve()) for x in ident["modules"]}
            if runtime is not None and runtime!=current:raise ValueError("Runtime drift")
            runtime=current
            if ident["pid"]!=p.pid or p.pid in pids or ident["qpa"]!="cocoa" or ident["qt_version"]!="6.8.5":raise ValueError("Process identity")
            pids.add(p.pid)
            if before!=sha(out/"fixture.s4p") or c["source_sha256"]!=before or c["project_sha256"]!=sha(d/"fixture.siproject") or c["cycles"]!=18 or c["mode"]!=mode or not c["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Cleanup/input integrity")
            dump(d/"post.json",dict(commit=FIX,tree=TREE,harness=sha(generated),exe=sha(exe),runtime=current,session_absent=True))
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"] or sha(src/"tests/workspace_tests.cpp")!=sha(generated):raise ValueError("Source scope changed")
        reconcile24(out)
    finally:git("worktree","remove","--force",str(src))


if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="preflight":
        out.mkdir(parents=True,exist_ok=True);preflight(out)
    elif cmd=="control":
        control24(out)
        gen.EXPECTED_BRANCH=BRANCH;gen.EXPECTED_PARENT=BASE;gen.EXPECTED_FILES=FILES
        gen.control(out/"generation-control")
    elif cmd=="run":
        gen.preflight(out/"native-tools")
        if json.loads((out/"observer-control/receipt.json").read_text())["status"]!="CONTROL_PASS" or json.loads((out/"generation-control/validation.json").read_text())["status"]!="CONTROL_QUALIFIED":raise ValueError("Control gate")
        native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("preflight|control|run SDK OUTPUT|manifest OUTPUT")
