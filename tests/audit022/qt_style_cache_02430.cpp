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
#include <QStyle>
#include <QSet>
#include <QCryptographicHash>
#include <algorithm>
#include <exception>
#include <cstdio>
#include <cstdint>
#include <cstring>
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
 SetLastError(ERROR_SUCCESS);DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 check(gdi||GetLastError()==ERROR_SUCCESS,"GDI resources query");
 SetLastError(ERROR_SUCCESS);DWORD user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
 check(user||GetLastError()==ERROR_SUCCESS,"USER resources query");
 return {{"rss",double(m.WorkingSetSize)},{"private_footprint",double(m.PrivateUsage)},{"peak",double(m.PeakWorkingSetSize)},{"threads",double(threads)},{"handles_fds",double(handles)},{"gdi",double(gdi)},{"user",double(user)}};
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
#ifndef _WIN32
// Snapshot statistics by registered malloc zone. No pressure relief or
// forced freeing: the normal allocator behavior remains under observation.
struct Range28 { uint64_t addr,size; };
static Range28 ranges28[262144];
static size_t used28=0;
static bool overflow28=false;
struct ZoneCount { uint64_t count=0,bytes=0,small=0; bool capture=false; };
static kern_return_t localReader(task_t,vm_address_t address,vm_size_t,void **out){
 *out=reinterpret_cast<void*>(address);return KERN_SUCCESS;
}
static void countRanges(task_t,void *ctx,unsigned type,vm_range_t *ranges,unsigned count){
 if(!(type&MALLOC_PTR_IN_USE_RANGE_TYPE))return;
 auto &c=*static_cast<ZoneCount*>(ctx);
 for(unsigned i=0;i<count;++i){
  ++c.count;c.bytes+=ranges[i].size;if(ranges[i].size<=64)++c.small;
  if(c.capture){
   if(used28>=sizeof(ranges28)/sizeof(ranges28[0])){overflow28=true;continue;}
   ranges28[used28++]={uint64_t(ranges[i].address),uint64_t(ranges[i].size)};
  }
 }
}
static QJsonArray zoneSnapshot(bool enumerate,const QByteArray &prefix){
 used28=0;overflow28=false;unsigned defaults=0;
 vm_address_t *addresses=nullptr;unsigned count=0;
 check(malloc_get_all_zones(mach_task_self(),localReader,&addresses,&count)==KERN_SUCCESS&&addresses&&count>0&&count<=128,"Malloc zone inventory");
 struct Entry { vm_address_t address;char name[160];malloc_statistics_t stats;ZoneCount actual;int enumeration; };
 Entry entries[128]{};
 for(unsigned i=0;i<count;++i)entries[i].address=addresses[i];
 for(unsigned i=0;i<count;++i){
  auto &e=entries[i];auto *z=reinterpret_cast<malloc_zone_t*>(e.address);
  const char *name=malloc_get_zone_name(z);
  std::snprintf(e.name,sizeof(e.name),"%s",name?name:"(unnamed)");
  e.actual.capture=name&&std::strcmp(name,"DefaultMallocZone")==0;
  if(e.actual.capture)++defaults;
  malloc_zone_statistics(z,&e.stats);
  e.enumeration=-1;
  if(enumerate&&z->introspect&&z->introspect->enumerator)
   e.enumeration=z->introspect->enumerator(mach_task_self(),&e.actual,MALLOC_PTR_IN_USE_RANGE_TYPE,e.address,localReader,countRanges);
 }
 check(defaults==1&&!overflow28,"Default zone identity/cap");
 FILE *rf=std::fopen((prefix+".ranges").constData(),"w");check(rf,"Range receipt open");
 for(unsigned i=0;i<count;++i){const auto &e=entries[i];
  if(e.actual.capture){
   check(e.enumeration==KERN_SUCCESS&&e.actual.count==used28,"Default enumeration incomplete");
   check(std::fprintf(rf,"Z,%llx,%llu,%llu\n",(unsigned long long)e.address,(unsigned long long)e.actual.count,(unsigned long long)e.actual.bytes)>0,"Range header");
  }
 }
 for(size_t i=0;i<used28;++i)
  check(std::fprintf(rf,"R,%llx,%llu\n",(unsigned long long)ranges28[i].addr,(unsigned long long)ranges28[i].size)>0,"Range row");
 check(std::fclose(rf)==0,"Range receipt close");
 QJsonArray a;
 for(unsigned i=0;i<count;++i){const auto &e=entries[i];
  a.append(QJsonObject{{"slot",int(i)},{"name",QString::fromUtf8(e.name)},{"blocks",double(e.stats.blocks_in_use)},
   {"live",double(e.stats.size_in_use)},{"allocated",double(e.stats.size_allocated)},{"enumeration_status",e.enumeration},
   {"enumerated_blocks",double(e.actual.count)},{"enumerated_bytes",double(e.actual.bytes)},{"enumerated_small_le64",double(e.actual.small)}});
 }
 return a;
}
#endif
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
 static void sample(QFile &f,int cycle,const QString &phase,MainWindow *w){
  static QElapsedTimer elapsed;if(!elapsed.isValid())elapsed.start();
  auto j=osSample();j["elapsed_ms"]=double(elapsed.elapsed());j["cycle"]=cycle;j["phase"]=phase;j["warmup"]=cycle>=1&&cycle<=8;
  j["pid"]=double(QCoreApplication::applicationPid());j["widgets"]=int(QApplication::allWidgets().size());j["top_widgets"]=int(QApplication::topLevelWidgets().size());
  j["children"]=w?int(w->findChildren<QObject*>().size()):0;j["revisions"]=w?int(w->revisions.size()):0;j["results"]=w?int(w->results.size()):0;
  j["workers"]=w?w->analysisWindows->scheduler().inFlight():0;
#ifndef _WIN32
  const bool checkpoint=phase=="initial"||phase=="postclose"||phase=="shutdown"||(phase=="reset2"&&(cycle==8||cycle==18||cycle==28));
  QByteArray prefix;
  if(checkpoint){
   prefix=(QFileInfo(f.fileName()).absolutePath()+"/checkpoint-"+QString::number(cycle)+"-"+phase).toLocal8Bit();
   j["malloc_zones"]=zoneSnapshot(true,prefix);
  }
#endif
  auto b=QJsonDocument(j).toJson(QJsonDocument::Compact)+"\n";check(f.write(b)==b.size()&&f.flush(),"Sample write");
#ifndef _WIN32
  if(checkpoint){
   const QByteArray ready=prefix+".ready",ack=prefix+".ack";
   FILE *marker=std::fopen(ready.constData(),"w");check(marker,"Checkpoint marker");check(std::fclose(marker)==0,"Checkpoint close");
   for(int attempt=0;access(ack.constData(),F_OK)!=0;++attempt){check(attempt<3000,"Checkpoint timeout");usleep(100000);}
  }
#endif
 }
 static void runEvent(const QString &src,const QString &out,const QString &mode){
  check(mode=="event"||mode=="idle","Invalid event-loop mode");
  const bool idle=mode=="idle";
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
   // returns to QApplication::exec() and the native platform dispatcher.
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
       std::cout<<"event cycle "<<i<<std::endl;if(!idle)w.loadProject(proj,false);next(2);break;
      case 2:
       if(idle){sample(raw,i,"loaded",&w);next(3);break;}
       check(w.revisions.size()==1&&w.revisions[0].confirmed&&w.revisions[0].cache&&w.revisions[0].cache->meta().ports==4&&w.revisions[0].cache->meta().points==8193,"Load/mapping");
       retired=w.workspaceCache->path();check(QDir(retired).exists(),"Workspace cache");cache=w.revisions[0].cache;
       sample(raw,i,"loaded",&w);w.run(metrics);next(3);break;
      case 3:{
       if(idle){sample(raw,i,"basic",&w);next(4);break;}
       for(auto m:metrics)check(std::any_of(w.results.begin(),w.results.end(),[&](const si::Result &x){return x.metric==m&&!x.plotX.empty();}),"Basic analysis");
       sample(raw,i,"basic",&w);auto *a=mgr.action(Feature::Ild);check(a&&a->isEnabled(),"ILD action");a->trigger();next(4);break;}
      case 4:{
       if(idle){next(5);break;}
       ild=mgr.existingWindow(Feature::Ild);check(ild&&ild->isVisible(),"ILD open");
       auto *fit=ild->findChild<QComboBox*>("ildFitModel");auto *stop=ild->findChild<QDoubleSpinBox*>("ildStopGhz");check(fit&&stop,"ILD controls");fit->setCurrentIndex(0);stop->setValue(10);
       check(ild->runButton()->isEnabled(),"ILD run disabled");ild->runButton()->click();next(5);break;}
      case 5:{
       if(idle){sample(raw,i,"advanced",&w);next(6);break;}
       check(ild&&(ild->status()==Status::Valid||ild->status()==Status::Warning),"ILD result");
       auto *graph=ild->findChild<QWidget*>("ildResultGraph");check(graph,"ILD plot missing");
       if(graph->property("paintedAxes0").toList().size()!=4||graph->property("paintedAxes1").toList().size()!=4)return;
       sample(raw,i,"advanced",&w);ild->close();next(6);break;}
      case 6:{
       if(idle){sample(raw,i,"closed",&w);next(7);break;}
       if(ild)return;
       sample(raw,i,"closed",&w);w.dirty=false;auto *n=w.findChild<QAction*>("newWorkspaceAction");check(n&&n->isEnabled(),"New action");n->trigger();next(7);break;}
      case 7:
       if(phaseClock.elapsed()<1000)return;
       check(w.revisions.empty()&&w.results.empty()&&mgr.context().sources.isEmpty()&&!mgr.existingWindow(Feature::Ild)&&!ild&&cache.expired()&&(idle||!QDir(retired).exists()),"New retained object/cache/state");
       sample(raw,i,"reset0",&w);next(8);break;
      case 8:
       if(phaseClock.elapsed()<250)return;
       sample(raw,i,"reset1",&w);next(9);break;
      case 9:
       if(phaseClock.elapsed()<15000)return;
       sample(raw,i,"reset2",&w);
       if(i==28){finished=true;tick.stop();QCoreApplication::quit();}
       else{++i;next(1);}break;
      default:throw si::Error("Unknown event phase");
     }
    }catch(...){failure=std::current_exception();tick.stop();QCoreApplication::exit(1);}
   });
   tick.start();const int code=QApplication::exec();tick.stop();
   if(failure)std::rethrow_exception(failure);
   check(code==0&&finished,"Event loop exited early");
   guard.stop();w.dirty=false;check(w.close(),"Normal close");
   sample(raw,29,"postclose",&w);
  }
  QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);QCoreApplication::processEvents();
  check(!QDir(session).exists()&&hash(src)==srcHash&&hash(proj)==projHash,"Shutdown cache or input preservation");
  sample(raw,29,"shutdown",nullptr);raw.close();
  write(out+"/cleanup.json",{{"cycles",28},{"mode",mode},{"session_removed",true},{"source_sha256",QString::fromLatin1(srcHash)},{"project_sha256",QString::fromLatin1(projHash)}});
 }
};

