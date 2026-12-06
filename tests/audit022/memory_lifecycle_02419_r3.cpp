// Isolated 024_19 diagnostic, replacing only the workspace TEST entrypoint.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#else
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <libproc.h>
#include <malloc/malloc.h>
#include <sys/resource.h>
#include <unistd.h>
#endif
#include "app.hpp"
#include <QPointer>
#include <QSet>
#include <QCryptographicHash>
#include <algorithm>
#include <exception>
#include <iostream>
static void check(bool b,const char *s){if(!b)throw si::Error(s);}
static void write(const QString &p,const QJsonObject &j){
 QFile f(p);check(f.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Receipt open");
 auto b=QJsonDocument(j).toJson();check(f.write(b)==b.size()&&f.flush(),"Receipt write");
}
static QByteArray hash(const QString &p){
 QFile f(p);check(f.open(QIODevice::ReadOnly),"Hash input");
 QCryptographicHash h(QCryptographicHash::Sha256);check(h.addData(&f),"Hash read");return h.result().toHex();
}
static QJsonObject osSample(){
#ifdef _WIN32
 PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
 check(K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m))!=0,"Memory query");
 DWORD handles=0;check(GetProcessHandleCount(GetCurrentProcess(),&handles)!=0,"Handles query");
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);check(h!=INVALID_HANDLE_VALUE,"Thread snapshot");
 THREADENTRY32 t{};t.dwSize=sizeof(t);DWORD threads=0;
 if(!Thread32First(h,&t)){CloseHandle(h);throw si::Error("Thread enumeration");}
 do{if(t.th32OwnerProcessID==GetCurrentProcessId())++threads;}while(Thread32Next(h,&t));
 auto e=GetLastError();CloseHandle(h);check(e==ERROR_NO_MORE_FILES&&threads>0,"Thread enumeration incomplete");
 return {{"rss",double(m.WorkingSetSize)},{"private_footprint",double(m.PrivateUsage)},{"peak",double(m.PeakWorkingSetSize)},{"threads",double(threads)},{"handles_fds",double(handles)}};
#else
 task_vm_info_data_t m{};mach_msg_type_number_t n=TASK_VM_INFO_COUNT;
 check(task_info(mach_task_self(),TASK_VM_INFO,reinterpret_cast<task_info_t>(&m),&n)==KERN_SUCCESS&&n>=TASK_VM_INFO_REV1_COUNT,"Memory query");
 struct rusage u{};check(getrusage(RUSAGE_SELF,&u)==0,"Peak query");
 struct proc_taskinfo t{};check(proc_pidinfo(getpid(),PROC_PIDTASKINFO,0,&t,sizeof(t))==sizeof(t),"Thread query");
 static struct proc_fdinfo fds[8192];int b=proc_pidinfo(getpid(),PROC_PIDLISTFDS,0,fds,sizeof(fds));
 check(b>0&&b<int(sizeof(fds))&&b%sizeof(fds[0])==0&&t.pti_threadnum>0,"FD query");
 malloc_statistics_t stats{};malloc_zone_statistics(nullptr,&stats);
 return {{"rss",double(m.resident_size)},{"private_footprint",double(m.phys_footprint)},{"peak",double(u.ru_maxrss)},{"threads",double(t.pti_threadnum)},{"handles_fds",double(b/sizeof(fds[0]))},{"malloc_live",double(stats.size_in_use)},{"malloc_allocated",double(stats.size_allocated)},{"malloc_blocks",double(stats.blocks_in_use)},{"vm_internal",double(m.internal)},{"vm_external",double(m.external)},{"vm_compressed",double(m.compressed)},{"vm_virtual",double(m.virtual_size)}};
