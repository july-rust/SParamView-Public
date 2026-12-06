"""024_19-R2: bounded macOS phase isolation; no automatic technical PASS."""
from memory_lifecycle_02419 import *
FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
FIX_TREE="76f320f2a7873fda37659ac9839288af401eb479"
PROBE=ROOT/"tests/audit022/memory_lifecycle_02419_r2.cpp"
MODES={"idle":[],"load":["loaded"],"basic":["loaded","basic"],"full":["loaded","basic","advanced","closed"]}
KEYS=("rss","private_footprint","peak","threads","handles_fds","widgets","top_widgets","children","malloc_live","malloc_allocated","malloc_blocks","vm_internal","vm_external","vm_compressed","vm_virtual")
def main(sdk,out):
    sdk=sdk.resolve();out=out.resolve()
    if sys.platform!="darwin" or platform.machine().lower()!="arm64":raise ValueError("Native ARM64 required")
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or git("rev-parse",FIX+"^{tree}")!=FIX_TREE:raise ValueError("Git identity")
    receipt=json.loads((out/"qt-security/release-sdk-receipt.json").read_text())
    if receipt["status"]!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt["target"]!="macos-arm64" or receipt["qt_version"]!="6.8.5" or receipt["patches"]!=35:raise ValueError("SDK identity")
    fixture(out/"fixture.s4p");env=dict(os.environ)
    for k in list(env):
        if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH"):env.pop(k)
    env["PATH"]=str(sdk/"bin")+os.pathsep+env["PATH"];env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="cocoa"
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem19-r2";work.mkdir();src=work/"src";build=work/"build"
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(PROBE,src/"tests/workspace_tests.cpp")
        if git("-C",str(src),"diff","--name-only").splitlines()!=["tests/workspace_tests.cpp"]:raise ValueError("Diagnostic scope")
        runlog(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"],env,out/"configure.log",600)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",3600)
        exe=build/"si_workspace_tests";machine(exe,"macos-arm64");shutil.copyfile(exe,out/"probe")
        result={"status":"MEASUREMENT_ONLY","commit":FIX,"tree":FIX_TREE,"harness":sha(PROBE),"exe":sha(exe),"modes":{}}
        runtime=None
        for mode,phases in MODES.items():
            d=out/mode;d.mkdir()
            before=sha(out/"fixture.s4p");runlog([exe,out/"fixture.s4p",d,mode],env,d/"execution.log",1800)
            ident=json.loads((d/"identity.json").read_text());c=json.loads((d/"cleanup.json").read_text())
            if ident["qpa"]!="cocoa" or ident["qt_version"]!="6.8.5" or pathlib.Path(ident["session"]).exists():raise ValueError("Native/cleanup")
            if c["cycles"]!=22 or c["mode"]!=mode or not c["session_removed"] or c["source_sha256"]!=before or before!=sha(out/"fixture.s4p") or c["project_sha256"]!=sha(d/"fixture.siproject"):raise ValueError("Input/cleanup")
            hashes={pathlib.Path(p).resolve().relative_to(sdk).as_posix():sha(pathlib.Path(p).resolve()) for p in ident["modules"]}
            if runtime is not None and hashes!=runtime:raise ValueError("Runtime drift")
            runtime=hashes
            rows=[json.loads(x) for x in (d/"raw.jsonl").read_text().splitlines()]
            if [(x["cycle"],x["phase"]) for x in rows]!=[(0,"initial")]+[(i,p) for i in range(1,23) for p in (*phases,"reset0","reset1","reset2")]+[(23,"shutdown")]:raise ValueError("Sample coverage")
            for x in rows:
                if x["pid"]!=ident["pid"] or x["warmup"]!=(1<=x["cycle"]<=2) or any(type(x[k]) not in (int,float) or not 0<=x[k]<2**53 for k in KEYS):raise ValueError("Sample identity")
                if x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers")):raise ValueError("Retained workspace state")
            result["modes"][mode]={"pid":ident["pid"],"rows":len(rows),"elapsed_ms":rows[-1]["elapsed_ms"],"metrics":{}}
            for k in KEYS:
                a=[statistics.median(x[k] for x in rows if x["cycle"]==i and x["phase"].startswith("reset")) for i in range(3,23)]
                result["modes"][mode]["metrics"][k]=dict(medians=a,delta=a[-1]-a[0],slope=sum((i-9.5)*y for i,y in enumerate(a))/665)
        result["runtime"]=runtime
        dump(out/"summary.json",result)
        dump(out/"manifest.json",{p.relative_to(out).as_posix():sha(p) for p in out.rglob("*") if p.is_file() and p.name!="manifest.json"})
    finally:git("worktree","remove","--force",str(src))
if __name__=="__main__":
    if len(sys.argv)!=3:raise SystemExit("SDK OUTPUT")
    main(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]))
