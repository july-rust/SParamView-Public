"""024_19 residual: bounded three-platform normal-loop retention qualification."""
from memory_lifecycle_02419 import *
FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
FIX_TREE="76f320f2a7873fda37659ac9839288af401eb479"
PROBE=ROOT/"tests/audit022/memory_convergence_02427.cpp"
PHASES=("loaded","basic","advanced","closed","reset0","reset1","reset2")
COMMON=("rss","private_footprint","peak","threads","handles_fds","widgets","top_widgets","children")
MAC=("malloc_live","malloc_allocated","malloc_blocks","vm_internal","vm_external","vm_compressed","vm_virtual")
WIN=("gdi","user")
CYCLES=128
ZONE_CYCLES=(8,28,48,68,88,108,128)
def modes(target):return ("event","idle") if target=="macos-arm64" else ("event",)
def preflight():
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or git("rev-parse",FIX+"^{tree}")!=FIX_TREE:raise ValueError("Git identity")
    if os.environ.get("GITHUB_REF")!="refs/heads/qualification/02427-memory-convergence":raise ValueError("Wrong branch")
    expected={"tests/audit022/memory_convergence_02427.cpp","tests/audit022/memory_convergence_02427.py",".github/workflows/qualification-02427-memory.yml"}
    if set(git("diff","--name-only","40a790493f38dce8e2d9ea8aefe960e097c66955","HEAD").splitlines())!=expected:raise ValueError("Unexpected diagnostic scope")
def calc(a):
    return {"values":a,"delta":a[-1]-a[0],"slope":statistics.linear_regression(range(len(a)),a).slope,
            "first40_slope":statistics.linear_regression(range(40),a[:40]).slope,
            "middle40_slope":statistics.linear_regression(range(40),a[40:80]).slope,
            "last40_slope":statistics.linear_regression(range(40),a[-40:]).slope,
            "last40_min":min(a[-40:]),"last40_max":max(a[-40:]),
            "last40_theil_sen":statistics.median((a[j]-a[i])/(j-i) for i in range(80,120) for j in range(i+1,120)),
            "first20_median":statistics.median(a[:20]),"last20_median":statistics.median(a[-20:]),
            "min":min(a),"max":max(a)}
def summarize(target,out):
    win=target.startswith("windows");keys=COMMON+(WIN if win else MAC)
    result={"status":"MEASUREMENTS_ONLY_NOT_NQ06_PASS","target":target,"commit":FIX,"tree":FIX_TREE,"harness":sha(PROBE),"modes":{}}
    exe=out/("probe.exe" if win else "probe");machine(exe,target)
    result["exe"]=sha(exe)
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!=target or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    runtime=None
    for mode in modes(target):
        d=out/mode;ident=json.loads((d/"identity.json").read_text());c=json.loads((d/"cleanup.json").read_text());p=json.loads((d/"post.json").read_text())
        if ident["qpa"]!=("windows" if win else "cocoa") or ident["qt_version"]!="6.8.5" or not p["session_absent"] or p["process_exit_code"]!=0:raise ValueError("Native/cleanup")
        if p["commit"]!=FIX or p["tree"]!=FIX_TREE or p["harness"]!=sha(PROBE) or p["exe"]!=sha(exe):raise ValueError("Provenance")
        if c["cycles"]!=CYCLES or c["mode"]!=mode or not c["session_removed"] or c["source_sha256"]!=sha(out/"fixture.s4p") or c["project_sha256"]!=sha(d/"fixture.siproject"):raise ValueError("Input/cleanup")
        if runtime is not None and p["runtime"]!=runtime:raise ValueError("Runtime drift")
        runtime=p["runtime"]
        rows=[json.loads(x) for x in (d/"raw.jsonl").read_text().splitlines()]
        if [(x["cycle"],x["phase"]) for x in rows]!=[(0,"initial")]+[(i,p) for i in range(1,CYCLES+1) for p in PHASES]+[(CYCLES+1,"postclose"),(CYCLES+1,"shutdown")]:raise ValueError("Sample coverage")
        for x in rows:
            if x["pid"]!=ident["pid"] or x["warmup"]!=(1<=x["cycle"]<=8) or any(type(x[k]) not in (int,float) or not 0<=x[k]<2**53 for k in (*keys,"elapsed_ms")):raise ValueError("Sample identity")
            if x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers")):raise ValueError("Retained workspace state")
            if ("malloc_zones" in x)!=(not win and (x["phase"] in ("initial","postclose","shutdown") or (x["phase"]=="reset2" and x["cycle"] in ZONE_CYCLES))):raise ValueError("Zone snapshot coverage")
            if "malloc_zones" in x:
                zones=x["malloc_zones"]
                if not zones or len(zones)>128 or [z["slot"] for z in zones]!=list(range(len(zones))):raise ValueError("Zone inventory")
                for z in zones:
                    if z["enumeration_status"]!=0 or not isinstance(z["name"],str) or any(type(z[k]) not in (int,float) or not 0<=z[k]<2**53 for k in ("blocks","live","allocated","enumerated_blocks","enumerated_bytes","enumerated_small_le64")):raise ValueError("Zone metrics")
        if any(a["elapsed_ms"]>b["elapsed_ms"] for a,b in zip(rows,rows[1:])):raise ValueError("Clock")
        late=[x for x in rows if 9<=x["cycle"]<=128 and x["phase"]=="reset2"]
        duration=late[-1]["elapsed_ms"]-late[0]["elapsed_ms"]
        if len(late)!=120 or duration<1800000:raise ValueError("Duration/coverage")
        if len([x for x in rows if "malloc_zones" in x])!=10:raise ValueError("Checkpoint count")
        result["modes"][mode]={"pid":ident["pid"],"rows":len(rows),"measured_duration_ms":duration,"metrics":{k:calc([x[k] for x in late]) for k in keys},"zone_snapshots":[dict(cycle=x["cycle"],zones=x["malloc_zones"]) for x in rows if "malloc_zones" in x]}
    result["runtime"]=runtime
    if len({v["pid"] for v in result["modes"].values()})!=2:raise ValueError("Process identity")
    return result
