"""024_22: native SParamView worker-stack and address-indexed retention attribution."""
import csv, hashlib, json, os, pathlib, platform, re, select, shutil, subprocess, sys, time, zipfile
ROOT=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
import allocation_attribution_02420 as base
import allocation_generation_02421 as generation

FIX="9307906cba0ba2bcd04051711c8738b6f3a6abc3"
TREE="76f320f2a7873fda37659ac9839288af401eb479"
EXPECTED_BRANCH="qualification/02422-native-worker-stack-attribution"
EXPECTED_PARENT="0f00d356f2bd918645d83c80ca64c513c2d1dc92"
EXPECTED_FILES={
 ".github/workflows/qualification-02422-native-worker-stack-attribution.yml",
 "tests/audit022/worker_stack_lifecycle_02422.py",
 "docs/qualification/024_21_Address_Indexed_Live_Allocation_Control_Qualification.md",
}
CHECKPOINTS=[("reset2",8),("reset2",18),("reset2",28),("idle15",28),("idle35",28),("idle65",28),("shutdown",29)]
WORKER_TRACE_SOURCE="#ifdef SPARAMVIEW_02422_DIAGNOSTICS\nstd::mutex g_02422TraceMutex;\nvoid trace02422(const char *event, quint64 job, Feature feature,\n                const QThreadPool *pool) noexcept {\n  try {\n    const char *path = std::getenv(\"SPARAMVIEW_02422_TRACE_PATH\");\n    if (!path || !*path) return;\n    const pthread_t self = pthread_self();\n    uint64_t tid = 0;\n    (void)pthread_threadid_np(nullptr, &tid);\n    void *top = pthread_get_stackaddr_np(self);\n    const size_t size = pthread_get_stacksize_np(self);\n    char name[64]{};\n    (void)pthread_getname_np(self, name, sizeof(name));\n    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(\n        std::chrono::steady_clock::now().time_since_epoch()).count();\n    QJsonObject record;\n    record.insert(QStringLiteral(\"event\"), QString::fromLatin1(event));\n    record.insert(QStringLiteral(\"monotonic_ns\"), QString::number(ns));\n    record.insert(QStringLiteral(\"thread_id\"), QString::number(tid));\n    record.insert(QStringLiteral(\"stack_low\"),\n        QStringLiteral(\"0x%1\").arg(qulonglong(reinterpret_cast<uintptr_t>(top) - size), 0, 16));\n    record.insert(QStringLiteral(\"stack_high\"),\n        QStringLiteral(\"0x%1\").arg(qulonglong(reinterpret_cast<uintptr_t>(top)), 0, 16));\n    record.insert(QStringLiteral(\"stack_size\"), double(size));\n    record.insert(QStringLiteral(\"pthread_name\"), QString::fromLocal8Bit(name));\n    record.insert(QStringLiteral(\"job_id\"), double(job));\n    record.insert(QStringLiteral(\"feature\"), int(feature));\n    record.insert(QStringLiteral(\"pool_active\"), pool ? pool->activeThreadCount() : -1);\n    record.insert(QStringLiteral(\"pool_max\"), pool ? pool->maxThreadCount() : -1);\n    record.insert(QStringLiteral(\"pool_expiry_ms\"), pool ? pool->expiryTimeout() : -1);\n    std::lock_guard<std::mutex> lock(g_02422TraceMutex);\n    QFile file(QString::fromLocal8Bit(path));\n    if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {\n      file.write(QJsonDocument(record).toJson(QJsonDocument::Compact));\n      file.write(\"\\n\");\n      file.flush();\n    }\n  } catch (...) {\n  }\n}\nstruct WorkerTrace02422 {\n  quint64 job;\n  Feature feature;\n  const QThreadPool *pool;\n  WorkerTrace02422(quint64 id, Feature f, const QThreadPool *p)\n      : job(id), feature(f), pool(p) {\n    trace02422(\"worker_begin\", job, feature, pool);\n  }\n  ~WorkerTrace02422() {\n    trace02422(\"worker_end\", job, feature, pool);\n  }\n};\n#endif"
ADDRESS_HELPERS="#ifndef _WIN32\nstruct AddressRange02422 { uint64_t address=0, size=0; unsigned zone=0; };\nstatic AddressRange02422 g_addressRanges02422[32768];\nstruct AddressCollector02422 {\n  size_t *stored=nullptr;\n  unsigned zone=0;\n  uint64_t count=0, bytes=0;\n  bool overflow=false;\n};\nstatic void collectAddressRanges02422(task_t, void *ctx, unsigned type,\n                                      vm_range_t *ranges, unsigned count) {\n  if (!(type & MALLOC_PTR_IN_USE_RANGE_TYPE)) return;\n  auto &c=*static_cast<AddressCollector02422*>(ctx);\n  for (unsigned i=0;i<count;++i) {\n    ++c.count;\n    c.bytes += ranges[i].size;\n    if (*c.stored >= 32768) { c.overflow=true; continue; }\n    g_addressRanges02422[(*c.stored)++] = {\n      uint64_t(ranges[i].address), uint64_t(ranges[i].size), c.zone\n    };\n  }\n}\nstatic QJsonObject addressIndexSnapshot02422() {\n  vm_address_t *addresses=nullptr; unsigned count=0;\n  check(malloc_get_all_zones(mach_task_self(),localReader,&addresses,&count)==KERN_SUCCESS &&\n        addresses && count>0 && count<=128,\"02422 malloc zone inventory\");\n  QJsonArray zones;\n  size_t stored=0;\n  uint64_t totalCount=0,totalBytes=0;\n  bool overflow=false;\n  for(unsigned i=0;i<count;++i) {\n    auto *zone=reinterpret_cast<malloc_zone_t*>(addresses[i]);\n    check(zone && zone->introspect && zone->introspect->enumerator,\n          \"02422 malloc zone enumerator unavailable\");\n    AddressCollector02422 c{&stored,i,0,0,false};\n    const kern_return_t kr=zone->introspect->enumerator(\n      mach_task_self(),&c,MALLOC_PTR_IN_USE_RANGE_TYPE,addresses[i],\n      localReader,collectAddressRanges02422);\n    check(kr==KERN_SUCCESS,\"02422 malloc zone enumeration failed\");\n    overflow=overflow||c.overflow;\n    totalCount+=c.count;totalBytes+=c.bytes;\n    zones.append(QJsonObject{{\"slot\",int(i)},{\"status\",int(kr)},\n      {\"ranges\",double(c.count)},{\"bytes\",double(c.bytes)}});\n  }\n  check(!overflow,\"02422 live range buffer overflow\");\n  QJsonArray ranges;\n  for(size_t i=0;i<stored;++i) {\n    const auto &r=g_addressRanges02422[i];\n    ranges.append(QJsonObject{\n      {\"address\",QStringLiteral(\"0x%1\").arg(qulonglong(r.address),0,16)},\n      {\"size\",double(r.size)},{\"zone\",int(r.zone)}\n    });\n  }\n  return QJsonObject{{\"zone_count\",int(count)},{\"total_ranges\",double(totalCount)},\n    {\"total_bytes\",double(totalBytes)},{\"stored_ranges\",double(stored)},\n    {\"overflow\",overflow},{\"zones\",zones},{\"ranges\",ranges}};\n}\nstruct ThreadInventory02422 {\n  QSet<qulonglong> ids;\n  QJsonObject json;\n};\nstatic ThreadInventory02422 threadInventory02422() {\n  thread_act_array_t threads=nullptr; mach_msg_type_number_t count=0;\n  check(task_threads(mach_task_self(),&threads,&count)==KERN_SUCCESS &&\n        threads && count>0 && count<4096,\"02422 task_threads failed\");\n  QJsonArray ids;\n  int failures=0;\n  ThreadInventory02422 result;\n  for(mach_msg_type_number_t i=0;i<count;++i) {\n    thread_identifier_info_data_t info{};\n    mach_msg_type_number_t n=THREAD_IDENTIFIER_INFO_COUNT;\n    const kern_return_t kr=thread_info(threads[i],THREAD_IDENTIFIER_INFO,\n      reinterpret_cast<thread_info_t>(&info),&n);\n    if(kr==KERN_SUCCESS) {\n      const qulonglong id=qulonglong(info.thread_id);\n      result.ids.insert(id);\n      ids.append(QString::number(id));\n    } else ++failures;\n    mach_port_deallocate(mach_task_self(),threads[i]);\n  }\n  vm_deallocate(mach_task_self(),reinterpret_cast<vm_address_t>(threads),\n                vm_size_t(count)*sizeof(thread_t));\n  check(!result.ids.isEmpty(),\"02422 current thread identifiers unavailable\");\n  result.json=QJsonObject{{\"reported_count\",int(count)},\n    {\"enumerated_count\",result.ids.size()},{\"query_failures\",failures},{\"ids\",ids}};\n  return result;\n}\nstatic QJsonObject vmRegionAt02422(qulonglong target) {\n  mach_vm_address_t address=mach_vm_address_t(target);\n  mach_vm_size_t size=0;\n  vm_region_basic_info_data_64_t info{};\n  mach_msg_type_number_t count=VM_REGION_BASIC_INFO_COUNT_64;\n  mach_port_t object=MACH_PORT_NULL;\n  const kern_return_t kr=mach_vm_region(mach_task_self(),&address,&size,\n    VM_REGION_BASIC_INFO_64,reinterpret_cast<vm_region_info_t>(&info),\n    &count,&object);\n  const bool mapped=kr==KERN_SUCCESS && target>=address && target-address<size;\n  if(object!=MACH_PORT_NULL)mach_port_deallocate(mach_task_self(),object);\n  return QJsonObject{{\"status\",int(kr)},{\"mapped\",mapped},\n    {\"region_start\",QStringLiteral(\"0x%1\").arg(qulonglong(address),0,16)},\n    {\"region_size\",double(size)},{\"protection\",int(info.protection)}};\n}\nstatic QJsonObject workerStackState02422(const QSet<qulonglong> &activeIds) {\n  const QByteArray tracePath=qgetenv(\"SPARAMVIEW_02422_TRACE_PATH\");\n  check(!tracePath.isEmpty(),\"02422 worker trace path missing\");\n  QFile trace(QString::fromLocal8Bit(tracePath));\n  check(trace.open(QIODevice::ReadOnly),\"02422 worker trace cannot be read\");\n  QHash<QString,QJsonObject> workers;\n  QJsonArray schedulerEvents;\n  int traceEvents=0;\n  while(!trace.atEnd()) {\n    const auto line=trace.readLine();\n    const auto doc=QJsonDocument::fromJson(line);\n    check(doc.isObject(),\"02422 malformed worker trace JSON\");\n    const auto o=doc.object();\n    const QString event=o.value(\"event\").toString();\n    ++traceEvents;\n    if(event.startsWith(\"scheduler_\")) { schedulerEvents.append(o); continue; }\n    if(event!=\"worker_begin\" && event!=\"worker_end\") continue;\n    const QString id=o.value(\"thread_id\").toString();\n    check(!id.isEmpty(),\"02422 worker thread id missing\");\n    QJsonObject w=workers.value(id);\n    w.insert(\"thread_id\",id);\n    w.insert(\"stack_low\",o.value(\"stack_low\"));\n    w.insert(\"stack_high\",o.value(\"stack_high\"));\n    w.insert(\"stack_size\",o.value(\"stack_size\"));\n    w.insert(\"pthread_name\",o.value(\"pthread_name\"));\n    w.insert(\"pool_expiry_ms\",o.value(\"pool_expiry_ms\"));\n    w.insert(\"pool_max\",o.value(\"pool_max\"));\n    w.insert(\"pool_active_last\",o.value(\"pool_active\"));\n    const char *counter=event==\"worker_begin\"?\"begin_count\":\"end_count\";\n    w.insert(QString::fromLatin1(counter),w.value(QString::fromLatin1(counter)).toInt()+1);\n    workers.insert(id,w);\n  }\n  QStringList keys=workers.keys();keys.sort();\n  QJsonArray result;\n  for(const auto &id:keys) {\n    QJsonObject w=workers.value(id);\n    bool lowOk=false,highOk=false;\n    const QString lowText=w.value(\"stack_low\").toString();\n    const QString highText=w.value(\"stack_high\").toString();\n    const qulonglong low=lowText.mid(2).toULongLong(&lowOk,16);\n    const qulonglong high=highText.mid(2).toULongLong(&highOk,16);\n    check(lowOk && highOk && high>low,\"02422 invalid worker stack bounds\");\n    w.insert(\"active\",activeIds.contains(id.toULongLong()));\n    w.insert(\"low_region\",vmRegionAt02422(low));\n    w.insert(\"high_region\",vmRegionAt02422(high-1));\n    result.append(w);\n  }\n  return QJsonObject{{\"trace_events\",traceEvents},{\"worker_count\",result.size()},\n    {\"workers\",result},{\"scheduler_events\",schedulerEvents}};\n}\n#endif"

