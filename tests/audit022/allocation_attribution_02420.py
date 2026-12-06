"""024_20: one bounded macOS allocation-stack diagnostic, not a leak verdict."""
from memory_lifecycle_02419 import *
import re,time
FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
TREE="76f320f2a7873fda37659ac9839288af401eb479"
BASE_HARNESS=ROOT/"tests/audit022/memory_lifecycle_02419_residual.cpp"
POINTS=(8,18,28,38,48,49)
ROW=re.compile(r"^\s*([\d,]+)\s+calls?\s+for\s+([\d,]+)\s+bytes?\s*:\s*(.*)$",re.I)
def parse(p):
    data={}; key=None
    for line in p.read_text(errors="strict").splitlines():
        m=ROW.match(line)
        if m:
            key=m[3].strip()
            if not key:raise ValueError("Empty stack")
            n,b=(int(m[i].replace(",","")) for i in (1,2))
            data[key]=tuple(a+c for a,c in zip(data.get(key,(0,0)),(n,b)))
        elif key is not None and line.lstrip().startswith("|"):
            # Refuse wrapped format rather than silently dropping frames.
            raise ValueError("Wrapped stack format: retain raw for review")
        elif re.search(r"\bcalls?\s+for\b",line,re.I):
            raise ValueError("Unparsed allocation row: "+line[:200])
    if not data:raise ValueError("No recognized malloc_history allocation rows")
    return data
def capture(pid,p):
    start=time.monotonic()
    with p.open("wb") as f, p.with_suffix(".stderr").open("wb") as err:
        subprocess.run(["malloc_history",str(pid),"-allBySize"],stdout=f,stderr=err,check=True,timeout=75)
    data=parse(p)
    return dict(seconds=time.monotonic()-start,groups=len(data),count=sum(n for n,b in data.values()),bytes=sum(b for n,b in data.values()))
def env_logged(env):
    e=dict(env);e["MallocStackLogging"]="1";e.pop("MallocStackLoggingNoCompact",None);return e
def control(out):
    if sys.platform!="darwin" or platform.machine()!="arm64":raise ValueError("Native ARM64 required")
    for tool in ("malloc_history","clang","sw_vers"):
        if not shutil.which(tool):raise ValueError("Missing tool "+tool)
    d=out/"control";d.mkdir(parents=True)
    runlog(["sw_vers"],os.environ,d/"os.log",10)
    src=d/"control.c";exe=d/"control"
    src.write_text(r'''
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
__attribute__((noinline)) void *retained_marker(void){void *p=malloc(131072);if(!p)abort();memset(p,1,131072);return p;}
__attribute__((noinline)) void *released_marker(void){void *p=malloc(262144);if(!p)abort();memset(p,2,262144);return p;}
int main(void){void *a=retained_marker(),*b=released_marker();free(b);printf("ready\n");fflush(stdout);if(getchar()==EOF)return 2;free(a);printf("freed\n");fflush(stdout);if(getchar()==EOF)return 3;return 0;}
''')
    runlog(["clang","-g","-O0",src,"-o",exe],os.environ,d/"build.log",30)
    machine(exe,"macos-arm64")
    with (d/"process.log").open("wb") as log:
        p=subprocess.Popen([str(exe)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,env=env_logged(os.environ))
        try:
            import select
            def expect(s):
                if not select.select([p.stdout],[],[],10)[0] or p.stdout.readline().strip()!=s:raise ValueError("Control handshake")
            expect(b"ready")
            a=capture(p.pid,d/"retained.txt")
            data=parse(d/"retained.txt")
            n=sum(v[0] for k,v in data.items() if "retained_marker" in k)
            b=sum(v[1] for k,v in data.items() if "retained_marker" in k)
            if n!=1 or b<131072 or any("released_marker" in k for k in data):raise ValueError("Control cannot distinguish freed/live allocation")
            p.stdin.write(b"\n");p.stdin.flush();expect(b"freed")
            c=capture(p.pid,d/"freed.txt")
            if any("retained_marker" in k or "released_marker" in k for k in parse(d/"freed.txt")):raise ValueError("Freed marker still reported")
            p.stdin.write(b"\n");p.stdin.flush()
            if p.wait(timeout=10)!=0:raise ValueError("Control exit")
            dump(d/"receipt.json",dict(status="CONTROL_PASS",retained_count=n,retained_bytes=b,before=a,after=c))
        finally:
            if p.poll() is None:p.kill();p.wait()
def harness(out):
    s=BASE_HARNESS.read_text()
    def replace(a,b):
        nonlocal s
        if s.count(a)!=1:raise ValueError("Harness anchor changed: "+a)
        s=s.replace(a,b)
    replace("cycle>=1&&cycle<=2","cycle>=1&&cycle<=8")
    replace("cycle==3||cycle==22||cycle==42||cycle==62||cycle==82||cycle==102||cycle==122","cycle==8||cycle==18||cycle==28||cycle==38||cycle==48")
    replace("zoneSnapshot(cycle==3||cycle==122)","zoneSnapshot(true)")
    replace('check(f.write(b)==b.size()&&f.flush(),"Sample write");','''check(f.write(b)==b.size()&&f.flush(),"Sample write");
#ifndef _WIN32
  if((phase=="reset2"&&(cycle==8||cycle==18||cycle==28||cycle==38||cycle==48))||phase=="shutdown"){
   const QByteArray prefix=(QFileInfo(f.fileName()).absolutePath()+"/checkpoint-"+QString::number(cycle)).toLocal8Bit();
   const QByteArray ready=prefix+".ready",ack=prefix+".ack";
   FILE *marker=std::fopen(ready.constData(),"w");check(marker,"Checkpoint marker");check(std::fclose(marker)==0,"Checkpoint close");
   // Pause only at explicit diagnostic boundaries, never drive processEvents.
   for(int attempt=0;access(ack.constData(),F_OK)!=0;++attempt){check(attempt<1000,"Checkpoint timeout");usleep(100000);}
  }
#endif''')
    replace("if(i==122)","if(i==48)")
    replace('sample(raw,123,"shutdown",nullptr)','sample(raw,49,"shutdown",nullptr)')
    replace('{"cycles",122}','{"cycles",48}')
    # Existing 15 second settle and native event loop unchanged.
    p=out/"generated_workspace_tests.cpp";p.write_text(s);return p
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
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem20";work.mkdir();src=work/"src";build=work/"build"
    generated=harness(out)
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(generated,src/"tests/workspace_tests.cpp")
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic scope")
        runlog(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=RelWithDebInfo","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"],env,out/"configure.log",300)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",900)
        exe=build/"si_workspace_tests";machine(exe,"macos-arm64");shutil.copyfile(exe,out/"probe")
        runtime=None;pids=set()
        for mode in ("event","idle"):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p")
            snapshots={}
            with (d/"execution.log").open("wb") as f:
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,mode])),env=env_logged(env),stdout=f,stderr=subprocess.STDOUT)
                try:
                    for cycle in POINTS:
                        ready=d/f"checkpoint-{cycle}.ready";deadline=time.monotonic()+240
                        while not ready.exists():
                            if p.poll() is not None or time.monotonic()>deadline:raise ValueError("Missing checkpoint "+str(cycle))
                            time.sleep(.1)
                        snapshots[str(cycle)]=capture(p.pid,d/f"stack-{cycle}.txt")
                        dump(d/"snapshots.json",snapshots)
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
            if before!=sha(out/"fixture.s4p") or c["source_sha256"]!=before or c["project_sha256"]!=sha(d/"fixture.siproject") or c["cycles"]!=48 or c["mode"]!=mode or not c["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Cleanup/input integrity")
            dump(d/"post.json",dict(commit=FIX,tree=TREE,harness=sha(generated),exe=sha(exe),runtime=current,session_absent=True))
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"] or sha(src/"tests/workspace_tests.cpp")!=sha(generated):raise ValueError("Source scope changed")
        reconcile(out)
    finally:git("worktree","remove","--force",str(src))
