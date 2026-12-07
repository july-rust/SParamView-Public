"""024_23 bounded font allocation diagnostic; not a memory gate verdict."""
from allocation_ownership_02422 import *
import allocation_ownership_02422 as previous

POINTS=(8,18,28,29)
BRANCH="qualification/02423-native-font-reuse"
BASE="3e8aa06c7bd8c925606ddebea70d55075b2768b2"
SCRIPT="tests/audit022/font_reuse_02423.py"
WORKFLOW=".github/workflows/qualification-02423-font-reuse.yml"

def harness(out):
    p=previous.harness(out)
    s=p.read_text()
    anchor="cycle==8||cycle==28"
    if s.count(anchor)!=2:raise ValueError("Checkpoint anchor drift")
    s=s.replace(anchor,"cycle==8||cycle==18||cycle==28")
    if s.count("cycle==8||cycle==18||cycle==28")!=2:raise ValueError("Checkpoint patch")
    if 'if(i==28)' not in s or 'sample(raw,29,"shutdown",nullptr)' not in s:raise ValueError("Cycle limits")
    p.write_text(s)
    return p

def preflight(out):
    import tempfile
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or os.environ["GITHUB_REF_NAME"]!=BRANCH:raise ValueError("Branch identity")
    if git("rev-parse","HEAD^")!=os.environ["EXPECTED_PREPARED_SHA"]:raise ValueError("Prepared parent identity")
    changed=set(git("diff","--name-only",BASE,"HEAD").splitlines())
    if changed!={SCRIPT,WORKFLOW}:raise ValueError("Diagnostic branch scope")
    with tempfile.TemporaryDirectory() as d:
        p=harness(pathlib.Path(d))
        dump(out/"preflight23.json",dict(points=POINTS,phase_rows_per_mode=198,cycles_per_mode=28,
             candidate=FIX,tree=TREE,diagnostic_head=git("rev-parse","HEAD"),
             changed=sorted(changed),harness=sha(p),sample_address_cap=6))

def allocation_path(block):
    # Only classify the current ALLOC stack, not earlier FREE/VM events.
    block=re.split(r"(?m)^[ \t]*(?:VM_ALLOC|VM_DEALLOC|VM_FREE|REALLOC)[ \t]+0x",block,maxsplit=1)[0]
    if re.search(r"HarfBuzz|(?:^|[^A-Za-z0-9_])hb_(?:face|blob|font|ot|shape|buffer)_|QFontEngine.*(?:SfntTable|fontTable)",block,re.I|re.M):
        return "HARFBUZZ_QT_FONT"
    if re.search(r"TFont.*InitShapingGlyphs|CoreText.*(?:Glyph|Font|Shap)|CTFont(?:Get|Create|Copy)",block,re.I):
        return "CORETEXT_FONT"
    return "OTHER_OR_UNIDENTIFIED"

def current(rec,r,addr):
    if not rec or rec.get("status")!="CAPTURED" or addr not in r:return "NOT_VERIFIED",None,None
    s=previous.seq(rec)
    if not previous.valid_seq(s) or s[-1][0]!="ALLOC":return "NOT_VERIFIED",None,None
    block=rec["events"][-1]["block"]
    header=block.splitlines()[0].strip()
    size=re.search(r"\bsize\s*[:=]\s*([\d,]+)",header,re.I)
    return allocation_path(block),header,int(size.group(1).replace(",","")) if size else None

def rank(r,target,excluded):
    return sorted((a for a in r if a not in excluded),key=lambda a:(abs(r[a][1]-target),a))

def capture_checkpoint(pid,d,cycle):
    snap=d/f"checkpoint-{cycle}.ranges"
    raw=read_ranges(snap);r=unique(raw)
    state=d/"selection.json"
    picks=json.loads(state.read_text()) if state.exists() else []
    # Prior sizes guide bounded search only. Every query counts, even non-font.
    new=[]
    if cycle==8:
        for target in (360448,16384,360448,16384):
            candidates=rank(r,target,set(picks))
            if candidates:
                a=candidates[0];picks.append(a);new.append(dict(address=a,target=target))
    elif cycle in (18,28):
        prev=unique(read_ranges(d/f"checkpoint-{8 if cycle==18 else 18}.ranges"))
        changed={a:v for a,v in r.items() if prev.get(a)!=v}
        target=16384 if cycle==18 else 360448
        candidates=rank(changed,target,set(picks))
        if candidates and len(picks)<6:
            a=candidates[0];picks.append(a);new.append(dict(address=a,target=target))
    if len(picks)>6 or len(set(picks))!=len(picks):raise ValueError("Sample cap")
    dump(state,picks)
    dump(d/f"selection-{cycle}.json",dict(new=new,all=picks,policy="prior-size ranking, not path evidence"))
    result={}
    for a in picks:
        try:
            ev=gen.history_query(pid,a,str(cycle),f"{a:x}",d,"malloc_history")
            result[str(a)]={"events":ev,"live":r.get(a),"status":"CAPTURED"}
        except (RuntimeError,subprocess.TimeoutExpired) as e:
            result[str(a)]={"status":"NOT_VERIFIED","reason":str(e),"live":r.get(a)}
    dump(d/f"events-{cycle}.json",result)