def sha(p):
 h=hashlib.sha256()
 with pathlib.Path(p).open("rb") as f:
  for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
 return h.hexdigest()
def dump(p,x):
 pathlib.Path(p).write_text(json.dumps(x,indent=2,sort_keys=True)+"\n",encoding="utf-8",newline="\n")
def git(*a,cwd=ROOT):
 return subprocess.check_output(["git",*map(str,a)],cwd=cwd,text=True,timeout=60).strip()
def runlog(a,env,log,timeout):
 with pathlib.Path(log).open("wb") as f:
  p=subprocess.run(list(map(str,a)),cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,check=False,timeout=timeout)
 if p.returncode:raise RuntimeError(f"Command failed ({p.returncode}): {' '.join(map(str,a))}; log={log}")
def check_repository(evidence):
 head=git("rev-parse","HEAD");parent=git("rev-parse","HEAD^")
 branch=os.environ.get("GITHUB_REF_NAME","")
 changed=set(git("diff-tree","--no-commit-id","--name-only","-r","HEAD").splitlines())
 r={"checkout":head,"github_sha":os.environ.get("GITHUB_SHA",""),"branch":branch,
    "parent":parent,"changed_files":sorted(changed)}
 dump(evidence/"git_provenance.json",r)
 if head!=r["github_sha"] or branch!=EXPECTED_BRANCH or parent!=EXPECTED_PARENT or changed!=EXPECTED_FILES:
  raise RuntimeError("Unexpected checkout, branch, parent or diagnostic file scope")