// Post-application observation uses only C / allocator APIs; no Qt calls.
static bool appDestroyed30=false, styleDestroyed30=false;
static void p5path(char *dest,size_t cap,const char *dir,const char *suffix){
 int n=std::snprintf(dest,cap,"%s/checkpoint-30-application-%s",dir,suffix);
 check(n>0&&size_t(n)<cap,"P5 path");
}
static void p5(const char *dir,bool teardown){
 check(appDestroyed30==teardown,"QApplication destruction witness");
 char prefix[4096],ranges[4096],ready[4096],ack[4096],receipt[4096];
 p5path(prefix,sizeof(prefix),dir,"p5");
 auto path=[&](char *buf,size_t cap,const char *ext){int n=std::snprintf(buf,cap,"%s%s",prefix,ext);check(n>0&&size_t(n)<cap,"P5 path length");};
 path(ranges,sizeof(ranges),".ranges");path(ready,sizeof(ready),".ready");path(ack,sizeof(ack),".ack");path(receipt,sizeof(receipt),".lifecycle.json");
 vm_address_t *addresses=nullptr;unsigned count=0;
 check(malloc_get_all_zones(mach_task_self(),localReader,&addresses,&count)==KERN_SUCCESS&&addresses&&count>0&&count<=128,"P5 zone inventory");
 vm_address_t copy[128];for(unsigned i=0;i<count;++i)copy[i]=addresses[i];
 used28=0;overflow28=false;unsigned defaults=0;vm_address_t zone=0;ZoneCount actual{};
 for(unsigned i=0;i<count;++i){
  auto *z=reinterpret_cast<malloc_zone_t*>(copy[i]);const char *name=malloc_get_zone_name(z);
  if(name&&std::strcmp(name,"DefaultMallocZone")==0){++defaults;zone=copy[i];actual.capture=true;
   check(z->introspect&&z->introspect->enumerator&&z->introspect->enumerator(mach_task_self(),&actual,MALLOC_PTR_IN_USE_RANGE_TYPE,zone,localReader,countRanges)==KERN_SUCCESS,"P5 default enumeration");}
 }
 check(defaults==1&&!overflow28&&actual.count==used28,"P5 range inventory");
 FILE *rf=std::fopen(ranges,"w");check(rf,"P5 range open");
 check(std::fprintf(rf,"Z,%llx,%llu,%llu\n",(unsigned long long)zone,(unsigned long long)actual.count,(unsigned long long)actual.bytes)>0,"P5 header");
 for(size_t i=0;i<used28;++i)check(std::fprintf(rf,"R,%llx,%llu\n",(unsigned long long)ranges28[i].addr,(unsigned long long)ranges28[i].size)>0,"P5 row");
 check(std::fclose(rf)==0,"P5 range close");
 FILE *f=std::fopen(receipt,"w");check(f,"P5 lifecycle receipt");
 check(std::fprintf(f,"{\"pid\":%d,\"application_destroyed\":%s,\"application_style_destroyed\":%s,\"mode\":\"%s\",\"observation\":\"%s\"}\n",getpid(),appDestroyed30?"true":"false",styleDestroyed30?"true":"false",teardown?"teardown":"control",teardown?"AFTER_NORMAL_SCOPE":"BEFORE_NORMAL_SCOPE")>0,"P5 receipt write");
 check(std::fclose(f)==0,"P5 receipt close");
 f=std::fopen(ready,"w");check(f,"P5 marker");check(std::fclose(f)==0,"P5 marker close");
 for(int attempt=0;access(ack,F_OK)!=0;++attempt){check(attempt<3000,"P5 checkpoint timeout");usleep(100000);}
}
int main(int argc,char **argv){
 try{
 check(argc==4,"source, output and mode required");
 const bool teardown=std::strcmp(argv[3],"teardown")==0;
 check(teardown||std::strcmp(argv[3],"control")==0,"Invalid contrast");
 // QApplication may modify argc/argv; copy the path in plain storage.
 char output[4096];int n=std::snprintf(output,sizeof(output),"%s",argv[2]);check(n>0&&size_t(n)<sizeof(output),"Output path");
 {
  QApplication app(argc,argv);app.setApplicationName("SParamView-02428-default-zone");app.setQuitOnLastWindowClosed(false);
  QString s=QString::fromLocal8Bit(argv[1]),o=QString::fromLocal8Bit(output);
  QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,o+"/preferences");applyLightTheme(app);
  check(QGuiApplication::platformName()=="cocoa","Native Cocoa QPA");
  check(QString::fromLatin1(qVersion())=="6.8.5","Qt version");
  QObject::connect(&app,&QObject::destroyed,[](){appDestroyed30=true;});
  QStyle *style=app.style();check(style,"Application style");
  QObject::connect(style,&QObject::destroyed,[](){styleDestroyed30=true;});
  write(o+"/style-identity.json",{{"class",QString::fromLatin1(style->metaObject()->className())},{"stylesheet_nonempty",!app.styleSheet().isEmpty()}});
  WorkspaceProbe::runEvent(s,o,"event");
  if(!teardown)p5(output,false);
 }
 if(teardown)p5(output,true);
 check(appDestroyed30,"Application scope destructor witness");
 char finalPath[4096];p5path(finalPath,sizeof(finalPath),output,"final.json");
 FILE *f=std::fopen(finalPath,"w");check(f,"Final lifecycle receipt");
 check(std::fprintf(f,"{\"pid\":%d,\"application_destroyed\":true,\"application_style_destroyed\":%s}\n",getpid(),styleDestroyed30?"true":"false")>0,"Final receipt");
 check(std::fclose(f)==0,"Final receipt close");return 0;
 }catch(const std::exception &e){std::cerr<<e.what()<<std::endl;return 1;}
}
