"""Bounded diagnostic, independently reconcile raw rows without an automatic technical PASS."""
import csv,hashlib,json,os,pathlib,platform,shutil,statistics,struct,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[2]
ORIGINAL_BASE="7c67adf4dd8e124ae27b109a91ba4338c111be7f"
BASE="1364d7e8e7db573b3b737dd6ab4b070078b72ff5"
HEAD="230da237f8d3ff6e20f4d6abea4a5c4ba14be53b"
MERGE="4222de378452bd1f968c2a183eabe53511147882"
ORIGINAL_TREE="e5e171e68a2e8993494d6671780286ba6cf92b5d"
TREE="a0bb8161d05245f6c9751cac04debc140472aa05"
HARNESS=ROOT/"tests/audit022/memory_lifecycle_02419.cpp"
TARGETS=("windows-x64","windows-arm64","macos-arm64")
PHASES=("loaded","basic","advanced","closed","reset0","reset1","reset2")
METRICS=("rss","private_footprint","peak","threads","handles_fds","widgets","top_widgets","children")
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def dump(p,x):p.write_text(json.dumps(x,indent=2,sort_keys=True)+"\n",encoding="utf-8",newline="\n")
def git(*a):return subprocess.check_output(["git",*a],cwd=ROOT,text=True).strip()
def runlog(a,env,log,t):
    with log.open("wb") as f:subprocess.run(list(map(str,a)),cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,check=True,timeout=t)
def fixture(p):
    # Existing integrated S4P matrix pattern with a fixed 8193-point grid.
    terms=[]
    for s in range(4):
        for r in range(4):
            v=".05" if r==s else ".8" if r//2==s//2 else "0"
            if (r,s)==(0,2):v=".04"
            if (r,s)==(1,2):v=".08"
            terms.append(v+" 0")
    tail=" "+" ".join(terms)+"\n"
    with p.open("wb") as f:
        f.write(b"# Hz S RI R 50\n")
        for i in range(8193):f.write((str(i*1500000)+tail).encode("ascii"))
def machine(p,target):
    with p.open("rb") as f:
        h=f.read(64)
        if target.startswith("windows"):
            if h[:2]!=b"MZ":raise ValueError("Not PE")
            f.seek(struct.unpack_from("<I",h,60)[0]);b=f.read(6)
            if b[:4]!=b"PE\0\0" or struct.unpack_from("<H",b,4)[0]!=(0x8664 if target.endswith("x64") else 0xaa64):raise ValueError("Wrong PE architecture")
        elif struct.unpack_from("<II",h)!=(0xfeedfacf,0x0100000c):raise ValueError("Wrong Mach-O architecture")