def native(target,sdk,out):
    sdk=sdk.resolve();out=out.resolve();win=target.startswith("windows")
    if target!="macos-arm64" or sys.platform!=("win32" if win else "darwin") or platform.machine().lower() not in (("amd64","x86_64") if target.endswith("x64") else ("arm64","aarch64")):raise ValueError("Non-native platform")
    preflight();fixture(out/"fixture.s4p");env=dict(os.environ)
    shutil.copyfile(PROBE,out/"harness.cpp")
    shutil.copyfile(__file__,out/"harness.py")
    dump(out/"environment.json",dict(platform=platform.platform(),machine=platform.machine(),python=sys.version,checkout=git("rev-parse","HEAD"),diagnostic_tree=git("rev-parse","HEAD^{tree}"),xcode=subprocess.check_output(["xcodebuild","-version"],text=True),clang=subprocess.check_output(["clang","--version"],text=True),sdk=subprocess.check_output(["xcrun","--sdk","macosx","--show-sdk-version"],text=True)))
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="windows" if win else "cocoa"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem27-convergence";work.mkdir();src=work/"src";build=work/"build"
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(PROBE,src/"tests/workspace_tests.cpp")
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic scope")
        args=["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable]
        args+=["-DCMAKE_C_COMPILER=cl","-DCMAKE_CXX_COMPILER=cl","-DCMAKE_OBJECT_PATH_MAX=220"] if win else ["-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"]
        runlog(args,env,out/"configure.log",600)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",3600)
        exe=build/("si_workspace_tests.exe" if win else "si_workspace_tests");machine(exe,target);shutil.copyfile(exe,out/("probe.exe" if win else "probe"))
        for mode in modes(target):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p")
            runlog([exe,out/"fixture.s4p",d,mode],env,d/"execution.log",5400)
            ident=json.loads((d/"identity.json").read_text())
            runtime={pathlib.Path(p).resolve().relative_to(sdk).as_posix():sha(pathlib.Path(p).resolve()) for p in ident["modules"]}
            if before!=sha(out/"fixture.s4p") or sha(src/"tests/workspace_tests.cpp")!=sha(PROBE):raise ValueError("Input changed")
            dump(d/"post.json",dict(commit=git("-C",str(src),"rev-parse","HEAD"),tree=git("-C",str(src),"rev-parse","HEAD^{tree}"),harness=sha(PROBE),exe=sha(exe),runtime=runtime,session_absent=not pathlib.Path(ident["session"]).exists(),process_exit_code=0))
        dump(out/"summary.json",summarize(target,out))
        dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p.name!="manifest.json"})
    finally:git("worktree","remove","--force",str(src))
def reconcile(root):
    raise ValueError("Cross-platform reconciliation intentionally excluded in 024_27")
    if len({sha(root/t/"fixture.s4p") for t in TARGETS})!=1:raise ValueError("Fixture mismatch")
    allrows=[];result={}
    for t in TARGETS:
        d=root/t
        if json.loads((d/"manifest.json").read_text())!={p.relative_to(d).as_posix():sha(p) for p in d.rglob("*") if p.is_file() and p.name!="manifest.json"}:raise ValueError("Artifact integrity")
        s=summarize(t,d);original=json.loads((d/"summary.json").read_text())
        # Floating point regression may differ in the last bits across CPUs.
        for mode in modes(t):
            for key,m in s["modes"][mode]["metrics"].items():
                for field in ("slope","last40_slope"):
                    old=original["modes"][mode]["metrics"][key][field]
                    if abs(m[field]-old)>max(1e-8,abs(old)*1e-10):raise ValueError("Slope mismatch")
                    m[field]=old
            for line in (d/mode/"raw.jsonl").read_text().splitlines():
                row=json.loads(line);row.pop("malloc_zones",None);allrows.append(dict(target=t,mode=mode,**row))
        if s!=original:raise ValueError("Summary mismatch")
        result[t]=s
    if len(allrows)!=3*(1+128*7+2)+1*(1+128*7+2):raise ValueError("Aggregate coverage")
    p=root/"024_19_Residual_Raw_Results.csv"
    fields=sorted(set().union(*(row.keys() for row in allrows)))
    with p.open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(allrows)
    dump(root/"reconciliation.json",dict(status="RAW_RECONCILED_NOT_NQ06_PASS",rows=len(allrows),measured_cycles=480,warmup_cycles=32,csv_sha256=sha(p),targets=result))
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="preflight":preflight()
    elif len(sys.argv)==5 and sys.argv[1]=="run":native(sys.argv[2],pathlib.Path(sys.argv[3]),pathlib.Path(sys.argv[4]))
    elif len(sys.argv)==3 and sys.argv[1]=="reconcile":reconcile(pathlib.Path(sys.argv[2]))
    else:raise SystemExit("preflight | run TARGET SDK OUTPUT | reconcile ROOT")
