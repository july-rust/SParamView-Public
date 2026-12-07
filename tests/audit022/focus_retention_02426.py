"""024_26: bounded activation-policy comparison; not a leak or ownership verdict."""
from allocation_ownership_02422 import *
import allocation_ownership_02422 as old
import allocation_attribution_02420 as aggregate
import csv
BASE="0a92fb92911718dc75bc7aa2c6edb1aaad8868ae"
BRANCH="qualification/02426-native-focus-retention"
FILES={"tests/audit022/focus_retention_02426.py",".github/workflows/qualification-02426-focus-retention.yml"}
POINTS=(0,8,18,19)
PRODUCT="src/gui/analysis/analysis_windows.cpp"
TEST="tests/workspace_tests.cpp"
SCOPE={PRODUCT,TEST}
CAP=6
TARGET=("QCocoaInputContext","NSTextInputContext","TextInputUIMac","ViewBridge","_CFXNotificationRegisterObserver")
def replace(s,a,b,n=1):
    if s.count(a)!=n:raise ValueError("Anchor drift: "+a)
    return s.replace(a,b)

def patch_product(s):
    s=replace(s,'    windows_[index]->show();\n    windows_[index]->raise();\n    windows_[index]->activateWindow();','''    windows_[index]->show();
    if (qgetenv("SPV26_SUPPRESS") != "1") {
      windows_[index]->raise();
      windows_[index]->activateWindow();
    }''')
    return replace(s,'  window->show();\n  window->raise();\n  window->activateWindow();','''  window->setProperty("spv26Target", true);
  if (qgetenv("SPV26_SUPPRESS") == "1")
    window->setAttribute(Qt::WA_ShowWithoutActivating, true);
  window->show();
  if (qgetenv("SPV26_SUPPRESS") != "1") {
    window->raise();
    window->activateWindow();
  }''')

FOCUS_CPP=r'''
#include <dlfcn.h>
#include <QWindow>
static int targetFocusIn26=0,targetActivate26=0;
struct FocusWatch26:QObject {
 bool eventFilter(QObject *o,QEvent *e) override {
  if(e->type()==QEvent::FocusIn||e->type()==QEvent::WindowActivate){
   auto *v=qobject_cast<QWidget*>(o);
   if(v&&v->window()->property("spv26Target").toBool()){
    if(e->type()==QEvent::FocusIn)++targetFocusIn26;
    else ++targetActivate26;
   }
  }
  return false;
 }
};
// Public AppKit selectors; resolve runtime symbols without hooking or creating input contexts.
static QJsonObject focus26(si::gui::AnalysisWindow *t){
 auto *fw=QApplication::focusWidget();
 auto *fo=QGuiApplication::focusObject();
 auto *qw=QGuiApplication::focusWindow();
 bool known=false,key=false,keyPresent=false;
 if(t&&t->isVisible()){
  using Get=void*(*)(const char*);
  using Send=void*(*)(void*,void*);
  auto cls=reinterpret_cast<Get>(dlsym(RTLD_DEFAULT,"objc_getClass"));
  auto sel=reinterpret_cast<Get>(dlsym(RTLD_DEFAULT,"sel_registerName"));
  auto send=reinterpret_cast<Send>(dlsym(RTLD_DEFAULT,"objc_msgSend"));
  if(cls&&sel&&send){
   auto *app=send(cls("NSApplication"),sel("sharedApplication"));
   auto *kw=app?send(app,sel("keyWindow")):nullptr;
   auto *view=reinterpret_cast<void*>(uintptr_t(t->effectiveWinId()));
   auto *nw=view?send(view,sel("window")):nullptr;
   known=nw!=nullptr&&app!=nullptr;keyPresent=kw!=nullptr;key=known&&kw==nw;
  }
 }
 return {{"target_visible",t&&t->isVisible()},{"active_target",t&&QApplication::activeWindow()==t},
 {"focus_window_target",t&&qw&&qw==t->windowHandle()},
 {"focus_widget_target",t&&fw&&fw->window()==t},
 {"focus_object_target",t&&qobject_cast<QWidget*>(fo)&&qobject_cast<QWidget*>(fo)->window()==t},
 {"focus_object_class",fo?QString::fromLatin1(fo->metaObject()->className()):QString()},
 {"native_known",known},{"native_key_present",keyPresent},{"native_key_target",key},
 {"focus_in_total",targetFocusIn26},{"activation_total",targetActivate26},
 {"ild_status",t?int(t->status()):-1}};
}
'''
def harness(out):
    p=old.harness(out);s=p.read_text()
    s=replace(s,"cycle==8||cycle==28","cycle==8||cycle==18",2)
    s=replace(s,"if(i==28)","if(i==18)")
    s=replace(s,'sample(raw,29,"shutdown",nullptr)','sample(raw,19,"shutdown",nullptr)')
    s=replace(s,'{"cycles",28}','{"cycles",18}')
    s=replace(s,'if((phase=="reset2"&&(cycle==8||cycle==18))||phase=="shutdown"){','if(phase=="initial"||(phase=="reset2"&&(cycle==8||cycle==18))||phase=="shutdown"){')
    s=replace(s,"struct WorkspaceProbe{",FOCUS_CPP+"\nstruct WorkspaceProbe{")
    s=replace(s,'auto b=QJsonDocument(j).toJson(QJsonDocument::Compact)+"\\n";','j["focus26"]=focus26(w?w->analysisWindows->existingWindow(si::gui::Feature::Ild):nullptr);\n  auto b=QJsonDocument(j).toJson(QJsonDocument::Compact)+"\\n";')
    s=replace(s,'check(argc==4,"source, output and mode required");','FocusWatch26 focusWatch;app.installEventFilter(&focusWatch);\n check(argc==4,"source, output and mode required");')
    p.write_text(s);return p

