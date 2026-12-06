#!/usr/bin/env python3
"""Isolated 024_18 native Cocoa cursor profiling; never modifies the candidate tree."""
import csv,hashlib,json,os,platform,re,shutil,statistics,subprocess,sys,time,traceback
from pathlib import Path
CANDIDATE="1364d7e8e7db573b3b737dd6ab4b070078b72ff5"
TREE="e5e171e68a2e8993494d6671780286ba6cf92b5d"
BASELINE="7c67adf4dd8e124ae27b109a91ba4338c111be7f"
NAV_BLOB="6dde8a96edebbf17847d33a4059317578e70ffef"
TEST_BLOB="bc5dc0b8be44a09f94f78ff069b395be9d106542"
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/"evidence"/"024_18"
IMPORT_ROOT=None

def sha(p):
    h=hashlib.sha256()
    with Path(p).open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()

def trace_digest(p):
    p=Path(p)
    if p.is_file():return sha(p)
    if not p.is_dir():raise ValueError("Trace missing")
    rows=[{"path":f.relative_to(p).as_posix(),"sha256":sha(f),"bytes":f.stat().st_size}
          for f in sorted(p.rglob("*")) if f.is_file() and not f.is_symlink()]
    if not rows:raise ValueError("Trace empty")
    raw=json.dumps(rows,sort_keys=True,separators=(",",":")).encode()
    (p.parent/(p.name+".manifest.json")).write_bytes(raw)
    return hashlib.sha256(raw).hexdigest()