def reconcile23(out):
    matrix=[];summary={}
    for mode in ("event","idle"):
        d=out/mode
        raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,29) for p in PHASES]+[(29,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected or len({x["pid"] for x in raw})!=1:raise ValueError("Raw phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers"))) for x in raw):raise ValueError("Raw state")
        if any(a["elapsed_ms"]>b["elapsed_ms"] for a,b in zip(raw,raw[1:])):raise ValueError("Phase clock")
        rows=[read_ranges(d/f"checkpoint-{i}.ranges") for i in POINTS]
        maps=list(map(unique,rows))
        events=[json.loads((d/f"events-{i}.json").read_text()) for i in POINTS]
        owns=[objects(d/f"checkpoint-{i}.objects") for i in POINTS]
        picks=json.loads((d/"selection.json").read_text())
        if len(picks)>6 or len(set(picks))!=len(picks):raise ValueError("Sample cap")
        font_count=0;baseline_font_count=0
        for a in picks:
            records=[e.get(str(a)) for e in events]
            live=[a in r for r in maps]
            amb=[a not in u and any(addr==a for z,addr in rr) for u,rr in zip(maps,rows)]
            paths=[current(rec,r,a) if not b else ("NOT_VERIFIED",None,None) for rec,r,b in zip(records,maps,amb)]
            is_font=any(p[0] in ("HARFBUZZ_QT_FONT","CORETEXT_FONT") for p in paths)
            font_count+=int(is_font)
            baseline_font_count+=int(paths[0][0] in ("HARFBUZZ_QT_FONT","CORETEXT_FONT"))
            transitions=[]
            for i in range(3):
                v="NOT_VERIFIED" if amb[i] or amb[i+1] else transition(records[i],records[i+1],live[i],live[i+1])
                if v=="SAME_GENERATION" and maps[i][a]!=maps[i+1][a]:v="NOT_VERIFIED"
                transitions.append(v)
            matrix.append(dict(mode=mode,address=hex(a),font_sample=is_font,
                range_bytes=[r.get(a,(0,0))[1] if not b else None for r,b in zip(maps,amb)],
                allocation_paths=[p[0] for p in paths],alloc_headers=[p[1] for p in paths],
                requested_bytes=[p[2] for p in paths],transitions=transitions,
                histories=[rec.get("status") if rec else "NOT_QUERIED" for rec in records],
                ownership=[owner(a,o) if live[i] and not amb[i] and paths[i][1] else "UNATTRIBUTED" for i,o in enumerate(owns)]))
        totals=[sum(r.values()) for r in rows]
        metrics=[next(x for x in raw if x["cycle"]==i and x["phase"]==("shutdown" if i==29 else "reset2")) for i in POINTS]
        summary[mode]=dict(bytes=totals,ranges=[len(r) for r in rows],
            zone_counts=[int((d/f"checkpoint-{i}.ranges").read_text().splitlines()[0].split(",")[1]) for i in POINTS],
            deltas=[b-a for a,b in zip(totals,totals[1:])],metrics=metrics,
            font_sample_count=font_count,baseline_font_sample_count=baseline_font_count,
            sample_candidates=len(picks),phase_rows=len(raw),
            sample_status="OBSERVED" if baseline_font_count else "NOT_VERIFIED")
    dump(out/"font-generation-register.json",matrix)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",modes=summary,
         limitations=["Size ranking selects candidates; only current ALLOC stack classifies font path",
         "At most six addresses including non-font per process; no complete font census",
         "Newly selected addresses have no earlier history; missing transitions NOT_VERIFIED",
         "SAME_GENERATION means survival, not proof of active reuse or bounded cache",
         "Non-atomic snapshots, instrumentation effects, basic+ILD only",
         "Allocation path is not retaining ownership; runtime module receipt is not independent byte verification"]))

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
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem23";work.mkdir();src=work/"src";build=work/"build"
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
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,mode])),env=env_logged(env),stdout=f,stderr=subprocess.STDOUT)
                try:
                    for cycle in POINTS:
                        ready=d/f"checkpoint-{cycle}.ready"
                        # Each 10-cycle block contains a 15-second settle per cycle plus phase overhead.
                        # Keep the original workflow/job caps and distinguish timeout from process exit.
                        budget={8:300,18:420,28:420,29:120}[cycle]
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
            if before!=sha(out/"fixture.s4p") or c["source_sha256"]!=before or c["project_sha256"]!=sha(d/"fixture.siproject") or c["cycles"]!=28 or c["mode"]!=mode or not c["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Cleanup/input integrity")
            dump(d/"post.json",dict(commit=FIX,tree=TREE,harness=sha(generated),exe=sha(exe),runtime=current,session_absent=True))
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"] or sha(src/"tests/workspace_tests.cpp")!=sha(generated):raise ValueError("Source scope changed")
        reconcile23(out)
    finally:git("worktree","remove","--force",str(src))

if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="preflight":
        out.mkdir(parents=True,exist_ok=True)
        preflight(out)
    elif cmd=="generation-control":
        gen.EXPECTED_BRANCH=BRANCH
        gen.EXPECTED_PARENT=os.environ["EXPECTED_PREPARED_SHA"]
        gen.EXPECTED_FILES={WORKFLOW}
        gen.control(out/"generation-control")
    elif cmd=="run":
        gen.preflight(out/"native-tools")
        if json.loads((out/"generation-control/validation.json").read_text())["status"]!="CONTROL_QUALIFIED":raise ValueError("Generation control")
        native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("preflight|generation-control|run SDK OUTPUT|manifest OUTPUT")