#endif
}
static QJsonArray modules(){
 QJsonArray a;
#ifdef _WIN32
 for(auto name:{L"Qt6Core.dll",L"Qt6Gui.dll",L"Qt6Widgets.dll",L"Qt6Concurrent.dll",L"Qt6Network.dll",L"Qt6Svg.dll",L"qwindows.dll"}){
  if(auto h=GetModuleHandleW(name)){wchar_t p[32768];DWORD n=GetModuleFileNameW(h,p,32768);check(n>0&&n<32768,"Module path");a.append(QString::fromWCharArray(p,int(n)));}
 }
#else
 for(uint32_t i=0;i<_dyld_image_count();++i){const char *p=_dyld_get_image_name(i);if(!p)continue;QString s=QString::fromUtf8(p);
 if((s.contains("/Qt")&&(s.contains(".framework/")||s.endsWith(".dylib")))||s.endsWith("/libqcocoa.dylib"))a.append(s);}
#endif
 check(a.size()>=4,"Missing loaded Qt modules");return a;
}
struct WorkspaceProbe{
 static void settle(MainWindow &w){
  QElapsedTimer t;t.start();
  do{QCoreApplication::processEvents(QEventLoop::AllEvents,10);QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);QThread::msleep(2);
  check(t.elapsed()<120000,"Worker timeout");}while(w.busy||w.viewRunning||w.analysisWindows->scheduler().inFlight());
 }
 static void wait(MainWindow &w,int ms){QElapsedTimer t;t.start();while(t.elapsed()<ms){settle(w);QThread::msleep(10);}}
 static void sample(QFile &f,int cycle,const QString &phase,MainWindow *w){
  static QElapsedTimer elapsed;if(!elapsed.isValid())elapsed.start();
  auto j=osSample();j["elapsed_ms"]=double(elapsed.elapsed());j["cycle"]=cycle;j["phase"]=phase;j["warmup"]=cycle>=1&&cycle<=2;
  j["pid"]=double(QCoreApplication::applicationPid());j["widgets"]=int(QApplication::allWidgets().size());j["top_widgets"]=int(QApplication::topLevelWidgets().size());
  j["children"]=w?int(w->findChildren<QObject*>().size()):0;j["revisions"]=w?int(w->revisions.size()):0;j["results"]=w?int(w->results.size()):0;
  j["workers"]=w?w->analysisWindows->scheduler().inFlight():0;
  auto b=QJsonDocument(j).toJson(QJsonDocument::Compact)+"\n";check(f.write(b)==b.size()&&f.flush(),"Sample write");
 }
 static void ownership(const QString &out,bool fixed){
  using si::gui::Feature;
  MainWindow w;w.show();settle(w);
  QJsonArray rows;auto &mgr=*w.analysisWindows;
  for(auto feat:{Feature::Ild,Feature::Icn,Feature::Eye}){
   QString name=feat==Feature::Ild?"ILD":feat==Feature::Icn?"ICN":"Eye";
   for(int i=0;i<4;++i){
    wait(w,250);
    QSet<QWidget*> before;for(auto *p:QApplication::allWidgets())before.insert(p);
    QPointer<si::gui::AnalysisWindow> window(mgr.openWindow(feat));
    check(window&&window->isVisible(),"Ownership window open");settle(w);
    QList<QPointer<QWidget>> fresh;
    int hiddenAggressors=0,ownedAggressors=0;
    for(auto *p:QApplication::allWidgets()){
     if(before.contains(p))continue;
     fresh.append(QPointer<QWidget>(p));
     if(p->objectName()=="analysisAggressor"){
      ++hiddenAggressors;
      if(window->isAncestorOf(p))++ownedAggressors;
      check(!p->isVisible(),"Hidden aggressor unexpectedly visible");
     }
    }
    check(hiddenAggressors==1,"Missing uniquely tracked aggressor");
    if(fixed)check(ownedAggressors==1,"Fixed aggressor unowned");
    window->close();settle(w);wait(w,250);check(!window,"Analysis window survived close");
    QJsonArray survivors;
    for(auto &p:fresh)if(p){
      survivors.append(QJsonObject{{"class",QString::fromLatin1(p->metaObject()->className())},{"name",p->objectName()},
       {"parent_class",p->parent()?QString::fromLatin1(p->parent()->metaObject()->className()):QString()},
       {"parent_name",p->parent()?p->parent()->objectName():QString()},{"window",p->isWindow()},{"visible",p->isVisible()}});
      if(fixed)check(p->objectName()!="analysisAggressor","Fixed aggressor survived");
    }
    rows.append(QJsonObject{{"feature",name},{"cycle",i},{"before",int(before.size())},{"after",int(QApplication::allWidgets().size())},{"owned_aggressors",ownedAggressors},{"survivors",survivors}});
   }
  }
  w.dirty=false;check(w.close(),"Ownership close");
  write(out+"/ownership.json",{{"fixed",fixed},{"rows",rows}});
 }
 static void run(const QString &src,const QString &out,const QString &mode){
  check(mode=="idle"||mode=="load"||mode=="basic"||mode=="full","Invalid isolation mode");
  using si::gui::Feature;using si::channel::Status;
  const QString proj=out+"/fixture.siproject";si::Settings cfg;cfg.startHz=1e9;cfg.stopHz=10e9;cfg.tdrStopSeconds=3e-9;
  QJsonArray lanes{QJsonObject{{"id","victim"},{"name","Victim"},{"group","Fixture"},{"nearP",0},{"farP",1}},QJsonObject{{"id","aggressor"},{"name","Aggressor"},{"group","Fixture"},{"nearP",2},{"farP",3}}};
  QJsonArray revs{QJsonObject{{"name","Lifecycle"},{"source",src},{"channels",lanes},{"confirmed",true},{"signalType","Single-ended"},{"signalTypeReviewed",true}}};
  write(proj,{{"format","SIAnalyzerProject"},{"schema",1},{"name","Lifecycle"},{"settings",settingsJson(cfg)},{"revisions",revs},{"ui",QJsonObject{{"revision",0},{"group","Fixture"},{"selected",QJsonArray{"victim","aggressor"}},{"metric",0}}}});
  auto srcHash=hash(src),projHash=hash(proj);QFile raw(out+"/raw.jsonl");check(raw.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Raw open");QString session;
  {
   MainWindow w;w.resize(1024,680);w.show();settle(w);session=w.cacheSession.path();check(QDir(session).exists(),"Cache session");
   QString modal;QTimer guard;guard.setInterval(20);
   QObject::connect(&guard,&QTimer::timeout,&w,[&]{if(auto *d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){modal=d->windowTitle();std::cerr<<"Unexpected modal"<<std::endl;d->reject();}});guard.start();
   write(out+"/identity.json",{{"session",session},{"pid",double(QCoreApplication::applicationPid())},{"qpa",QGuiApplication::platformName()},{"qt_version",QString::fromLatin1(qVersion())},{"modules",modules()}});
   wait(w,1000);sample(raw,0,"initial",&w);
   for(int i=1;i<=22;++i){
    std::cout<<"cycle "<<i<<std::endl;
    if(mode=="idle"){
     wait(w,1000);sample(raw,i,"reset0",&w);wait(w,250);sample(raw,i,"reset1",&w);wait(w,250);sample(raw,i,"reset2",&w);continue;
    }
    w.loadProject(proj,false);settle(w);
    check(modal.isEmpty()&&w.revisions.size()==1&&w.revisions[0].confirmed&&w.revisions[0].cache&&w.revisions[0].cache->meta().ports==4&&w.revisions[0].cache->meta().points==8193,"Load/mapping");
    auto retired=w.workspaceCache->path();check(QDir(retired).exists(),"Workspace cache");std::weak_ptr<si::Cache> cache=w.revisions[0].cache;
    sample(raw,i,"loaded",&w);
    if(mode=="basic"||mode=="full"){
    const std::vector<si::Metric> metrics{si::Metric::RL,si::Metric::IL,si::Metric::NEXT,si::Metric::FEXT,si::Metric::TDR};
    w.run(metrics);settle(w);
    for(auto m:metrics)check(std::any_of(w.results.begin(),w.results.end(),[&](const si::Result &x){return x.metric==m&&!x.plotX.empty();}),"Basic analysis");
    check(modal.isEmpty(),"Basic modal");sample(raw,i,"basic",&w);
    }
    auto &mgr=*w.analysisWindows;QPointer<si::gui::AnalysisWindow> ild;
    if(mode=="full"){
    auto *a=mgr.action(Feature::Ild);check(a&&a->isEnabled(),"ILD action");a->trigger();settle(w);
    ild=mgr.existingWindow(Feature::Ild);check(ild&&ild->isVisible(),"ILD open");
    auto *fit=ild->findChild<QComboBox*>("ildFitModel");auto *stop=ild->findChild<QDoubleSpinBox*>("ildStopGhz");check(fit&&stop,"ILD controls");fit->setCurrentIndex(0);stop->setValue(10);
    check(ild->runButton()->isEnabled(),"ILD run disabled");ild->runButton()->click();settle(w);
    check(ild&&(ild->status()==Status::Valid||ild->status()==Status::Warning)&&modal.isEmpty(),"ILD result");sample(raw,i,"advanced",&w);
    ild->close();settle(w);check(!ild||!ild->isVisible(),"ILD close");sample(raw,i,"closed",&w);
    }
    // Disposable fixture: suppress save prompt, not a test of confirmation UI.
    w.dirty=false;auto *n=w.findChild<QAction*>("newWorkspaceAction");check(n&&n->isEnabled(),"New action");n->trigger();settle(w);wait(w,1000);
    check(modal.isEmpty()&&w.revisions.empty()&&w.results.empty()&&mgr.context().sources.isEmpty()&&!mgr.existingWindow(Feature::Ild)&&!ild&&cache.expired()&&!QDir(retired).exists(),"New retained object/cache/state");
    sample(raw,i,"reset0",&w);wait(w,250);sample(raw,i,"reset1",&w);wait(w,250);sample(raw,i,"reset2",&w);
   }
   guard.stop();w.dirty=false;check(w.close(),"Normal close");
  }
  QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);QCoreApplication::processEvents();
  check(!QDir(session).exists()&&hash(src)==srcHash&&hash(proj)==projHash,"Shutdown cache or input preservation");
  sample(raw,23,"shutdown",nullptr);raw.close();
  write(out+"/cleanup.json",{{"cycles",22},{"mode",mode},{"session_removed",true},{"source_sha256",QString::fromLatin1(srcHash)},{"project_sha256",QString::fromLatin1(projHash)}});
 }
 static void runEvent(const QString &src,const QString &out,const QString &mode){
  check(mode=="event","Invalid event-loop mode");
  using si::gui::Feature;using si::channel::Status;
  const QString proj=out+"/fixture.siproject";si::Settings cfg;cfg.startHz=1e9;cfg.stopHz=10e9;cfg.tdrStopSeconds=3e-9;
  QJsonArray lanes{QJsonObject{{"id","victim"},{"name","Victim"},{"group","Fixture"},{"nearP",0},{"farP",1}},QJsonObject{{"id","aggressor"},{"name","Aggressor"},{"group","Fixture"},{"nearP",2},{"farP",3}}};
  QJsonArray revs{QJsonObject{{"name","Lifecycle"},{"source",src},{"channels",lanes},{"confirmed",true},{"signalType","Single-ended"},{"signalTypeReviewed",true}}};
  write(proj,{{"format","SIAnalyzerProject"},{"schema",1},{"name","Lifecycle"},{"settings",settingsJson(cfg)},{"revisions",revs},{"ui",QJsonObject{{"revision",0},{"group","Fixture"},{"selected",QJsonArray{"victim","aggressor"}},{"metric",0}}}});
  auto srcHash=hash(src),projHash=hash(proj);QFile raw(out+"/raw.jsonl");check(raw.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Raw open");QString session;
  {
   MainWindow w;w.resize(1024,680);w.show();session=w.cacheSession.path();check(QDir(session).exists(),"Cache session");
   QString modal;QTimer guard;guard.setInterval(20);
   QObject::connect(&guard,&QTimer::timeout,&w,[&]{if(auto *d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){modal=d->windowTitle();std::cerr<<"Unexpected modal"<<std::endl;d->reject();}});guard.start();
   write(out+"/identity.json",{{"session",session},{"pid",double(QCoreApplication::applicationPid())},{"qpa",QGuiApplication::platformName()},{"qt_version",QString::fromLatin1(qVersion())},{"modules",modules()}});
   // No processEvents/sendPostedEvents during measured cycles. Each phase
   // returns to QApplication::exec() and the native Cocoa event dispatcher.
   const std::vector<si::Metric> metrics{si::Metric::RL,si::Metric::IL,si::Metric::NEXT,si::Metric::FEXT,si::Metric::TDR};
   auto &mgr=*w.analysisWindows;QPointer<si::gui::AnalysisWindow> ild;
   std::weak_ptr<si::Cache> cache;QString retired;
   QTimer tick;tick.setInterval(10);QElapsedTimer phaseClock;phaseClock.start();
   int i=1,phase=0;bool finished=false;std::exception_ptr failure;
   auto next=[&](int p){phase=p;phaseClock.restart();};
   auto ready=[&]{return !w.busy&&!w.viewRunning&&!mgr.scheduler().inFlight();};
   QObject::connect(&tick,&QTimer::timeout,&w,[&]{
    try{
     check(phaseClock.elapsed()<120000,"Event phase timeout");
     check(modal.isEmpty(),"Unexpected modal in event loop");
     if(!ready())return;
     switch(phase){
      case 0:
       if(phaseClock.elapsed()<1000)return;
       sample(raw,0,"initial",&w);next(1);break;
      case 1:
       std::cout<<"event cycle "<<i<<std::endl;w.loadProject(proj,false);next(2);break;
      case 2:
       check(w.revisions.size()==1&&w.revisions[0].confirmed&&w.revisions[0].cache&&w.revisions[0].cache->meta().ports==4&&w.revisions[0].cache->meta().points==8193,"Load/mapping");
       retired=w.workspaceCache->path();check(QDir(retired).exists(),"Workspace cache");cache=w.revisions[0].cache;
       sample(raw,i,"loaded",&w);w.run(metrics);next(3);break;
      case 3:{
       for(auto m:metrics)check(std::any_of(w.results.begin(),w.results.end(),[&](const si::Result &x){return x.metric==m&&!x.plotX.empty();}),"Basic analysis");
       sample(raw,i,"basic",&w);auto *a=mgr.action(Feature::Ild);check(a&&a->isEnabled(),"ILD action");a->trigger();next(4);break;}
      case 4:{
       ild=mgr.existingWindow(Feature::Ild);check(ild&&ild->isVisible(),"ILD open");
       auto *fit=ild->findChild<QComboBox*>("ildFitModel");auto *stop=ild->findChild<QDoubleSpinBox*>("ildStopGhz");check(fit&&stop,"ILD controls");fit->setCurrentIndex(0);stop->setValue(10);
       check(ild->runButton()->isEnabled(),"ILD run disabled");ild->runButton()->click();next(5);break;}
      case 5:{
       check(ild&&(ild->status()==Status::Valid||ild->status()==Status::Warning),"ILD result");
       auto *graph=ild->findChild<QWidget*>("ildResultGraph");check(graph,"ILD plot missing");
       if(graph->property("paintedAxes0").toList().size()!=4||graph->property("paintedAxes1").toList().size()!=4)return;
       sample(raw,i,"advanced",&w);ild->close();next(6);break;}
      case 6:{
       if(ild)return;
       sample(raw,i,"closed",&w);w.dirty=false;auto *n=w.findChild<QAction*>("newWorkspaceAction");check(n&&n->isEnabled(),"New action");n->trigger();next(7);break;}
      case 7:
       if(phaseClock.elapsed()<1000)return;
       check(w.revisions.empty()&&w.results.empty()&&mgr.context().sources.isEmpty()&&!mgr.existingWindow(Feature::Ild)&&!ild&&cache.expired()&&!QDir(retired).exists(),"New retained object/cache/state");
       sample(raw,i,"reset0",&w);next(8);break;
      case 8:
       if(phaseClock.elapsed()<250)return;
       sample(raw,i,"reset1",&w);next(9);break;
      case 9:
       if(phaseClock.elapsed()<250)return;
       sample(raw,i,"reset2",&w);
       if(i==22){finished=true;tick.stop();QCoreApplication::quit();}
       else{++i;next(1);}break;
      default:throw si::Error("Unknown event phase");
     }
    }catch(...){failure=std::current_exception();tick.stop();QCoreApplication::exit(1);}
   });
   tick.start();const int code=QApplication::exec();tick.stop();
   if(failure)std::rethrow_exception(failure);
   check(code==0&&finished,"Event loop exited early");
   guard.stop();w.dirty=false;check(w.close(),"Normal close");
  }
  QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);QCoreApplication::processEvents();
  check(!QDir(session).exists()&&hash(src)==srcHash&&hash(proj)==projHash,"Shutdown cache or input preservation");
  sample(raw,23,"shutdown",nullptr);raw.close();
  write(out+"/cleanup.json",{{"cycles",22},{"mode",mode},{"session_removed",true},{"source_sha256",QString::fromLatin1(srcHash)},{"project_sha256",QString::fromLatin1(projHash)}});
 }
};
int main(int argc,char **argv){
 try{QApplication app(argc,argv);app.setApplicationName("SParamView-02419-memory");app.setQuitOnLastWindowClosed(false);
 check(argc==4,"source, output and mode required");QString s=QString::fromLocal8Bit(argv[1]),o=QString::fromLocal8Bit(argv[2]);
 QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,o+"/preferences");applyLightTheme(app);
#ifdef _WIN32
 check(QGuiApplication::platformName()=="windows","Native Windows QPA");
#else
 check(QGuiApplication::platformName()=="cocoa","Native Cocoa QPA");
#endif
 check(QString::fromLatin1(qVersion())=="6.8.5","Qt version");const auto mode=QString::fromLocal8Bit(argv[3]);if(mode=="event")WorkspaceProbe::runEvent(s,o,mode);else WorkspaceProbe::run(s,o,mode);return 0;
 }catch(const std::exception &e){std::cerr<<e.what()<<std::endl;return 1;}
}