def run(args,cwd=None,env=None,log=None,timeout=3600):
    args=[str(x) for x in args]
    if log:
        p=Path(log);p.parent.mkdir(parents=True,exist_ok=True)
        with p.open("wb") as f:r=subprocess.run(args,cwd=cwd,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
        if r.returncode:raise RuntimeError("Command failed: "+str(args)+"; log "+str(p))
        return b""
    r=subprocess.run(args,cwd=cwd,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
    if r.returncode:raise RuntimeError("Command failed: "+str(args)+"\n"+r.stdout.decode(errors="replace")[-8000:])
    return r.stdout

def git(*args):return run(["git",*args],cwd=ROOT).decode().strip()

def replace_once(path,old,new):
    p=Path(path);s=p.read_text()
    if s.count(old)!=1:raise ValueError("Patch anchor not unique in "+str(path))
    p.write_text(s.replace(old,new))

def patch_tree(root):
    replace_once(root/"CMakeLists.txt","  install(TARGETS si_navigation_tests RUNTIME DESTINATION tests)\n",
"""  install(TARGETS si_navigation_tests RUNTIME DESTINATION tests)
  add_executable(si_navigation_profile_tests tests/navigation_tests.cpp src/window.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp)
  target_link_libraries(si_navigation_profile_tests PRIVATE si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  target_compile_definitions(si_navigation_profile_tests PRIVATE SI_NEW_NAVIGATION SI_02418_PROFILE)
""")
    code=r'''
#ifdef SI_02418_PROFILE
#include <QElapsedTimer>
#include <QJsonObject>
#include <vector>
namespace {
struct NativeProfileState { QElapsedTimer clock; bool collecting=false; qint64 last=0; std::vector<qint64> mouse,paint,latency; NativeProfileState(){clock.start();} };
NativeProfileState &nativeProfileState(){static NativeProfileState s;return s;}
class NativeProfileScope { std::vector<qint64>*v; QElapsedTimer t; public:
 explicit NativeProfileScope(std::vector<qint64>*p):v(p){if(v)t.start();}
 ~NativeProfileScope(){if(v)v->push_back(t.nsecsElapsed());}
};
QJsonObject profileStats(const std::vector<qint64>&in){auto v=in;std::sort(v.begin(),v.end());QJsonObject o{{"count",int(v.size())}};
 QJsonArray samples;for(auto ns:in)samples.append(double(ns));o["raw_ns"]=samples;
 if(v.empty())return o;size_t n=v.size(),p=std::min(n-1,size_t(std::ceil(.95*double(n)))-1);
 o["median_ms"]=(double(v[(n-1)/2])+double(v[n/2]))/2e6;o["p95_ms"]=double(v[p])/1e6;o["max_ms"]=double(v.back())/1e6;return o;}
}
namespace sparamview::native_profile {
void reset(){auto&p=nativeProfileState();p.collecting=true;p.last=0;p.mouse.clear();p.paint.clear();p.latency.clear();p.clock.restart();}
void stop(){auto&p=nativeProfileState();p.collecting=false;p.last=0;}
QJsonObject snapshot(){const auto&p=nativeProfileState();return {{"mouse_move_events",int(p.mouse.size())},{"paint_events",int(p.paint.size())},
 {"mouse_handler",profileStats(p.mouse)},{"paint_handler",profileStats(p.paint)},{"mouse_to_paint",profileStats(p.latency)}};}
}
#endif
'''
    nav=root/"src/navigation.cpp"
    replace_once(nav,"#include <cmath>\n","#include <cmath>\n"+code)
    replace_once(nav,"void PlotWidget::mouseMoveEvent(QMouseEvent *e) {\n",
"""void PlotWidget::mouseMoveEvent(QMouseEvent *e) {
#ifdef SI_02418_PROFILE
 static const bool active=qEnvironmentVariableIsSet("SPARAMVIEW_02418_NATIVE_PROFILE");
 auto&profile02418=nativeProfileState();const bool measure02418=active&&profile02418.collecting&&graphArea(rect(),snapshot).contains(e->position());NativeProfileScope scope02418(measure02418?&profile02418.mouse:nullptr);if(measure02418)profile02418.last=profile02418.clock.nsecsElapsed();
#endif
""")
    replace_once(nav,"void PlotWidget::paintEvent(QPaintEvent *) {\n",
"""void PlotWidget::paintEvent(QPaintEvent *) {
#ifdef SI_02418_PROFILE
 static const bool active=qEnvironmentVariableIsSet("SPARAMVIEW_02418_NATIVE_PROFILE");
 auto&profile02418=nativeProfileState();const bool measure02418=active&&profile02418.collecting;NativeProfileScope scope02418(measure02418?&profile02418.paint:nullptr);
 if(measure02418&&profile02418.last>0){profile02418.latency.push_back(profile02418.clock.nsecsElapsed()-profile02418.last);profile02418.last=0;}
#endif
""")
    test=root/"tests/navigation_tests.cpp"
    replace_once(test,'#include "../src/ui_language.hpp"\n',
      '#include "../src/ui_language.hpp"\n#ifdef SI_02418_PROFILE\n#include <QScreen>\nnamespace sparamview::native_profile { void reset(); void stop(); QJsonObject snapshot(); }\n__attribute__((noinline)) static void nativeCursorPhase02418(const QString &folder){\n QElapsedTimer wait;wait.start();\n while(!QFile::exists(folder+"/native-stop")){QCoreApplication::processEvents(QEventLoop::AllEvents,20);QThread::msleep(1);if(wait.elapsed()>60000)throw si::Error("Native CGEvent timeout");}\n QCoreApplication::processEvents(QEventLoop::AllEvents,250);\n}\n#endif\n')
    branch=r'''
#ifdef SI_02418_PROFILE
  if(qEnvironmentVariableIsSet("SPARAMVIEW_02418_NATIVE_PROFILE")){
    windowUnderTest.setWorkspaceMode(1);windowUnderTest.tabs->setCurrentIndex(0);
    windowUnderTest.plot->setFixedSize(958,383);
    windowUnderTest.show();windowUnderTest.raise();windowUnderTest.activateWindow();
    windowUnderTest.plot->setFocus(Qt::OtherFocusReason);
    QElapsedTimer layoutWait;layoutWait.start();
    while(layoutWait.elapsed()<1500){
      QCoreApplication::processEvents(QEventLoop::AllEvents,20);QThread::msleep(10);
    }
    auto area=graphArea(windowUnderTest.plot->rect(),windowUnderTest.plot->snapshot);
    QPoint global=windowUnderTest.plot->mapToGlobal(area.center().toPoint());
    auto screen=QGuiApplication::screenAt(global);
    bool inScreen=screen&&screen->geometry().contains(global+QPoint(-6,-4))&&screen->geometry().contains(global+QPoint(6,4));
    QJsonObject geometry{{"window_visible",windowUnderTest.isVisible()},{"plot_visible",windowUnderTest.plot->isVisible()},
      {"window_width",windowUnderTest.width()},{"window_height",windowUnderTest.height()},
      {"plot_width",windowUnderTest.plot->width()},{"plot_height",windowUnderTest.plot->height()},
      {"graph_width",area.width()},{"graph_height",area.height()},{"dpr",windowUnderTest.plot->devicePixelRatioF()},{"graph_center_global_x",global.x()},
      {"graph_center_global_y",global.y()},{"screen_contains_injection",inScreen},{"workspace_mode",windowUnderTest.workspaceMode}};
    QFile gf(folder+"/native-geometry.json");
    if(!gf.open(QIODevice::WriteOnly)||gf.write(QJsonDocument(geometry).toJson())<=0)throw si::Error("Geometry receipt write failed");
    gf.close();windowUnderTest.grab().save(folder+"/NativeTarget.png");
    if(!windowUnderTest.isVisible()||!windowUnderTest.plot->isVisible()||windowUnderTest.workspaceMode!=1||
      !inScreen||area.width()!=651||area.height()!=197||windowUnderTest.plot->size()!=QSize(958,383))throw si::Error("Native target geometry rejected; see native-geometry.json");
    windowUnderTest.plot->repaint();QCoreApplication::processEvents();
    // Paired incremental hook-overhead calibration: same instrumented binary,
    // same 100 direct Qt events and synchronous paints, alternate OFF/ON order.
    // This does not estimate full recorder overhead or physical HID latency.
    QJsonArray calibration;
    const auto warmRenders=windowUnderTest.plot->graphRenderCount();
    for(int pair=0;pair<5;++pair){
      for(int order=0;order<2;++order){
        bool on=(pair%2==0)?(order==1):(order==0);
        if(on)sparamview::native_profile::reset();else sparamview::native_profile::stop();
        QElapsedTimer outer;outer.start();
        for(int i=0;i<100;++i){
          QPointF pt=area.center()+QPointF((i%9)-4,((i/9)%9)-4);
          QMouseEvent ev(QEvent::MouseMove,pt,pt,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
          QApplication::sendEvent(windowUnderTest.plot,&ev);windowUnderTest.plot->repaint();
        }
        auto elapsed=outer.nsecsElapsed();
        auto measured=sparamview::native_profile::snapshot();
        if(on&&measured["mouse_move_events"].toInt()!=100)throw si::Error("Calibration event count mismatch");
        calibration.append(QJsonObject{{"pair",pair+1},{"enabled",on},{"moves",100},{"elapsed_ns",double(elapsed)}});
      }
    }
    sparamview::native_profile::stop();
    if(windowUnderTest.plot->graphRenderCount()!=warmRenders)throw si::Error("Calibration graph rebuilt");
    QFile cf(folder+"/hook-overhead.json");
    if(!cf.open(QIODevice::WriteOnly)||cf.write(QJsonDocument(calibration).toJson())<=0)throw si::Error("Calibration receipt failed");
    cf.close();QCoreApplication::processEvents();
    QJsonObject target{{"pid",double(QCoreApplication::applicationPid())},{"x",global.x()},{"y",global.y()},
      {"fixture_sha256",QString::fromStdString(si::sha256File(file))}};
    QFile tf(folder+"/native-target.json");
    if(!tf.open(QIODevice::WriteOnly)||tf.write(QJsonDocument(target).toJson())<=0)throw si::Error("Cannot write native target");
    tf.close();QElapsedTimer wait;wait.start();
    while(!QFile::exists(folder+"/native-arm")){
      QCoreApplication::processEvents(QEventLoop::AllEvents,20);QThread::msleep(2);
      if(QFile::exists(folder+"/native-stop")||wait.elapsed()>240000)throw si::Error("Recorder start/arm timeout");
    }
    windowUnderTest.plot->repaint();QCoreApplication::processEvents();
    const size_t rendersBeforeNativeInput=windowUnderTest.plot->graphRenderCount();
    sparamview::native_profile::reset();
    QFile armed(folder+"/native-armed");
    if(!armed.open(QIODevice::WriteOnly)||armed.write("armed")!=5)throw si::Error("Cannot acknowledge native arm");
    armed.close();nativeCursorPhase02418(folder);
    QJsonObject p=sparamview::native_profile::snapshot();
    p["graph_render_delta"]=int(windowUnderTest.plot->graphRenderCount()-rendersBeforeNativeInput);
    p["qt_platform"]=QGuiApplication::platformName();p["fixture_sha256"]=target["fixture_sha256"];
    result["native_event_profile"]=p;QFile pf(folder+"/native-profile.json");
    if(!pf.open(QIODevice::WriteOnly)||pf.write(QJsonDocument(p).toJson())<=0)throw si::Error("Cannot write profile");
    pf.close();windowUnderTest.dirty=false;return result;
  }
#endif
'''
    replace_once(test,"  windowUnderTest.plot->resetView();windowUnderTest.plot->repaint();\n#ifdef SI_NEW_NAVIGATION\n",
      "  windowUnderTest.plot->resetView();windowUnderTest.plot->repaint();\n"+branch+"#ifdef SI_NEW_NAVIGATION\n")
    old="""#ifdef SI_NEW_NAVIGATION
 if(r["disabled_during_zoom"].toBool()||!r["latest_range_retained"].toBool()||!r["y_range_retained"].toBool()||!r["selection_preserved"].toBool()||!r["selected_overlay_bounded"].toBool()||r["cursor_graph_renders"].toInt()!=0||!r["statistics_unchanged"].toBool()||!r["trackpad_fractional_zoom"].toBool()||!r["overlay_cap_order_preserved"].toBool()||!r["large_result_table_presentation_preserved"].toBool())return 1;
#endif
"""
    new="""#ifdef SI_NEW_NAVIGATION
#ifdef SI_02418_PROFILE
 if(qEnvironmentVariableIsSet("SPARAMVIEW_02418_NATIVE_PROFILE")){
  const auto p=r["native_event_profile"].toObject();
  if(r["qt_platform"].toString()!="cocoa"||p["mouse_move_events"].toInt()<100||p["paint_events"].toInt()<50||
     p["mouse_to_paint"].toObject()["count"].toInt()<50||p["graph_render_delta"].toInt()!=0)return 1;
  return 0;
 }
#endif
 if(r["disabled_during_zoom"].toBool()||!r["latest_range_retained"].toBool()||!r["y_range_retained"].toBool()||!r["selection_preserved"].toBool()||!r["selected_overlay_bounded"].toBool()||r["cursor_graph_renders"].toInt()!=0||!r["statistics_unchanged"].toBool()||!r["trackpad_fractional_zoom"].toBool()||!r["overlay_cap_order_preserved"].toBool()||!r["large_result_table_presentation_preserved"].toBool())return 1;
#endif
"""
    replace_once(test,old,new)
    run(["git","diff","--check"],cwd=root,log=OUT/("patch-check-"+root.name+".log"))
    changed=run(["git","diff","--name-only"],cwd=root).decode().splitlines()
    if set(changed)!={"CMakeLists.txt","src/navigation.cpp","tests/navigation_tests.cpp"}:raise ValueError("diagnostic patch scope mismatch")
    (OUT/("diagnostic-"+root.name+".patch")).write_bytes(run(["git","diff","--binary"],cwd=root))

SWIFT=r'''import AppKit
import CoreGraphics
import Foundation
func fail(_ s:String)->Never{fputs(s+"\n",stderr);exit(2)}
let a=CommandLine.arguments
if a.count == 2 && a[1] == "--preflight" {
 let allowed=CGPreflightPostEventAccess()
 print("CGPreflightPostEventAccess="+String(allowed))
 exit(allowed ? 0 : 2)
}
if a.count != 4{fail("usage: injector target.json receipt.json stop-file")}
if !CGPreflightPostEventAccess(){fail("CGEvent posting authorization unavailable; no permission bypass attempted")}
let t=try JSONSerialization.jsonObject(with:Data(contentsOf:URL(fileURLWithPath:a[1]))) as? [String:Any]
guard let t=t,let pn=t["pid"] as? NSNumber,let xn=t["x"] as? NSNumber,let yn=t["y"] as? NSNumber else{fail("bad target")}
let pid=pid_t(pn.intValue)
guard let app=NSRunningApplication(processIdentifier:pid) else{fail("app not found")}
_ = app.activate(options:[.activateAllWindows,.activateIgnoringOtherApps]);Thread.sleep(forTimeInterval:0.75)
let x=Double(xn.doubleValue),y=Double(yn.doubleValue),count=500,start=DispatchTime.now().uptimeNanoseconds
for i in 0..<count{
 let dx=Double((i%9)-4)*1.25,dy=Double(((i/9)%9)-4)*0.75
 guard let e=CGEvent(mouseEventSource:nil,mouseType:.mouseMoved,mouseCursorPosition:CGPoint(x:x+dx,y:y+dy),mouseButton:.left) else{fail("CGEvent creation failed")}
 e.post(tap:.cghidEventTap);Thread.sleep(forTimeInterval:0.0083)
}
Thread.sleep(forTimeInterval:0.5)
let end=DispatchTime.now().uptimeNanoseconds
let receipt:[String:Any]=["pid":Int(pid),"events_posted":count,"x":x,"y":y,
 "start_uptime_ns":String(start),"end_uptime_ns":String(end),"interval_seconds":0.0083,
 "mechanism":"CoreGraphics CGEvent mouseMoved posted at cghidEventTap"]
let d=try JSONSerialization.data(withJSONObject:receipt,options:[.prettyPrinted,.sortedKeys])
try d.write(to:URL(fileURLWithPath:a[2]));try Data("stop\n".utf8).write(to:URL(fileURLWithPath:a[3]))
print(String(data:d,encoding:.utf8) ?? "")
'''

class RecorderStarted:
    """Observe xctrace's documented Darwin notification, not terminal text."""
    def __init__(self, name):
        import ctypes
        self.c=ctypes
        self.lib=ctypes.CDLL("/usr/lib/libSystem.B.dylib")
        self.lib.notify_register_check.argtypes=[ctypes.c_char_p,ctypes.POINTER(ctypes.c_int)]
        self.lib.notify_register_check.restype=ctypes.c_uint32
        self.lib.notify_check.argtypes=[ctypes.c_int,ctypes.POINTER(ctypes.c_int)]
        self.lib.notify_check.restype=ctypes.c_uint32
        self.lib.notify_cancel.argtypes=[ctypes.c_int]
        self.lib.notify_cancel.restype=ctypes.c_uint32
        self.token=ctypes.c_int()
        if self.lib.notify_register_check(name.encode(),ctypes.byref(self.token))!=0:
            raise RuntimeError("Darwin notify_register_check failed")
        self.check()  # drain initial registration indication before launching recorder
    def check(self):
        flag=self.c.c_int()
        if self.lib.notify_check(self.token,self.c.byref(flag))!=0:
            raise RuntimeError("Darwin notify_check failed")
        return flag.value!=0
    def close(self):
        self.lib.notify_cancel(self.token)

def profile_run(exe,folder,env,injector,variant,trial):
    folder.mkdir(parents=True,exist_ok=False);trace=folder/"TimeProfiler.trace"
    e=dict(env,QT_QPA_PLATFORM="cocoa",SPARAMVIEW_02418_NATIVE_PROFILE="1")
    # Launch the diagnostic target directly so its environment, stderr and actual
    # exit status are observable; attach Instruments only after its readiness receipt.
    # No elevated privilege, permission change or TCC workaround is attempted.
    app=None;proc=None;notification=None
    with (folder/"target-process.log").open("wb") as app_log, (folder/"xctrace.log").open("wb") as log:
        try:
            app=subprocess.Popen([str(exe),str(folder)],cwd=folder,env=e,stdout=app_log,stderr=subprocess.STDOUT)
            target=folder/"native-target.json"
            end=time.monotonic()+80
            ready=None
            while time.monotonic()<end:
                if app.poll() is not None:raise RuntimeError("direct target exited before readiness; exit="+str(app.returncode))
                if target.exists():
                    try:ready=json.loads(target.read_text());break
                    except (json.JSONDecodeError,OSError):pass
                time.sleep(.1)
            if ready is None:raise RuntimeError("direct target readiness timeout")
            if int(ready["pid"])!=app.pid:raise RuntimeError("native target PID mismatch")
            import uuid
            name="com.sparamview.qualification.02418."+uuid.uuid4().hex
            notification=RecorderStarted(name)
            cmd=["xcrun","xctrace","record","--template","Time Profiler","--time-limit","30s",
                 "--output",trace,"--no-prompt","--notify-tracing-started",name,"--attach",str(app.pid)]
            started=time.monotonic_ns()
            proc=subprocess.Popen([str(x) for x in cmd],cwd=folder,env=e,stdout=log,stderr=subprocess.STDOUT)
            end=time.monotonic()+180
            confirmed=None
            while time.monotonic()<end:
                if proc.poll() is not None:raise RuntimeError("Instruments attach exited: "+str(proc.returncode))
                if app.poll() is not None:raise RuntimeError("direct target exited during attach: "+str(app.returncode))
                if notification.check():
                    confirmed=time.monotonic_ns();break
                time.sleep(.05)
            if confirmed is None:raise RuntimeError("Instruments Darwin start notification not received")
            receipt={"pid":app.pid,"notification":name,"record_launch_ns":str(started),"record_confirmed_ns":str(confirmed),
                     "startup_seconds":(confirmed-started)/1e9}
            (folder/"recorder-start.json").write_text(json.dumps(receipt,indent=2))
            (folder/"native-arm").write_text("arm\n")
            end=time.monotonic()+5
            while time.monotonic()<end and not (folder/"native-armed").exists():
                if app.poll() is not None or proc.poll() is not None:raise RuntimeError("target/recorder exited during arm")
                time.sleep(.05)
            if not (folder/"native-armed").exists():raise RuntimeError("native arm not acknowledged")
            if proc.poll() is not None:raise RuntimeError("recorder stopped before injection")
            receipt["injection_begin_ns"]=str(time.monotonic_ns())
            run([injector,target,folder/"injection.json",folder/"native-stop"],cwd=folder,env=e,
                log=folder/"injector.log",timeout=20)
            receipt["injection_end_ns"]=str(time.monotonic_ns())
            receipt["recorder_alive_after_injection"]=proc.poll() is None
            (folder/"recorder-start.json").write_text(json.dumps(receipt,indent=2))
            if not receipt["recorder_alive_after_injection"]:raise RuntimeError("recorder stopped during injection")
            app_code=app.wait(timeout=30)
            (folder/"target-exit.txt").write_text(str(app_code)+"\n")
            if app_code!=0:raise RuntimeError("direct native target exit "+str(app_code))
            if proc.wait(timeout=60)!=0:raise RuntimeError("xctrace record failed")
        finally:
            if notification is not None:notification.close()
            (folder/"native-stop").write_text("stop\n")
            for child in (app,proc):
                if child is not None and child.poll() is None:
                    child.terminate()
                    try:child.wait(timeout=10)
                    except subprocess.TimeoutExpired:child.kill();child.wait(timeout=10)
    p=json.loads((folder/"native-profile.json").read_text());bench=json.loads((folder/"benchmark.json").read_text())
    injected=json.loads((folder/"injection.json").read_text())
    if int(injected["pid"])!=int(ready["pid"]) or injected["events_posted"]!=500:raise RuntimeError("injection identity mismatch")
    if p.get("fixture_sha256")!=sha(folder/"input.s4p") or p.get("fixture_sha256")!="38ffbc3c39db72e8fc0830ddc092cece48666211e0b6bbd1699a5425a511c574":raise RuntimeError("native fixture digest mismatch")
    if bench.get("results")!=320 or bench.get("overlays")!=5:raise RuntimeError("native fixture result counts mismatch")
    if bench.get("qt_platform")!="cocoa" or p.get("mouse_move_events",0)<100 or p.get("paint_events",0)<50 or p.get("mouse_to_paint",{}).get("count",0)<50 or p.get("graph_render_delta")!=0:
        raise RuntimeError("CGEvent did not produce sufficient native Cocoa plot events")
    x={"time_profile":False,"rows":0,"hits":{},"error":""}
    try:
        toc=run(["xcrun","xctrace","export","--input",trace,"--toc"],cwd=folder)
        (folder/"trace-toc.xml").write_bytes(toc)
        dsym=Path(str(exe)+".dSYM");sym=folder/"symbolicated.trace"
        try:run(["xcrun","xctrace","symbolicate","--input",trace,"--output",sym,"--dsym",dsym],cwd=folder,log=folder/"symbolicate.log",timeout=180);src=sym if sym.exists() else trace
        except Exception as err:x["error"]="symbolicate "+str(err);src=trace
        if b"time-profile" not in toc:raise RuntimeError("Time Profiler table absent")
        xml=folder/"time-profile.xml"
        run(["xcrun","xctrace","export","--input",src,"--xpath",'/trace-toc/run[@number="1"]/data/table[@schema="time-profile"]',"--output",xml],
            cwd=folder,log=folder/"time-profile-export.log",timeout=180)
        txt=xml.read_text(errors="replace");x["time_profile"]=True;x["rows"]=len(re.findall(r"<row(?:\s|>)",txt))
        x["phase"]=resolve_application_frames(xml,exe,folder,int(ready["pid"]))
        x["hits"]={"PlotWidget::mouseMoveEvent":x["phase"]["inclusive_weight_ns"]["mouse_handler"],"PlotWidget::paintEvent":x["phase"]["inclusive_weight_ns"]["paint_handler"]}
    except Exception as err:x["error"]=(x["error"]+" "+str(err)).strip()
    (folder/"xctrace-status.json").write_text(json.dumps(x,indent=2))
    return {"variant":variant,"trial":trial,"profile":p,"xctrace":x,"folder":str(folder),"trace_sha256":trace_digest(trace) if trace.exists() else None}

def resolve_application_frames(xml,exe,folder,pid):
    """UUID-checked, ASLR-aware address map and phase-restricted weighted stacks."""
    import xml.etree.ElementTree as ET
    root=ET.parse(xml).getroot()
    ids={e.attrib["id"]:e for e in root.iter() if "id" in e.attrib}
    def resolve(e):
        return ids[e.attrib["ref"]] if e is not None and "ref" in e.attrib else e
    uuid=run(["dwarfdump","--uuid",exe]).decode().split()[1].upper()
    dwarf=Path(str(exe)+".dSYM")/"Contents/Resources/DWARF"/exe.name
    if run(["dwarfdump","--uuid",dwarf]).decode().split()[1].upper()!=uuid:raise ValueError("dSYM identity")
    frames={};app_addresses={}
    for f in root.iter("frame"):
        f=resolve(f)
        binary=resolve(f.find("binary"))
        if binary is None:continue
        name=binary.get("name","");addr=f.get("addr","");load=binary.get("load-addr","")
        if name==exe.name:
            if binary.get("UUID","").upper()!=uuid or not addr or not load:raise ValueError("Trace app UUID or address mismatch")
            app_addresses.setdefault(load,set()).add(addr)
    if not app_addresses:raise ValueError("No application addresses")
    for load,values in app_addresses.items():
        addrs=sorted(values,key=lambda a:int(a,16))
        for i in range(0,len(addrs),100):
            batch=addrs[i:i+100]
            lines=run(["xcrun","atos","-arch","arm64","-o",dwarf,"-l",load,*batch],cwd=folder,timeout=60).decode().splitlines()
            if len(lines)!=len(batch):raise ValueError("atos output count mismatch")
            for a,line in zip(batch,lines):frames[(load,a)]=line
    mapping=[{"uuid":uuid,"load_addr":l,"addr":a,"symbol":v} for (l,a),v in sorted(frames.items())]
    (folder/"application-address-map.json").write_text(json.dumps(mapping,indent=2))
    rules={"mouse_handler":("PlotWidget::mouseMoveEvent",),"paint_handler":("PlotWidget::paintEvent",),
           "lookup":("lower_bound",),"cursor_callback":("cursorChanged", "QLabel::setText"),
           "tooltip":("QWidget::setToolTip",),"qt_event":("QApplication::notify","QWidget::event","QCoreApplication::notifyInternal"),
           "cocoa_event":("QCocoaEventDispatcher","QCocoaWindow","QWindowSystemInterface","NSApplication"),
           "paint_backing":("QPainter","QWidgetRepaintManager","QBackingStore","QRasterPaintEngine"),
           "coreanimation":("CA::","CALayer","CATransaction")}
    weights={k:0 for k in rules};total=0;rows=0;phase_rows=0;app_rows=0;unresolved=0
    for row in root.iter("row"):
        t=resolve(row.find("thread"));p=resolve(row.find("process"))
        if t is None or p is None or "Main Thread" not in t.get("fmt",""):continue
        pp=resolve(p.find("pid"))
        if pp is None or int(pp.text)!=pid:continue
        rows+=1
        bt=resolve(row.find("backtrace"))
        if bt is None:continue
        names=[]
        for f0 in bt.iter("frame"):
            f=resolve(f0);b=resolve(f.find("binary"));n=f.get("name","")
            if b is not None and b.get("name")==exe.name:
                n=frames.get((b.get("load-addr",""),f.get("addr","")),n)
            names.append(n)
        if not any("nativeCursorPhase02418" in n for n in names):continue
        phase_rows+=1
        weight=resolve(row.find("weight"))
        if weight is None:raise ValueError("Missing sample weight")
        ns=int(weight.text);total+=ns
        for k,needles in rules.items():
            if any(term in n for term in needles for n in names):weights[k]+=ns
    data={"application_uuid":uuid,"addresses":len(mapping),"resolved_addresses":sum(not re.fullmatch(r"0x[0-9a-fA-F]+",m["symbol"].strip()) and bool(m["symbol"].strip()) for m in mapping),
          "main_thread_rows":rows,"cursor_phase_rows":phase_rows,"phase_weight_ns":total,"inclusive_weight_ns":weights}
    (folder/"cursor-phase-stack.json").write_text(json.dumps(data,indent=2))
    if phase_rows<=0 or weights["mouse_handler"]<=0 or weights["paint_handler"]<=0:raise ValueError("Missing cursor-phase product function samples")
    return data

def flatten(p):
    d={k:p.get(k) for k in ("mouse_move_events","paint_events","graph_render_delta")}
    for g in ("mouse_handler","paint_handler","mouse_to_paint"):
        for k,v in p.get(g,{}).items():
            if k!="raw_ns":d[g+"_"+k]=v
    return d

def main():
    global IMPORT_ROOT
    OUT.mkdir(parents=True,exist_ok=True);env=dict(os.environ);env["GITHUB_SHA"]=CANDIDATE
    smoke=ROOT/"evidence/024_18_smoke/smoke-result.json"
    receipt_smoke=json.loads(smoke.read_text())
    if receipt_smoke.get("status")!="PASS" or not receipt_smoke.get("notification_received") or receipt_smoke.get("sample_rows",0)<1 or not receipt_smoke.get("smoke_spin_symbol"):raise RuntimeError("Minimal recorder qualification not PASS")
    shutil.copy2(smoke,OUT/"smoke-gate-receipt.json")
    run(["git","merge-base","--is-ancestor",CANDIDATE,"HEAD"],cwd=ROOT)
    if set(git("diff","--name-only",CANDIDATE,"HEAD").splitlines())!={"tests/audit022/02418_native_cocoa_profile.py",".github/workflows/qualification-02418-cocoa-profile.yml","docs/qualification/024_18_Cocoa_Cursor_Profile_Qualification.md","docs/qualification/024_18_Cocoa_Cursor_Profile_Results.csv"}:raise ValueError("diagnostic branch scope mismatch")
    # checkout uses fetch-depth: 0 and persist-credentials: false; validate the fetched refs locally.
    if git("rev-parse","refs/remotes/origin/main")!=BASELINE:raise ValueError("checked-out main ref changed")
    if git("rev-parse","refs/remotes/origin/fix/022-audit-remediation")!=CANDIDATE:raise ValueError("checked-out candidate ref changed")
    for sha02418 in (BASELINE,CANDIDATE):run(["git","cat-file","-e",sha02418+"^{commit}"],cwd=ROOT)
    if git("rev-parse",CANDIDATE+"^{tree}")!=TREE:raise ValueError("candidate tree mismatch")
    work=Path(os.environ["RUNNER_TEMP"])/"02418-work"
    if work.exists():shutil.rmtree(work)
    work.mkdir();cand=work/"candidate";base=work/"baseline"
    run(["git","worktree","add","--detach",cand,CANDIDATE],cwd=ROOT);run(["git","worktree","add","--detach",base,BASELINE],cwd=ROOT)
    blobs=[]
    for p in ("src/navigation.cpp","src/plot.cpp","src/window.cpp","tests/navigation_tests.cpp"):
        b=git("rev-parse",BASELINE+":"+p);c=git("rev-parse",CANDIDATE+":"+p)
        blobs.append({"path":p,"baseline":b,"candidate":c,"identical":b==c})
    if not all(x["identical"] for x in blobs):raise ValueError("navigation hot-path source differs")
    if git("hash-object",str(cand/"src/navigation.cpp"))!=NAV_BLOB or git("hash-object",str(cand/"tests/navigation_tests.cpp"))!=TEST_BLOB:
        raise ValueError("pinned navigation source/test blob mismatch")
    (OUT/"source-path-review.diff").write_bytes(run(["git","diff","--unified=3",BASELINE,CANDIDATE,"--",
      "src/navigation.cpp","src/plot.cpp","src/window.cpp","tests/navigation_tests.cpp","src/app.hpp","src/window_ui.cpp","src/window_project.cpp"],cwd=ROOT))
    (OUT/"source-identity.json").write_text(json.dumps({"baseline":BASELINE,"candidate":CANDIDATE,"tree":TREE,"hot_path_blobs":blobs},indent=2))
    IMPORT_ROOT=cand
    swift=OUT/"injector.swift";swift.write_text(SWIFT);injector=OUT/"injector"
    run(["swiftc","-O",swift,"-o",injector],cwd=OUT,log=OUT/"swift-build.log",timeout=300)
    run([injector,"--preflight"],cwd=OUT,log=OUT/"cgpost-preflight.log",timeout=20)
    qt_src=Path(os.environ["RUNNER_TEMP"])/"qt-release-src";qt_out=OUT/"qt-security";qt_work=Path(os.environ["RUNNER_TEMP"])/"qt-release-build"
    run([sys.executable,cand/"tests/audit022/qt_685_patch_feasibility.py",qt_out,"--source-root",qt_src],
        cwd=cand,env=env,log=OUT/"qt-patches.log",timeout=900)
    run([sys.executable,cand/"tests/audit022/qt_685_native_build.py","macos-arm64",qt_src,qt_out,qt_work,cand,"--sdk-only"],
        cwd=cand,env=env,log=OUT/"qt-sdk-build.log",timeout=14400)
    receipt=json.loads((qt_out/"release-sdk-receipt.json").read_text())
    if receipt.get("status")!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt.get("qt_version")!="6.8.5":raise ValueError("Qt 6.8.5 SDK qualification failed")
    sdk=qt_work/"sdk";patch_tree(base);patch_tree(cand)
    builds={}
    for name,src in (("baseline",base),("candidate",cand)):
        bld=work/("build-"+name)
        run(["cmake","-S",src,"-B",bld,"-G","Ninja","-DCMAKE_BUILD_TYPE=Release",
          "-DCMAKE_CXX_FLAGS_RELEASE=-O3 -DNDEBUG -g","-DCMAKE_PREFIX_PATH="+str(sdk),
          "-DCMAKE_OSX_ARCHITECTURES=arm64","-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0",
          "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"],cwd=src,env=env,log=OUT/(name+"-configure.log"),timeout=600)
        run(["cmake","--build",bld,"--target","si_workspace_tests","si_navigation_tests","si_navigation_profile_tests","--parallel","3"],
          cwd=src,env=env,log=OUT/(name+"-build.log"),timeout=7200)
        exe=bld/"si_navigation_tests";pe=bld/"si_navigation_profile_tests"
        if not exe.exists() or not pe.exists() or not (bld/"fonts/NanumGothic-Regular.ttf").exists():raise ValueError("native binary/font missing")
        run(["dsymutil",pe,"-o",str(pe)+".dSYM"],cwd=bld,log=OUT/(name+"-dsymutil.log"),timeout=300)
        builds[name]={"exe":exe,"profile":pe}
    for name,b in builds.items():
        exe=b["profile"];dsym=Path(str(exe)+".dSYM")
        uu=run(["dwarfdump","--uuid",exe],cwd=exe.parent).decode()
        du=run(["dwarfdump","--uuid",dsym],cwd=exe.parent).decode()
        if uu.split()[1:3]!=du.split()[1:3]:raise ValueError("dSYM UUID mismatch")
        archive=OUT/"symbol-inputs"/name;archive.mkdir(parents=True)
        shutil.copy2(exe,archive/exe.name)
        shutil.copytree(dsym,archive/dsym.name,symlinks=True)
        dwarf=dsym/"Contents/Resources/DWARF"/exe.name
        (OUT/(name+"-binary-identity.json")).write_text(json.dumps({"exe_sha256":sha(b["exe"]),"profile_exe_sha256":sha(exe),"dwarf_sha256":sha(dwarf),"uuid":uu,"dsym_uuid":du,"font_sha256":sha(exe.parent/"fonts/NanumGothic-Regular.ttf")},indent=2))
    if sha(builds["baseline"]["exe"].parent/"fonts/NanumGothic-Regular.ttf")!=sha(builds["candidate"]["exe"].parent/"fonts/NanumGothic-Regular.ttf"):raise ValueError("Font identity mismatch")
    sys.path.insert(0,str(cand/"scripts"));sys.path.insert(0,str(cand/"tests/audit022"))
    from benchmark_native_navigation import validate
    env_b={k:v for k,v in env.items() if not k.startswith(("QT_","DYLD_","SPARAMVIEW_"))}
    env_b["QT_QPA_PLATFORM"]="cocoa";synthetic=[];ident=None
    # Ten successful synthetic runs from exact source pair already exist in run 47579546130.
    # This follow-up is native-only; do not rerun the unchanged synthetic workload.
    for trial in range(0):
        order=[("baseline",builds["baseline"]["exe"]),("candidate",builds["candidate"]["exe"])]
        if trial%2==0:order.reverse()
        for variant,exe in order:
            folder=OUT/"synthetic"/(variant+"-"+str(trial));folder.mkdir(parents=True,exist_ok=False)
            run([exe,folder],cwd=folder,env=env_b,log=folder/"process.log",timeout=240)
            data=json.loads((folder/"benchmark.json").read_text(encoding="utf-8-sig"));metrics=validate(data,"cocoa")
            now={"input_sha256":sha(folder/"input.s4p"),"results":data["results"],"overlays":data["overlays"],
              "cache_fixture_bytes":[x["source_bytes"] for x in data["independent_cache_inputs"]]}
            if ident is None:ident=now
            if now!=ident:raise ValueError("synthetic fixture identity mismatch")
            synthetic.append({"variant":variant,"trial":trial,"metrics":metrics})
    syn={}
    for m in sorted(set().union(*(x["metrics"].keys() for x in synthetic))):
        b=[x["metrics"][m] for x in synthetic if x["variant"]=="baseline"];c=[x["metrics"][m] for x in synthetic if x["variant"]=="candidate"]
        bm,cm=statistics.median(b),statistics.median(c);syn[m]={"baseline_median":bm,"candidate_median":cm,"ratio":cm/bm if bm else None}
    (OUT/"synthetic-summary.json").write_text(json.dumps({"status":"PREVIOUS_RUN_RECONCILED","run_id":47579546130,"artifact_id":15959060057,"artifact_sha256":"39b969416c382487ff8eb79a4b7c271d809273ac94fc0d2d3d25a0ef2eaa8162","note":"No repeated synthetic runs; exact source pair previously validated."},indent=2))
    profiles=[];errors=[]
    for trial in range(1,4):
        order=[("baseline",builds["baseline"]["profile"]),("candidate",builds["candidate"]["profile"])]
        if trial%2==0:order.reverse()
        for variant,exe in order:
            if errors:break
            folder=OUT/"native-profile"/(variant+"-"+str(trial))
            try:
                r=profile_run(exe,folder,env_b,injector,variant,trial)
                profiles.append(r)
                if not r["xctrace"].get("phase"):raise RuntimeError("Phase symbol evidence absent; inspect address map")
            except Exception as e:
                errors.append({"variant":variant,"trial":trial,"error":str(e)});folder.mkdir(parents=True,exist_ok=True)
                (folder/"failure.txt").write_text(traceback.format_exc())
    geometry=[];calibration=[]
    for r in profiles:
        folder=Path(r["folder"]);g=json.loads((folder/"native-geometry.json").read_text())
        geometry.append({k:g[k] for k in ("plot_width","plot_height","graph_width","graph_height","dpr")})
        c=json.loads((folder/"hook-overhead.json").read_text())
        if len(c)!=10:raise ValueError("Incomplete calibration")
        for i in range(1,6):
            pair=[x for x in c if x["pair"]==i]
            if len(pair)!=2 or {x["enabled"] for x in pair}!={False,True} or any(x["moves"]!=100 or x["elapsed_ns"]<=0 for x in pair):raise ValueError("Calibration pair invalid")
            off=next(x["elapsed_ns"] for x in pair if not x["enabled"]);on=next(x["elapsed_ns"] for x in pair if x["enabled"])
            calibration.append({"variant":r["variant"],"trial":r["trial"],"pair":i,"off_ns":off,"on_ns":on,"increment_per_move_ns":(on-off)/100})
    (OUT/"geometry-overhead-review.json").write_text(json.dumps({"geometry":geometry,"calibration":calibration},indent=2))
    native_ok=len(profiles)==6 and len(calibration)==30 and bool(geometry) and all(g==geometry[0] for g in geometry) and not errors and all(
      r["profile"].get("mouse_move_events",0)>=100 and r["profile"].get("paint_events",0)>=50 and
      r["profile"].get("mouse_to_paint",{}).get("count",0)>=50 and r["profile"].get("graph_render_delta")==0 and
      r["xctrace"].get("time_profile") and r["xctrace"].get("rows",0)>0 and r["xctrace"].get("phase",{}).get("cursor_phase_rows",0)>0 for r in profiles)
    symbols=bool(profiles) and all(r["xctrace"].get("hits",{}).get("PlotWidget::mouseMoveEvent",0)>0 and r["xctrace"].get("hits",{}).get("PlotWidget::paintEvent",0)>0 for r in profiles)
    persistent=False
    for m in ("mouse_handler_median_ms","paint_handler_median_ms","mouse_to_paint_median_ms"):
      flags=[]
      for t in range(1,4):
        b=[flatten(r["profile"]).get(m) for r in profiles if r["variant"]=="baseline" and r["trial"]==t]
        c=[flatten(r["profile"]).get(m) for r in profiles if r["variant"]=="candidate" and r["trial"]==t]
        if b and c and b[0] is not None and c[0] is not None:flags.append(c[0]>b[0])
      if len(flags)==3 and all(flags):persistent=True
    status="REVIEW_REQUIRED" if native_ok and symbols else "PARTIAL"
    conclusion=("Five paired synthetic trials and three paired native Cocoa CGEvent/Time Profiler trials completed. "
      "The navigation source and existing test harness are byte-identical between baseline and candidate. "
      "No consistent candidate-only native handler/paint regression was observed; the earlier short synthetic slowdown was not reproduced as a native Cocoa regression. "
      "The previous variation is consistent with shared-runner and short-sample measurement variability. No product-code change is justified."
      if False else
      "Independent review required: compare all paired results, event delivery, Time Profiler exports and trace scope. No automatic causal verdict or NQ-05 PASS. Incomplete or invalid measurements remain PARTIAL.")
    with (OUT/"024_18_Cocoa_Cursor_Profile_Results.csv").open("w",newline="",encoding="utf-8") as f:
      w=csv.writer(f);w.writerow(["mode","trial","variant","metric","value","unit"])
      for r in synthetic:
        for m,v in r["metrics"].items():w.writerow(["synthetic_qt_event",r["trial"],r["variant"],m,v,"ms"])
      for r in profiles:
        for m,v in flatten(r["profile"]).items():w.writerow(["native_cgevent_profile",r["trial"],r["variant"],m,v,"count" if m.endswith("events") or m.endswith("_count") or m=="graph_render_delta" else "ms"])
    report=["# 024_18 — Native Cocoa Cursor Event/Paint Profiling","","**NQ-05: "+status+"**","",
      "- Baseline: "+BASELINE,"- Candidate: "+CANDIDATE,"- Candidate tree: "+TREE,
      "- Runner: "+platform.machine()+" / "+platform.platform(),
      "- macOS: "+run(["sw_vers"],cwd=ROOT).decode().replace("\n","; "),
      "- Xcode: "+run(["xcodebuild","-version"],cwd=ROOT).decode().replace("\n","; "),
      "- Qt: 6.8.5 source-built SDK shared by both builds","- QPA: Cocoa","",
      "## Synthetic benchmark evidence","","Not repeated. Use independently reconciled run 47579546130 artifact 15959060057."]
    for m in ("cursor_30_moves_ms","cursor_move_and_paint_median_ms","cursor_move_and_paint_p95_ms","cursor_move_and_paint_max_ms","analysis_ms","process_wall_ms"):
      if m in syn:report.append("| %s | %.6f | %.6f | %.4f |"%(m,syn[m]["baseline_median"],syn[m]["candidate_median"],syn[m]["ratio"]))
    report += ["","## Native Cocoa event and Paint measurements","","| Variant | Trial | Mouse events | Paint events | Mouse-to-Paint median ms | Handler median ms | Paint median ms | Rebuilds |",
      "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for r in profiles:
      p=r["profile"];report.append("| %s | %d | %d | %d | %.6f | %.6f | %.6f | %d |"%(
        r["variant"],r["trial"],p.get("mouse_move_events",0),p.get("paint_events",0),
        p.get("mouse_to_paint",{}).get("median_ms",float("nan")),p.get("mouse_handler",{}).get("median_ms",float("nan")),
        p.get("paint_handler",{}).get("median_ms",float("nan")),p.get("graph_render_delta",-1)))
    report += ["","## Instruments evidence","","| Variant | Trial | Time Profiler rows | mouseMoveEvent hits | paintEvent hits |","|---|---:|---:|---:|---:|"]
    for r in profiles:
      h=r["xctrace"].get("hits",{});report.append("| %s | %d | %d | %d | %d |"%(r["variant"],r["trial"],r["xctrace"].get("rows",0),h.get("PlotWidget::mouseMoveEvent",0),h.get("PlotWidget::paintEvent",0)))
    report += ["","## Conclusion","",conclusion,"",
      "Existing synthetic Qt events and synchronous repaint are reported separately from actual CoreGraphics CGEvent mouseMoved input.",
      "No arbitrary SLA or private S36P data was used. No candidate source, PR #142, main, tag, package or release was modified.",
      "NQ-05 does not close NQ-03, NQ-04, NQ-06, NQ-08, DOC-01/02 or any other v1.4.5 release gate."]
    (OUT/"024_18_Cocoa_Cursor_Profile_Qualification.md").write_text("\n".join(report)+"\n")
    (OUT/"execution-summary.json").write_text(json.dumps({"status":status,"conclusion":conclusion,"synthetic_summary":syn,
      "native_profiles":[{"variant":r["variant"],"trial":r["trial"],"profile":r["profile"],"xctrace":r["xctrace"],"trace_sha256":r["trace_sha256"]} for r in profiles],
      "native_errors":errors,"synthetic_fixture_identity":ident,"qt_sdk_receipt":receipt,"hot_path_blobs":blobs},indent=2))
    print("024_18 NQ-05: "+status);print(conclusion)
    return 0

if __name__=="__main__":
  try:raise SystemExit(main())
  except Exception as e:
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/"execution-failure.json").write_text(json.dumps({"status":"BLOCKED","error":str(e),"traceback":traceback.format_exc()},indent=2))
    (OUT/"024_18_Cocoa_Cursor_Profile_Qualification.md").write_text("# 024_18 — Native Cocoa Cursor Profiling\n\n**BLOCKED**\n\n"+str(e)+"\n")
    raise