def preflight(out):
    import tempfile
    if git("rev-parse","HEAD")!=os.environ["GITHUB_SHA"] or os.environ["GITHUB_REF_NAME"]!=BRANCH or git("rev-parse","HEAD^")!=BASE:raise ValueError("Branch identity")
    if set(git("diff","--name-only",BASE,"HEAD").splitlines())!=FILES:raise ValueError("Diagnostic file scope")
    with tempfile.TemporaryDirectory() as d:
        p=harness(pathlib.Path(d))
        a=git("show",BASE+":"+PRODUCT);b=patch_product(a)
        if a==b:raise ValueError("Empty diagnostic patch")
        dump(out/"preflight26.json",dict(points=POINTS,cycles=18,candidate=FIX,tree=TREE,changed=sorted(FILES),harness=sha(p),scope=sorted(SCOPE)))
def matches(stack):
    return all(token.lower() in stack.lower() for token in TARGET)
def history(pid,a,cycle,d):
    h=d/"history";h.mkdir(exist_ok=True)
    stem=h/f"{cycle}-{a:x}"
    try:
        p=subprocess.run(["malloc_history",str(pid),f"0x{a:x}"],capture_output=True,timeout=12)
        stem.with_suffix(".stdout.txt").write_bytes(p.stdout);stem.with_suffix(".stderr.txt").write_bytes(p.stderr)
        if p.returncode:raise ValueError("history return "+str(p.returncode))
        return {"status":"CAPTURED","events":gen.parse_event_blocks(p.stdout.decode("utf-8","replace"),a)}
    except (ValueError,RuntimeError,subprocess.TimeoutExpired) as e:
        return {"status":"NOT_VERIFIED","reason":str(e)}
def capture_checkpoint(pid,d,cycle):
    raw=read_ranges(d/f"checkpoint-{cycle}.ranges");r=unique(raw)
    exact=sorted(a for a,v in r.items() if v[1]==13312)
    ambiguous=[a for z,a in raw if raw[z,a]==13312 and a not in r]
    state=d/"selection.json";picks=json.loads(state.read_text()) if state.exists() else []
    for a in exact:
        if a not in picks and len(picks)<CAP:picks.append(a)
    dump(state,picks)
    results={}
    for a in picks:
        results[str(a)]=history(pid,a,cycle,d)|{"live":r.get(a)}
    aggregate_result={"status":"NOT_VERIFIED"}
    path=d/f"allBySize-{cycle}.txt"
    try:
        aggregate.capture(pid,path)
        groups=aggregate.parse(path)
        target={k:list(v) for k,v in groups.items() if matches(k)}
        aggregate_result={"status":"CAPTURED","groups":target,"count":sum(v[0] for v in target.values()),"bytes":sum(v[1] for v in target.values()),"total_groups":len(groups)}
    except (ValueError,RuntimeError,subprocess.SubprocessError) as e:
        aggregate_result["reason"]=str(e)
    dump(d/f"events-{cycle}.json",dict(exact=exact,ambiguous=ambiguous,omitted=sorted(set(exact)-set(picks)),histories=results,aggregate=aggregate_result,range_count=len(raw),range_bytes=sum(raw.values())))