def preflight(evidence):
 evidence.mkdir(parents=True,exist_ok=True)
 if sys.platform!="darwin" or platform.machine().lower() not in ("arm64","aarch64"):
  raise RuntimeError("Native macOS ARM64 runner required")
 names=("clang","malloc_history","sw_vers","xcodebuild","xcrun","dsymutil","dwarfdump","nm","lipo")
 tools={n:shutil.which(n) for n in names}
 if any(not v for v in tools.values()):raise RuntimeError("Required native tool missing")
 sdk=subprocess.check_output(["xcrun","--sdk","macosx","--show-sdk-path"],text=True).strip()
 version=subprocess.check_output(["xcrun","--sdk","macosx","--show-sdk-version"],text=True).strip()
 header=pathlib.Path(sdk)/"usr/include/malloc/malloc.h"
 if not header.is_file():raise RuntimeError("Apple malloc SDK header missing")
 check_repository(evidence)
 dump(evidence/"toolchain.json",{
  "status":"PREFLIGHT_PASS","platform":sys.platform,"machine":platform.machine(),
  "sw_vers":subprocess.check_output(["sw_vers"],text=True).strip(),
  "xcodebuild":subprocess.check_output(["xcodebuild","-version"],text=True).strip(),
  "clang":subprocess.check_output([tools["clang"],"--version"],text=True).splitlines()[0],
  "sdk_path":sdk,"sdk_version":version,"malloc_header":str(header),
  "malloc_header_sha256":sha(header),"tools":tools,
  "malloc_logging":"MallocStackLoggingNoCompact=1 only",
  "candidate":FIX,"candidate_tree_expected":TREE,
 })
 return tools