def reconcile(out):
    fields=("mode","checkpoint","stack","count","bytes","delta_count_from_warmup","delta_bytes_from_warmup","ownership")
    matrix=[];summary={}
    for mode in ("event","idle"):
        d=out/mode;raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,49) for p in ("loaded","basic","advanced","closed","reset0","reset1","reset2")]+[(49,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected:raise ValueError("Raw phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers"))) for x in raw):raise ValueError("Raw state")
        if len({x["pid"] for x in raw})!=1 or any(a["elapsed_ms"]>b["elapsed_ms"] for a,b in zip(raw,raw[1:])):raise ValueError("Raw identity/time")
        totals=json.loads((d/"snapshots.json").read_text());baseline=parse(d/"stack-8.txt")
        summary[mode]={}
        for i in POINTS:
            data=parse(d/f"stack-{i}.txt")
            count=sum(n for n,b in data.values());size=sum(b for n,b in data.values())
            t=totals[str(i)]
            if (count,size,len(data))!=(t["count"],t["bytes"],t["groups"]):raise ValueError("Stack total mismatch")
            for stack in sorted(set(baseline)|set(data)):
                n,b=data.get(stack,(0,0));n0,b0=baseline.get(stack,(0,0))
                matrix.append((mode,i,stack,n,b,n-n0,b-b0,"UNATTRIBUTED"))
            row=next(x for x in raw if x["cycle"]==i and x["phase"]==("shutdown" if i==49 else "reset2"))
            zones=row.get("malloc_zones",[])
            if i!=49 and (not zones or any(z["enumeration_status"]!=0 for z in zones)):raise ValueError("Zone enumeration")
            zone_bytes=sum(z["enumerated_bytes"] for z in zones) if zones else None
            summary[mode][str(i)]=dict(count=count,bytes=size,zone_bytes=zone_bytes,stack_minus_zone_bytes=None if zone_bytes is None else size-zone_bytes,footprint=row["private_footprint"],malloc_live=row["malloc_live"],widgets=row["widgets"],capture_seconds=t["seconds"])
    with (out/"024_20_Allocation_Stack_Attribution.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.writer(f);w.writerow(fields);w.writerows(matrix)
    dump(out/"summary.json",dict(status="STACK_EVIDENCE_ONLY_NOT_OWNERSHIP_OR_NQ06_PASS",modes=summary,rows=len(matrix),limitations=["Aggregate stack keys only, no allocation generation or individual object lifetime proof","Stack history may include anonymous VM and snapshots are non-atomic; differences retained","Instrumentation and checkpoint overhead; not 120-cycle acceptance","No automatic cache/leak/ownership classification"]))
def manifest(out):
    dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p.name!="manifest.json"})
if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="control":control(out)
    elif cmd=="run":native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("control OUTPUT | run SDK OUTPUT | manifest OUTPUT")