def summary(out,target):
    expected=[(0,"initial")]+[(i,p) for i in range(1,13) for p in PHASES]+[(13,"shutdown")]
    result={"target":target,"status":"MEASUREMENTS_ONLY_NOT_NQ06_PASS","variants":{}}
    fields=["target","variant","cycle","phase","warmup","pid",*METRICS,"revisions","results","workers"]
    runtime=None
    with (out/"raw.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
        for v,commit in (("baseline",BASE),("candidate",HEAD)):
            d=out/v;ident=json.loads((d/"identity.json").read_text());p=json.loads((d/"post.json").read_text());c=json.loads((d/"cleanup.json").read_text())
            exe=d/("probe.exe" if target.startswith("windows") else "probe")
            machine(exe,target)
            if p["commit"]!=commit or (v=="candidate" and p["tree"]!=TREE) or p["harness"]!=sha(HARNESS) or p["exe"]!=sha(exe):raise ValueError("Provenance")
            if c["cycles"]!=12 or not c["session_removed"] or not p["session_absent_after_exit"] or c["source_sha256"]!=sha(out/"fixture.s4p") or c["project_sha256"]!=sha(d/"fixture.siproject"):raise ValueError("Cleanup/source identity")
            if ident["qpa"]!=("windows" if target.startswith("windows") else "cocoa") or ident["qt_version"]!="6.8.5":raise ValueError("Runtime")
            if runtime is None:runtime=p["runtime"]
            elif runtime!=p["runtime"]:raise ValueError("Different loaded Qt binary hashes")
            rows=[json.loads(x) for x in (d/"raw.jsonl").read_text().splitlines()]
            if [(x["cycle"],x["phase"]) for x in rows]!=expected:raise ValueError("Sample coverage")
            for x in rows:
                if x["pid"]!=ident["pid"] or x["warmup"]!=(1<=x["cycle"]<=2):raise ValueError("Sample identity")
                if any(type(x[k]) not in (int,float) or not 0<=x[k]<2**53 for k in METRICS) or any(x[k]<=0 for k in METRICS[:5]):raise ValueError("Invalid OS metric")
                if x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers")):raise ValueError("State retained")
                w.writerow(dict(target=target,variant=v,**x))
            if any(a["peak"]>b["peak"] for a,b in zip(rows,rows[1:])):raise ValueError("Peak counter decreased")
            own=json.loads((d/"ownership/ownership.json").read_text())
            if own["fixed"]!=(v=="candidate") or [(x["feature"],x["cycle"]) for x in own["rows"]]!=[(feature,i) for feature in ("ILD","ICN","Eye") for i in range(4)]:raise ValueError("Ownership coverage")
            result["variants"][v]={"ownership":own["rows"]}
            for k in METRICS:
                a=[statistics.median(x[k] for x in rows if x["cycle"]==i and x["phase"].startswith("reset")) for i in range(3,13)]
                result["variants"][v][k]=dict(medians=a,delta=a[-1]-a[0],slope=sum((i-4.5)*y for i,y in enumerate(a))/82.5)
    dump(out/"summary.json",result)
def preflight():
    # A depth-1 fetch marks MERGE shallow. Pretty-format %P then omits
    # parents although the raw Git commit still contains both immutable IDs.
    headers=git("cat-file","-p",MERGE).split("\n\n",1)[0].splitlines()
    parents=[line[7:] for line in headers if line.startswith("parent ")]
    actual=dict(checkout=git("rev-parse","HEAD"),candidate_tree=git("rev-parse",HEAD+"^{tree}"),merge_tree=git("rev-parse",MERGE+"^{tree}"),merge_parents=parents,baseline=git("rev-parse",BASE+"^{commit}"))
    expected=dict(checkout=os.environ["GITHUB_SHA"],candidate_tree=TREE,merge_tree=ORIGINAL_TREE,merge_parents=[ORIGINAL_BASE,BASE],baseline=BASE)
    print("024_19 Git provenance:",json.dumps(actual,sort_keys=True),flush=True)
    if actual!=expected:raise ValueError("Git identity mismatch: "+json.dumps(dict(expected=expected,actual=actual),sort_keys=True))
    if git("rev-parse",BASE+"^{tree}")!=ORIGINAL_TREE or git("diff","--name-only",BASE,HEAD).splitlines()!=["src/gui/analysis/analysis_windows.cpp"]:raise ValueError("Unexpected repair scope")
def native(target,sdk,out):
    sdk=sdk.resolve();out=out.resolve();out.mkdir(parents=True,exist_ok=True);win=target.startswith("windows")
    if target not in TARGETS or sys.platform!=("win32" if win else "darwin") or platform.machine().lower() not in (("amd64","x86_64") if target.endswith("x64") else ("arm64","aarch64")):raise ValueError("Non-native platform")
    preflight()
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!=target or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    fixture(out/"fixture.s4p");env=dict(os.environ)
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="windows" if win else "cocoa"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem19";work.mkdir()
    for v,commit in (("baseline",BASE),("candidate",HEAD)):
        d=out/v;d.mkdir();src=work/("s-"+v);build=work/("b-"+v)
        git("worktree","add","--detach",str(src),commit)
        try:
            if git("-C",str(src),"rev-parse","HEAD")!=commit:raise ValueError("Wrong worktree")
            shutil.copyfile(HARNESS,src/"tests/workspace_tests.cpp")
            if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic changed product")
            args=["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable]
            args+=["-DCMAKE_C_COMPILER=cl","-DCMAKE_CXX_COMPILER=cl","-DCMAKE_OBJECT_PATH_MAX=220"] if win else ["-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"]
            runlog(args,env,d/"configure.log",600)
            runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,d/"build.log",3600)
            exe=build/("si_workspace_tests.exe" if win else "si_workspace_tests");machine(exe,target)
            shutil.copyfile(exe,d/("probe.exe" if win else "probe"))
            before=sha(out/"fixture.s4p");runlog([exe,out/"fixture.s4p",d],env,d/"execution.log",1800)
            ownership=d/"ownership";ownership.mkdir();runlog([exe,out/"fixture.s4p",ownership,"fixed" if v=="candidate" else "unfixed"],env,d/"ownership.log",600)
            ident=json.loads((d/"identity.json").read_text());runtime={}
            for p in ident["modules"]:
                file=pathlib.Path(p).resolve();runtime[file.relative_to(sdk).as_posix()]=sha(file)
            if before!=sha(out/"fixture.s4p") or sha(src/"tests/workspace_tests.cpp")!=sha(HARNESS):raise ValueError("Source/harness changed")
            dump(d/"post.json",dict(commit=commit,tree=git("-C",str(src),"rev-parse","HEAD^{tree}"),harness=sha(HARNESS),exe=sha(exe),runtime=runtime,session_absent_after_exit=not pathlib.Path(ident["session"]).exists()))
        finally:git("worktree","remove","--force",str(src))
    summary(out,target)
    dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p.name!="manifest.json"})
def reconcile(root):
    if len({sha(root/t/"fixture.s4p") for t in TARGETS})!=1:raise ValueError("Cross-platform fixture mismatch")
    for t in TARGETS:
        d=root/t;manifest=json.loads((d/"manifest.json").read_text())
        if manifest!={p.relative_to(d).as_posix():sha(p) for p in d.rglob("*") if p.is_file() and p.name!="manifest.json"}:raise ValueError("Artifact integrity")
        before=[(d/p).read_bytes() for p in ("raw.csv","summary.json")];summary(d,t)
        if before!=[(d/p).read_bytes() for p in ("raw.csv","summary.json")]:raise ValueError("Reconciliation discrepancy")
    p=root/"024_19_R1_Memory_Lifecycle_Raw_Results.csv"
    with p.open("w",newline="",encoding="utf-8") as f:
        writer=None;count=0
        for t in TARGETS:
            with (root/t/"raw.csv").open(newline="",encoding="utf-8") as g:
                rows=csv.DictReader(g)
                if writer is None:writer=csv.DictWriter(f,fieldnames=rows.fieldnames);writer.writeheader()
                for row in rows:writer.writerow(row);count+=1
    if count!=516:raise ValueError("Incorrect aggregate count")
    dump(root/"reconciliation.json",dict(status="RAW_RECONCILED_NOT_NQ06_PASS",rows=count,measured_cycles=60,warmup_cycles=12,csv_sha256=sha(p)))
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="preflight":preflight()
    elif len(sys.argv)==3 and sys.argv[1]=="reconcile":reconcile(pathlib.Path(sys.argv[2]))
    elif len(sys.argv)==5 and sys.argv[1]=="run":native(sys.argv[2],pathlib.Path(sys.argv[3]),pathlib.Path(sys.argv[4]))
    else:raise SystemExit("preflight | run TARGET SDK OUTPUT | reconcile ROOT")