def env_no_compact(src):
 e=dict(src);e.pop("MallocStackLogging",None);e.pop("MallocStackLoggingNoCompact",None)
 e["MallocStackLoggingNoCompact"]="1"
 return e
def instrument_source(path):
 s=path.read_text(encoding="utf-8")
 def rep(a,b):
  nonlocal s
  if s.count(a)!=1:raise RuntimeError("Source anchor mismatch: "+a[:90])
  s=s.replace(a,b)
 rep("#include <utility>","#include <utility>\n#ifdef SPARAMVIEW_02422_DIAGNOSTICS\n#include <pthread.h>\n#include <mutex>\n#include <chrono>\n#include <cstdlib>\n#include <cstdint>\n#include <QFile>\n#include <QJsonDocument>\n#include <QJsonObject>\n#endif")
 rep("namespace si::gui {\nnamespace {\n","namespace si::gui {\nnamespace {\n"+WORKER_TRACE_SOURCE+"\n")
 rep("AsyncScheduler::~AsyncScheduler() {\n  invalidate();",
     "AsyncScheduler::~AsyncScheduler() {\n#ifdef SPARAMVIEW_02422_DIAGNOSTICS\n  trace02422(\"scheduler_dtor_begin\",0,Feature::Ild,&pool_);\n#endif\n  invalidate();")
 rep("  pool_.waitForDone();\n}\nquint64 AsyncScheduler::submit",
     "  pool_.waitForDone();\n#ifdef SPARAMVIEW_02422_DIAGNOSTICS\n  trace02422(\"scheduler_dtor_after_wait\",0,Feature::Ild,&pool_);\n#endif\n}\nquint64 AsyncScheduler::submit")
 rep("[work = std::move(work), cancelled = ticket->cancelled,\n         progress = ticket->progress]() -> WorkOutcome {\n          try {",
     "[work = std::move(work), cancelled = ticket->cancelled,\n"
     "         progress = ticket->progress, pool = &pool_, jobId = id, feature]() -> WorkOutcome {\n"
     "#ifdef SPARAMVIEW_02422_DIAGNOSTICS\n          WorkerTrace02422 workerTrace(jobId,feature,pool);\n"
     "#endif\n          try {")
 path.write_text(s,encoding="utf-8",newline="\n")
def instrument_harness(out):
 generated=base.harness(out)
 s=generated.read_text(encoding="utf-8")
 def rep(a,b):
  nonlocal s
  if s.count(a)!=1:raise RuntimeError("Harness anchor mismatch: "+a[:100])
  s=s.replace(a,b)
 rep("#include <mach/mach.h>","#include <mach/mach.h>\n#include <mach/mach_vm.h>\n#include <mach/thread_info.h>\n#include <QHash>\n#include <QStringList>")
 rep("#endif\nstatic QJsonArray modules(){","#endif\n"+ADDRESS_HELPERS+"\nstatic QJsonArray modules(){")
 rep('  j["workers"]=w?w->analysisWindows->scheduler().inFlight():0;\n#ifndef _WIN32\n',
     '  j["workers"]=w?w->analysisWindows->scheduler().inFlight():0;\n#ifndef _WIN32\n'
     '  const bool detailed=(phase=="reset2"&&(cycle==8||cycle==18||cycle==28)) ||\n'
     '    phase=="idle15" || phase=="idle35" || phase=="idle65" || phase=="shutdown";\n'
     '  if(detailed){auto ti=threadInventory02422();j["thread_inventory"]=ti.json;\n'
     '    j["worker_stack_state"]=workerStackState02422(ti.ids);\n'
     '    j["address_index"]=addressIndexSnapshot02422();}\n')
 rep('if((phase=="reset2"&&(cycle==8||cycle==18||cycle==28||cycle==38||cycle==48))||phase=="shutdown"){',
     'if((phase=="reset2"&&(cycle==8||cycle==18||cycle==28))||phase=="idle15"||phase=="idle35"||phase=="idle65"||phase=="shutdown"){')
 rep('const QByteArray prefix=(QFileInfo(f.fileName()).absolutePath()+"/checkpoint-"+QString::number(cycle)).toLocal8Bit();',
     'const QByteArray prefix=(QFileInfo(f.fileName()).absolutePath()+"/checkpoint-"+phase+"-"+QString::number(cycle)).toLocal8Bit();')
 rep('if(i==48){finished=true;tick.stop();QCoreApplication::quit();}\n       else{++i;next(1);}break;',
     'if(i==28){next(10);}else{++i;next(1);}break;\n'
     '      case 10:\n       if(phaseClock.elapsed()<15000)return;\n'
     '       sample(raw,i,"idle15",&w);next(11);break;\n'
     '      case 11:\n       if(phaseClock.elapsed()<20000)return;\n'
     '       sample(raw,i,"idle35",&w);next(12);break;\n'
     '      case 12:\n       if(phaseClock.elapsed()<30000)return;\n'
     '       sample(raw,i,"idle65",&w);finished=true;tick.stop();QCoreApplication::quit();break;')
 rep('sample(raw,49,"shutdown",nullptr)','sample(raw,29,"shutdown",nullptr)')
 rep('{"cycles",48}','{"cycles",28}')
 generated.write_text(s,encoding="utf-8",newline="\n")
 return generated