def reconcile(out):
    result={};register=[]
    for mode in ("normal","suppressed"):
        d=out/mode
        rows=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,19) for p in PHASES]+[(19,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in rows]!=expected or len({x["pid"] for x in rows})!=1:raise ValueError("Phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers"))) for x in rows):raise ValueError("Raw state")
        advanced=[x for x in rows if x["phase"]=="advanced"]
        f=[x["focus26"] for x in advanced]
        if len(f)!=18:raise ValueError("Advanced phases")
        def target_focus(x):
            return any(x[k] for k in ("active_target","focus_window_target","focus_widget_target","focus_object_target","native_key_target"))
        if mode=="normal":
            focus_ok=all(x["target_visible"] and x["native_known"] and x["native_key_present"] and x["native_key_target"] and x["active_target"] for x in f) and rows[-1]["focus26"]["activation_total"]>0
        else:
            focus_ok=all(x["target_visible"] and x["native_known"] and x["native_key_present"] and not target_focus(x) for x in f) and all(x["focus26"]["focus_in_total"]==0 and x["focus26"]["activation_total"]==0 for x in rows)
        captures=[json.loads((d/f"events-{i}.json").read_text()) for i in POINTS]
        picks=json.loads((d/"selection.json").read_text())
        for a in picks:
            h=[c["histories"].get(str(a)) for c in captures]
            live=[bool(x and x["live"]) for x in h]
            path=[]
            for x in h:
                sq=old.seq(x)
                if x and x["live"] and old.valid_seq(sq) and sq[-1][0]=="ALLOC":
                    block=x["events"][-1]["block"]
                    path.append("TARGET" if matches(block) else "OTHER_OR_NOT_VERIFIED")
                else:path.append("NOT_VERIFIED")
            tr=[old.transition(h[i],h[i+1],live[i],live[i+1]) for i in range(3)]
            for i,v in enumerate(tr):
                if v=="SAME_GENERATION" and h[i]["live"]!=h[i+1]["live"]:tr[i]="NOT_VERIFIED"
            register.append(dict(mode=mode,address=hex(a),live=live,path=path,transition=tr,range_sizes=[x["live"][1] if x and x["live"] else 0 for x in h]))
        result[mode]=dict(pid=rows[0]["pid"],focus_separation=focus_ok,phase_rows=len(rows),advanced_status=[x["ild_status"] for x in f],basic_results=[x["results"] for x in rows if x["phase"]=="basic"],focus_rows=f,checkpoints=captures)
    a,b=result["normal"],result["suppressed"]
    equivalent=a["advanced_status"]==b["advanced_status"] and a["basic_results"]==b["basic_results"]
    # Evidence-level finding, not an acceptance threshold. Require exact retained generation
    # in normal and complete exact-size candidate coverage in both groups for a negative contrast.
    normal_retained=any(x["mode"]=="normal" and x["path"][2:]==["TARGET","TARGET"] and x["transition"][2]=="SAME_GENERATION" for x in register)
    suppressed_retained=any(x["mode"]=="suppressed" and x["path"][2:]==["TARGET","TARGET"] and x["transition"][2]=="SAME_GENERATION" for x in register)
    def complete(c):
        return not c["omitted"] and not c["ambiguous"] and all(c["histories"].get(str(x),{}).get("status")=="CAPTURED" and old.valid_seq(old.seq(c["histories"][str(x)])) and old.seq(c["histories"][str(x)])[-1][0]=="ALLOC" for x in c["exact"])
    contrast="NOT_VERIFIED"
    if equivalent and a["focus_separation"] and b["focus_separation"] and normal_retained:
        if suppressed_retained:contrast="TARGET_RETENTION_PRESENT_IN_BOTH_GROUPS_NO_ABSENCE_CONTRAST"
        elif all(complete(c) and c["aggregate"]["status"]=="CAPTURED" for r in (a,b) for c in r["checkpoints"]):
            ac=a["checkpoints"];bc=b["checkpoints"]
            if ac[2]["aggregate"]["count"]>bc[2]["aggregate"]["count"] and ac[3]["aggregate"]["count"]>bc[3]["aggregate"]["count"] and ac[2]["aggregate"]["count"]>ac[0]["aggregate"]["count"]:
                contrast="H1_SUPPORTED_SCOPED_ACTIVATION_POLICY_CONTRAST"
    dump(out/"focus-allocation-register.json",register)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",workload_equivalent=equivalent,contrast=contrast,normal_retained=normal_retained,suppressed_retained=suppressed_retained,modes=result,limitations=["One process per condition, normal then suppressed; order effects not excluded","Combined show-without-activating/raise/activate intervention; cannot isolate individual calls or Text Input Context specifically","Exact 13312 B candidate selection capped; aggregate stack matching may omit symbol variants; no census or proof of absence","Focus samples and QWidget events, not exhaustive native event trace","Nonatomic snapshots and instrumentation; no retaining owner/leak/cache claim"]))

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
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem26";work.mkdir();src=work/"src";build=work/"build"
    generated=harness(out)
    git("worktree","add","--detach",str(src),FIX)
    try:
        shutil.copyfile(generated,src/TEST)
        product=src/PRODUCT;product.write_text(patch_product(product.read_text()))
        dump(out/"patched-source.json",{p:sha(src/p) for p in sorted(SCOPE)})
        (out/"diagnostic.patch").write_text(git("-C",str(src),"diff","--",PRODUCT,TEST)+"\n")
        if set(git("-C",str(src),"diff","--name-only").splitlines())!=SCOPE:raise ValueError("Diagnostic scope")
        runlog(["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=RelWithDebInfo","-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),"-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0"],env,out/"configure.log",300)
        runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,out/"build.log",900)
        exe=build/"si_workspace_tests";machine(exe,"macos-arm64");shutil.copyfile(exe,out/"probe")
        runlog(["dsymutil",exe,"-o",out/"probe.dSYM"],env,out/"dsym.log",180)
        a=gen.run_capture(["dwarfdump","--uuid",exe]);b=gen.run_capture(["dwarfdump","--uuid",out/"probe.dSYM"])
        if a.split()[1]!=b.split()[1]:raise ValueError("Executable/dSYM UUID mismatch")
        dump(out/"uuid.json",dict(executable=a,dsym=b))
        runtime=None;pids=set()
        for mode in ("normal","suppressed"):
            d=out/mode;d.mkdir();before=sha(out/"fixture.s4p")
            
            with (d/"execution.log").open("wb") as f:
                p=subprocess.Popen(list(map(str,[exe,out/"fixture.s4p",d,"event"])),env=env_logged(env)|{"SPV26_SUPPRESS":"1" if mode=="suppressed" else "0"},stdout=f,stderr=subprocess.STDOUT)
                try:
                    for cycle in POINTS:
                        ready=d/f"checkpoint-{cycle}.ready"
                        # 20 measured cycles each contain a 15-second settle plus phase overhead.
                        # Keep the original workflow/job caps and distinguish timeout from process exit.
                        budget={0:120,8:300,18:420,19:120}[cycle]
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
            if before!=sha(out/"fixture.s4p") or c["source_sha256"]!=before or c["project_sha256"]!=sha(d/"fixture.siproject") or c["cycles"]!=18 or c["mode"]!="event" or not c["session_removed"] or pathlib.Path(ident["session"]).exists():raise ValueError("Cleanup/input integrity")
            dump(d/"post.json",dict(commit=FIX,tree=TREE,harness=sha(generated),exe=sha(exe),runtime=current,session_absent=True))
        if set(git("-C",str(src),"diff","--name-only").splitlines())!=SCOPE or {p:sha(src/p) for p in sorted(SCOPE)}!=json.loads((out/"patched-source.json").read_text()):raise ValueError("Source scope changed")
        reconcile(out)
    finally:git("worktree","remove","--force",str(src))

if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="preflight":
        out.mkdir(parents=True,exist_ok=True);preflight(out)
    elif cmd=="control":
        aggregate.control(out)
        gen.EXPECTED_BRANCH=BRANCH;gen.EXPECTED_PARENT=BASE;gen.EXPECTED_FILES=FILES
        gen.control(out/"generation-control")
    elif cmd=="run":
        gen.preflight(out/"native-tools")
        if json.loads((out/"generation-control/validation.json").read_text())["status"]!="CONTROL_QUALIFIED":raise ValueError("Generation control gate")
        native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("preflight|control|run SDK OUTPUT|manifest OUTPUT")