def read_rows(p):
 return [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines() if x.strip()]
def parse_ranges(row):
 idx=row.get("address_index")
 if not isinstance(idx,dict) or idx.get("overflow") or int(idx.get("stored_ranges",-1))!=len(idx.get("ranges",[])):
  raise RuntimeError("Incomplete address-indexed snapshot")
 result={};total=0
 for r in idx["ranges"]:
  a=int(r["address"],16);size=int(r["size"])
  if a in result:raise RuntimeError("Duplicate live range address")
  result[a]={"size":size,"zone":int(r["zone"])};total+=size
 if len(result)!=int(idx["total_ranges"]) or total!=int(idx["total_bytes"]):
  raise RuntimeError("Live range totals do not reconcile")
 zones=idx["zones"]
 if len(zones)!=int(idx["zone_count"]) or any(int(z["status"])!=0 for z in zones):
  raise RuntimeError("Malloc zone enumeration incomplete")
 if sum(int(z["ranges"]) for z in zones)!=len(result) or sum(int(z["bytes"]) for z in zones)!=total:
  raise RuntimeError("Per-zone address index mismatch")
 return result
def query_address(pid,address,label,evidence,tool):
 d=evidence/"application-address-history";d.mkdir(parents=True,exist_ok=True)
 stem=f"{label}-{address:x}"
 p=subprocess.run([tool,str(pid),f"0x{address:x}"],stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=30,check=False)
 (d/(stem+".stdout.txt")).write_bytes(p.stdout);(d/(stem+".stderr.txt")).write_bytes(p.stderr)
 if p.returncode:return {"address":hex(address),"label":label,"status":"QUERY_FAILED","returncode":p.returncode}
 try:blocks=generation.parse_event_blocks(p.stdout.decode("utf-8","replace"),address)
 except Exception as e:return {"address":hex(address),"label":label,"status":"NO_PARSEABLE_EVENTS","error":str(e)}
 kinds=[x["kind"] for x in blocks]
 return {"address":hex(address),"label":label,"status":"PARSED","events":kinds,
         "last_event":kinds[-1],"alloc_count":kinds.count("ALLOC"),"free_count":kinds.count("FREE"),
         "stack_excerpts":[[z.strip() for z in x["block"].splitlines() if z.strip()][:8] for x in blocks],
         "output_sha256":hashlib.sha256(p.stdout).hexdigest()}
def history_selection(pid,rows,evidence,tool):
 maps={}
 for cycle in (8,18,28):
  row=next((x for x in rows if x["cycle"]==cycle and x["phase"]=="reset2"),None)
  if row is None:raise RuntimeError("Missing cycle "+str(cycle)+" address snapshot")
  maps[cycle]=parse_ranges(row)
 a,b,c=maps[8],maps[18],maps[28]
 sa,sb,sc=set(a),set(b),set(c)
 groups=[
  ("persistent",sa&sb&sc,c,6),
  ("newly_persistent",(sb&sc)-sa,c,3),
  ("released",sa-sc,a,3),
 ]
 selected=[]
 for label,values,m,limit in groups:
  def rank(addr):
   size=m[addr]["size"]
   if 450000<=size<=700000:return (0,abs(size-573440),-size)
   return (1,-size,abs(size-573440))
  for addr in sorted(values,key=rank)[:limit]:
   if addr not in [x[0] for x in selected]:selected.append((addr,label))
 results=[]
 for addr,label in selected:results.append(query_address(pid,addr,label,evidence,tool))
 final=set(c)
 for r in results:
  addr=int(r["address"],16);expected="ALLOC" if addr in final else "FREE"
  r["expected_last_event"]=expected;r["reconciled"]=r.get("last_event")==expected
 summary={"cycle8_ranges":len(sa),"cycle18_ranges":len(sb),"cycle28_ranges":len(sc),
  "persistent_addresses":len(sa&sb&sc),"newly_persistent_addresses":len((sb&sc)-sa),
  "released_addresses":len(sa-sc),"selected_count":len(selected),
  "parsed_queries":sum(x["status"]=="PARSED" for x in results),
  "reconciled_queries":sum(bool(x["reconciled"]) for x in results),
  "queries":results,
  "interpretation":"Address history distinguishes generations and final ALLOC/FREE state; allocation stacks alone do not identify the retaining C++ owner."}
 dump(evidence/"application_address_history_summary.json",summary)
 return summary
def worker_summary(rows,trace):
 events=read_rows(trace)
 begins=[x for x in events if x.get("event")=="worker_begin"]
 ends=[x for x in events if x.get("event")=="worker_end"]
 jobs={}
 for e in begins:jobs.setdefault(str(e["job_id"]),{})["begin"]=e
 for e in ends:jobs.setdefault(str(e["job_id"]),{})["end"]=e
 errors=[]
 for job,pair in jobs.items():
  if "begin" not in pair or "end" not in pair:errors.append({"job":job,"missing":sorted({"begin","end"}-set(pair))})
  elif pair["begin"]["thread_id"]!=pair["end"]["thread_id"] or pair["begin"]["stack_low"]!=pair["end"]["stack_low"]:
   errors.append({"job":job,"reason":"thread/stack changed inside one job"})
 unique={}
 for e in begins:
  key=(e["thread_id"],e["stack_low"],e["stack_high"])
  unique[key]={"thread_id":e["thread_id"],"stack_low":e["stack_low"],"stack_high":e["stack_high"],
   "stack_size":int(e["stack_size"]),"pthread_name":e.get("pthread_name",""),
   "pool_expiry_ms":int(e["pool_expiry_ms"]),"pool_max":int(e["pool_max"])}
 phases={}
 for row in rows:
  state=row.get("worker_stack_state")
  if not state:continue
  phases[f'{row["phase"]}-{row["cycle"]}']={
   "thread_count":row["thread_inventory"]["enumerated_count"],
   "workers":[{"thread_id":w["thread_id"],"active":w["active"],
    "stack_size":int(w["stack_size"]),"low_mapped":w["low_region"]["mapped"],
    "high_mapped":w["high_region"]["mapped"]} for w in state["workers"]],
   "scheduler_events":[x.get("event") for x in state["scheduler_events"]]}
 return {"worker_begin_events":len(begins),"worker_end_events":len(ends),
  "unique_worker_count":len(unique),"unique_worker_stack_generations":list(unique.values()),
  "sum_unique_stack_bytes":sum(x["stack_size"] for x in unique.values()),
  "02420_reference_stack_delta_bytes":7454720,
  "sum_equals_02420_reference_delta":sum(x["stack_size"] for x in unique.values())==7454720,
  "jobs":len(jobs),"job_identity_errors":errors,
  "pool_expiry_values_ms":sorted({x["pool_expiry_ms"] for x in unique.values()}),
  "pool_max_values":sorted({x["pool_max"] for x in unique.values()}),
  "scheduler_events":[x.get("event") for x in events if str(x.get("event","")).startswith("scheduler_")],
  "phase_states":phases}
def native(sdk,evidence,tools):
 sdk=pathlib.Path(sdk).resolve();evidence=pathlib.Path(evidence).resolve()
 receipt=json.loads((evidence/"qt-security/release-sdk-receipt.json").read_text())
 if receipt.get("status")!="PINNED_RELEASE_SDK_UPSTREAM_TESTS_PASS" or receipt.get("target")!="macos-arm64" or receipt.get("qt_version")!="6.8.5" or receipt.get("patches")!=35:
  raise RuntimeError("Pinned Qt 6.8.5 ARM64 SDK receipt mismatch")
 if git("rev-parse",FIX+"^{tree}")!=TREE:raise RuntimeError("Exact candidate tree mismatch")
 fixture=evidence/"fixture.s4p";base.fixture(fixture);fixture_hash=sha(fixture)
 env=dict(os.environ)
 for k in list(env):
  if k.upper() in ("QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QML2_IMPORT_PATH","QT_QPA_PLATFORM","DYLD_LIBRARY_PATH","DYLD_FRAMEWORK_PATH"):env.pop(k)
 env["PATH"]=str(sdk/"bin")+os.pathsep+env.get("PATH","")
 env["QT_PLUGIN_PATH"]=str(sdk/"plugins");env["QT_QPA_PLATFORM"]="cocoa"
 env=env_no_compact(env)
 work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem22";work.mkdir(parents=True,exist_ok=True)
 src=work/"src";build=work/"build"
 generated=instrument_harness(evidence)
 git("worktree","add","--detach",src,FIX)
 try:
  if git("rev-parse","HEAD",cwd=src)!=FIX or git("rev-parse","HEAD^{tree}",cwd=src)!=TREE:raise RuntimeError("Wrong candidate worktree")
  instrument_source(src/"src/gui/analysis/analysis_windows.cpp")
  shutil.copyfile(generated,src/"tests/workspace_tests.cpp")
  changed=git("diff","--name-only",cwd=src).splitlines()
  if changed!=["src/gui/analysis/analysis_windows.cpp","tests/workspace_tests.cpp"]:raise RuntimeError("Temporary instrumentation scope drift")
  (evidence/"temporary-source-diff.patch").write_text(git("diff","--","src/gui/analysis/analysis_windows.cpp","tests/workspace_tests.cpp",cwd=src),encoding="utf-8")
  dump(evidence/"instrumented_source_receipt.json",{
   "candidate":FIX,"candidate_tree":TREE,"changed_files":changed,
   "analysis_windows_sha256":sha(src/"src/gui/analysis/analysis_windows.cpp"),
   "workspace_tests_sha256":sha(src/"tests/workspace_tests.cpp"),
   "generated_harness_sha256":sha(generated),"diagnostic_only":True,
   "compile_macro":"SPARAMVIEW_02422_DIAGNOSTICS"})
  cmake=["cmake","-S",src,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=RelWithDebInfo",
   "-DCMAKE_PREFIX_PATH="+str(sdk),"-DQt6_DIR="+str(sdk/"lib/cmake/Qt6"),
   "-DPython3_EXECUTABLE="+sys.executable,"-DCMAKE_OSX_ARCHITECTURES=arm64",
   "-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0","-DCMAKE_CXX_FLAGS=-DSPARAMVIEW_02422_DIAGNOSTICS"]
  runlog(cmake,env,evidence/"configure.log",300)
  runlog(["cmake","--build",build,"--target","si_workspace_tests","--parallel","2"],env,evidence/"build.log",1200)
  exe=build/"si_workspace_tests";base.machine(exe,"macos-arm64")
  dsym=pathlib.Path(str(exe)+".dSYM")
  runlog([tools["dsymutil"],exe,"-o",dsym],env,evidence/"dsymutil.log",90)
  eu=subprocess.check_output([tools["dwarfdump"],"--uuid",exe],text=True)
  du=subprocess.check_output([tools["dwarfdump"],"--uuid",dsym],text=True)
  uu=re.compile(r"UUID:\s*([0-9A-Fa-f-]+)")
  if not uu.findall(eu) or uu.findall(eu)!=uu.findall(du):raise RuntimeError("Executable/dSYM UUID mismatch")
  shutil.copyfile(exe,evidence/"si_workspace_tests_probe")
  dump(evidence/"binary_receipt.json",{"arch":subprocess.check_output([tools["lipo"],"-archs",exe],text=True).strip(),
   "executable_sha256":sha(exe),"uuid":uu.findall(eu)})
  d=evidence/"application";d.mkdir(parents=True,exist_ok=True)
  trace=evidence/"worker_trace.jsonl";env["SPARAMVIEW_02422_TRACE_PATH"]=str(trace)
  with (d/"execution.log").open("wb") as log:
   p=subprocess.Popen([str(exe),str(fixture),str(d),"event"],cwd=src,env=env,stdout=log,stderr=subprocess.STDOUT)
   try:
    for phase,cycle in CHECKPOINTS:
     marker=d/f"checkpoint-{phase}-{cycle}.ready";deadline=time.monotonic()+240
     while not marker.exists():
      if p.poll() is not None:raise RuntimeError(f"App exited before {phase}/{cycle}: {p.returncode}")
      if time.monotonic()>deadline:raise RuntimeError(f"Checkpoint timeout {phase}/{cycle}")
      time.sleep(.1)
     rows=read_rows(d/"raw.jsonl")
     if not rows or rows[-1].get("phase")!=phase or rows[-1].get("cycle")!=cycle:raise RuntimeError("Checkpoint/raw phase mismatch")
     if phase=="reset2" and cycle in (8,18,28):parse_ranges(rows[-1])
     if phase=="reset2" and cycle==28:history_selection(p.pid,rows,evidence,tools["malloc_history"])
     (d/f"checkpoint-{phase}-{cycle}.ack").touch(exist_ok=False)
    if p.wait(timeout=60)!=0:raise RuntimeError("Native application process failed")
   finally:
    if p.poll() is None:p.kill();p.wait(timeout=15)
  ident=json.loads((d/"identity.json").read_text());cleanup=json.loads((d/"cleanup.json").read_text())
  if ident.get("pid")!=p.pid or ident.get("qpa")!="cocoa" or ident.get("qt_version")!="6.8.5":raise RuntimeError("Application identity mismatch")
  if cleanup.get("cycles")!=28 or cleanup.get("mode")!="event" or not cleanup.get("session_removed"):raise RuntimeError("Application cleanup receipt mismatch")
  if sha(fixture)!=fixture_hash or cleanup.get("source_sha256")!=fixture_hash:raise RuntimeError("Touchstone fixture changed")
  if cleanup.get("project_sha256")!=sha(d/"fixture.siproject"):raise RuntimeError("Project hash mismatch")
  if pathlib.Path(ident["session"]).exists():raise RuntimeError("Cache session survived shutdown")
  runtime={}
  for m in ident["modules"]:
   q=pathlib.Path(m).resolve();runtime[q.relative_to(sdk).as_posix()]=sha(q)
  dump(evidence/"application_runtime_receipt.json",{"pid":ident["pid"],"qpa":ident["qpa"],
   "qt_version":ident["qt_version"],"session_removed":True,"fixture_sha256":fixture_hash,
   "project_sha256":sha(d/"fixture.siproject"),"runtime_module_sha256":runtime})
  if not trace.is_file() or trace.stat().st_size==0:raise RuntimeError("Worker lifecycle trace missing")
  rows=read_rows(d/"raw.jsonl")
  expected=[(0,"initial")]
  for i in range(1,29):expected.extend((i,x) for x in ("loaded","basic","advanced","closed","reset0","reset1","reset2"))
  expected.extend([(28,"idle15"),(28,"idle35"),(28,"idle65"),(29,"shutdown")])
  if [(x["cycle"],x["phase"]) for x in rows]!=expected:raise RuntimeError("Raw phase coverage mismatch")
  if any(x["warmup"]!=(1<=x["cycle"]<=8) for x in rows):raise RuntimeError("Warm-up classification mismatch")
  if any(x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers")) for x in rows):
   raise RuntimeError("Reset phase retained active application state")
  for row in rows:
   if row["phase"] in ("reset2","idle15","idle35","idle65","shutdown"):
    if not all(k in row for k in ("thread_inventory","worker_stack_state","address_index")):raise RuntimeError("Detailed snapshot missing")
    parse_ranges(row)
  workers=worker_summary(rows,trace)
  if workers["worker_begin_events"]==0 or workers["worker_begin_events"]!=workers["worker_end_events"]:raise RuntimeError("Worker begin/end coverage mismatch")
  if workers["job_identity_errors"]:raise RuntimeError("Worker job/stack identity mismatch")
  if workers["pool_expiry_values_ms"] and workers["pool_expiry_values_ms"]!=[30000]:raise RuntimeError("Observed QThreadPool expiry timeout differs from source")
  dump(evidence/"worker_lifecycle_summary.json",workers)
  hist=json.loads((evidence/"application_address_history_summary.json").read_text())
  dump(evidence/"application_validation.json",{
   "status":"DIAGNOSTIC_EVIDENCE_COMPLETE_NOT_MEM05_PASS",
   "checks":{"native_arm64_build":"PASS","worker_begin_end_trace":"PASS",
    "qthreadpool_configuration":"PASS","worker_stack_bounds_vm_region":"PASS",
    "address_indexed_malloc_ranges":"PASS","address_specific_malloc_history":"COLLECTED",
    "idle_expiry_and_shutdown_observation":"PASS","input_cache_runtime_integrity":"PASS",
    "temporary_instrumentation_scope":"PASS"},
   "address_history":{"selected":hist["selected_count"],"parsed":hist["parsed_queries"],
    "reconciled":hist["reconciled_queries"]},
   "limitations":["Diagnostic RelWithDebInfo binary, not packaged application.",
    "Instrumentation is temporary and not committed to product source.",
    "Worker stack VM regions and malloc allocations are distinct memory classes.",
    "Allocation stacks do not by themselves identify the retaining C++ owner.",
    "Twenty measured cycles do not replace the original 120-cycle NQ-06 protocol.",
    "Windows ARM64 residual and complete MEM-05 acceptance remain unresolved."]})
 finally:
  git("worktree","remove","--force",src)
def finalize(evidence):
 evidence=pathlib.Path(evidence);v=evidence/"application_validation.json"
 if not v.exists():dump(v,{"status":"BLOCKED_OR_NOT_RUN","checks":{},"failure":"Native application diagnostic did not produce a validation receipt."})
 archive=evidence/"024_22_Native_Application_Memory_Attribution_Evidence.zip"
 manifest={p.relative_to(evidence).as_posix():sha(p) for p in sorted(evidence.rglob("*"))
  if p.is_file() and p.name not in ("manifest.json",archive.name,"artifact_receipt.json")}
 dump(evidence/"manifest.json",manifest)
 with zipfile.ZipFile(archive,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for p in sorted(evidence.rglob("*")):
   if p.is_file() and p!=archive and p.name!="artifact_receipt.json":z.write(p,p.relative_to(evidence).as_posix())
 with zipfile.ZipFile(archive,"r") as z:
  bad=z.testzip()
  if bad:raise RuntimeError("Evidence ZIP CRC failure: "+bad)
  members=z.namelist()
 receipt={"zip":archive.name,"bytes":archive.stat().st_size,"sha256":sha(archive),
  "crc_test":"PASS","members":len(members),"manifest_sha256":sha(evidence/"manifest.json"),
  "validation_status":json.loads(v.read_text())["status"]}
 dump(evidence/"artifact_receipt.json",receipt)
 print(json.dumps(receipt,sort_keys=True),flush=True)
if __name__=="__main__":
 if len(sys.argv)<3:raise SystemExit("preflight|run|finalize OUTPUT_DIR")
 command=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
 if command=="preflight":preflight(out)
 elif command=="run":
  tools=json.loads((out/"toolchain.json").read_text())["tools"]
  native(pathlib.Path(sys.argv[2]),out,tools)
 elif command=="finalize":finalize(out)
 else:raise SystemExit("Unknown command")
