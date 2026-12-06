"""024_22 bounded address evidence on the real candidate GUI test entrypoint."""
from allocation_attribution_02420 import *
import allocation_generation_02421 as gen
import collections
POINTS=(8,28,29)
CPP="\n// 024_22: allocation-free recorder callback, bounded static storage.\nstruct AddressRange22 { uint64_t zone,address,size; };\nstatic AddressRange22 ranges22[262144];\nstruct RangeState22 { uint64_t zone; size_t used; bool overflow; };\nstatic void addressRanges22(task_t,void *opaque,unsigned type,vm_range_t *r,unsigned count){\n if(!(type&MALLOC_PTR_IN_USE_RANGE_TYPE))return;\n auto &s=*static_cast<RangeState22*>(opaque);\n for(unsigned i=0;i<count;++i){\n  if(s.used>=sizeof(ranges22)/sizeof(ranges22[0])){s.overflow=true;return;}\n  ranges22[s.used++]={s.zone,uint64_t(r[i].address),uint64_t(r[i].size)};\n }\n}\nstatic void addressSnapshot22(const QString &prefix,MainWindow *w){\n // Capture direct QObject parent relationships separately; no retained pointer ownership.\n {\n  FILE *o=std::fopen((prefix+\".objects\").toLocal8Bit().constData(),\"w\");check(o,\"QObject receipt open\");\n  auto recordObject=[&](QObject *p){\n   check(std::fprintf(o,\"%llx,%llx,%s\\n\",(unsigned long long)(uintptr_t)p,\n    (unsigned long long)(uintptr_t)p->parent(),p->metaObject()->className())>0,\"QObject receipt write\");\n  };\n  if(w){recordObject(w);for(auto *p:w->findChildren<QObject*>())recordObject(p);}\n  check(std::fclose(o)==0,\"QObject receipt close\");\n }\n vm_address_t *addresses=nullptr;unsigned count=0;\n check(malloc_get_all_zones(mach_task_self(),localReader,&addresses,&count)==KERN_SUCCESS&&addresses&&count>0&&count<=128,\"Address zone inventory\");\n vm_address_t stable[128]{};for(unsigned i=0;i<count;++i)stable[i]=addresses[i];\n RangeState22 state{};size_t starts[128]{},ends[128]{};int status[128]{};\n QElapsedTimer timer;timer.start();\n for(unsigned i=0;i<count;++i){\n  auto *z=reinterpret_cast<malloc_zone_t*>(stable[i]);check(z&&z->introspect&&z->introspect->enumerator,\"Missing enumerator\");\n  state.zone=uint64_t(stable[i]);starts[i]=state.used;\n  status[i]=z->introspect->enumerator(mach_task_self(),&state,MALLOC_PTR_IN_USE_RANGE_TYPE,stable[i],localReader,addressRanges22);\n  ends[i]=state.used;\n  check(status[i]==KERN_SUCCESS&&!state.overflow,\"Address enumeration incomplete\");\n }\n auto elapsed=timer.nsecsElapsed();\n FILE *f=std::fopen((prefix+\".ranges\").toLocal8Bit().constData(),\"w\");check(f,\"Address receipt open\");\n check(std::fprintf(f,\"S,%u,%zu,%lld\\n\",count,state.used,(long long)elapsed)>0,\"Address summary\");\n for(unsigned i=0;i<count;++i){\n  uint64_t total=0;\n  for(size_t n=starts[i];n<ends[i];++n)total+=ranges22[n].size;\n  check(std::fprintf(f,\"Z,%llx,%d,%zu,%llu\\n\",(unsigned long long)stable[i],status[i],ends[i]-starts[i],(unsigned long long)total)>0,\"Address zone write\");\n }\n for(size_t i=0;i<state.used;++i){\n  const auto &r=ranges22[i];\n  check(std::fprintf(f,\"R,%llx,%llx,%llu\\n\",(unsigned long long)r.zone,(unsigned long long)r.address,(unsigned long long)r.size)>0,\"Address range write\");\n }\n check(std::fclose(f)==0,\"Address receipt close\");\n}\n"
def env_logged(env):
    e=dict(env);e.pop("MallocStackLogging",None);e["MallocStackLoggingNoCompact"]="1";return e
def harness(out):
    s=BASE_HARNESS.read_text()
    def replace(a,b):
        nonlocal s
        if s.count(a)!=1:raise ValueError("Harness anchor changed: "+a)
        s=s.replace(a,b)
    replace("cycle>=1&&cycle<=2","cycle>=1&&cycle<=8")
    replace("cycle==3||cycle==22||cycle==42||cycle==62||cycle==82||cycle==102||cycle==122","cycle==8||cycle==28")
    replace("zoneSnapshot(cycle==3||cycle==122)","zoneSnapshot(true)")
    replace("struct WorkspaceProbe{",CPP+"\nstruct WorkspaceProbe{")
    replace('check(f.write(b)==b.size()&&f.flush(),"Sample write");','''check(f.write(b)==b.size()&&f.flush(),"Sample write");
#ifndef _WIN32
  if((phase=="reset2"&&(cycle==8||cycle==28))||phase=="shutdown"){
   const QString p=QFileInfo(f.fileName()).absolutePath()+"/checkpoint-"+QString::number(cycle);
   addressSnapshot22(p,w);
   const QByteArray ready=(p+".ready").toLocal8Bit(),ack=(p+".ack").toLocal8Bit();
   FILE *marker=std::fopen(ready.constData(),"w");check(marker,"Checkpoint marker");check(std::fclose(marker)==0,"Checkpoint close");
   for(int attempt=0;access(ack.constData(),F_OK)!=0;++attempt){check(attempt<3000,"Checkpoint timeout");usleep(100000);}
  }
#endif''')
    replace("if(i==122)","if(i==28)")
    replace('sample(raw,123,"shutdown",nullptr)','sample(raw,29,"shutdown",nullptr)')
    replace('{"cycles",122}','{"cycles",28}')
    p=out/"generated_workspace_tests.cpp";p.write_text(s);return p
def read_ranges(p):
    lines=p.read_text().splitlines()
    tag,nz,nr,ns=lines[0].split(",")
    if tag!="S" or int(nz)<1 or int(nr)<1 or int(ns)<0:raise ValueError("Snapshot header")
    zones={}; rows={}; counts=collections.Counter(); sizes=collections.Counter()
    for line in lines[1:]:
        f=line.split(",")
        if f[0]=="Z" and len(f)==5:
            z=int(f[1],16)
            if z in zones or int(f[2])!=0:raise ValueError("Invalid zone")
            zones[z]=(int(f[3]),int(f[4]))
        elif f[0]=="R" and len(f)==4:
            z,a,n=int(f[1],16),int(f[2],16),int(f[3])
            if (z,a) in rows or not a or n<=0:raise ValueError("Invalid or duplicate range")
            rows[z,a]=n;counts[z]+=1;sizes[z]+=n
        else:raise ValueError("Invalid snapshot row")
    if len(zones)!=int(nz) or len(rows)!=int(nr) or set(counts)-set(zones) or any((counts[z],sizes[z])!=v for z,v in zones.items()):raise ValueError("Zone totals")
    return rows
def objects(p):
    result={}
    for line in p.read_text().splitlines():
        a,b,cls=line.split(",",2);a=int(a,16);b=int(b,16)
        if a in result:raise ValueError("Duplicate QObject")
        result[a]=(b,cls)
    return result
def unique(rows):
    c=collections.Counter(a for z,a in rows)
    return {a:(z,n) for (z,a),n in rows.items() if c[a]==1}
def selected(d):
    return json.loads((d/"selection.json").read_text())
def capture_checkpoint(pid,d,cycle):
    p=d/f"checkpoint-{cycle}"
    raw=read_ranges(p.with_suffix(".ranges"));r=unique(raw)
    if cycle==8:
        # One address known live at P0, chosen deterministically.
        picks=sorted(r,key=lambda a:(-r[a][1],a))[:1]
        dump(d/"selection.json",picks)
    elif cycle==28:
        a=unique(read_ranges(d/"checkpoint-8.ranges"));picks=selected(d)
        groups=[sorted((x for x in r if x not in a),key=lambda x:(-r[x][1],x))[:3],
                sorted((x for x in a if x not in r),key=lambda x:(-a[x][1],x))[:1],
                sorted((x for x in r if x in a and r[x]==a[x] and x not in picks),key=lambda x:(-r[x][1],x))[:1]]
        for g in groups:
            for x in g:
                if x not in picks:picks.append(x)
        dump(d/"selection.json",picks)
    else:picks=selected(d)
    if len(picks)>6:raise ValueError("Sample cap")
    result={}
    for a in picks:
        try:
            ev=gen.history_query(pid,a,str(cycle),f"{a:x}",d,"malloc_history")
            result[str(a)]={"events":ev,"live":r.get(a),"status":"CAPTURED"}
        except (RuntimeError,subprocess.TimeoutExpired) as e:
            result[str(a)]={"status":"NOT_VERIFIED","reason":str(e),"live":r.get(a)}
    dump(d/f"events-{cycle}.json",result)
def seq(rec):
    if not rec or rec.get("status")!="CAPTURED":return None
    return [(e["kind"],e["block"].splitlines()[0].strip()) for e in rec["events"]]
def valid_seq(s):
    return bool(s) and s[0][0]=="ALLOC" and all(a[0]!=b[0] for a,b in zip(s,s[1:]))
def transition(before,after,live0,live1):
    a,b=seq(before),seq(after)
    if not valid_seq(a) or not valid_seq(b) or b[:len(a)]!=a:return "NOT_VERIFIED"
    if (a[-1][0]=="ALLOC")!=live0 or (b[-1][0]=="ALLOC")!=live1:return "NOT_VERIFIED"
    if live0 and live1:return "SAME_GENERATION" if a==b else "REUSED_ADDRESS"
    if live0 and not live1:return "CONFIRMED_RELEASED"
    if not live0 and live1:return "NEW_GENERATION"
    return "ABSENT_AT_BOTH"
def owner(addr,objects):
    if addr not in objects:return "UNATTRIBUTED"
    seen=set();x=addr
    while x in objects and x not in seen:
        seen.add(x);p,cls=objects[x]
        if cls=="MainWindow":return "APPLICATION_QOBJECT_PARENT_CHAIN"
        if not p:break
        x=p
    return "QOBJECT_MATCH_PARENT_CHAIN_NOT_ESTABLISHED"
def reconcile22(out):
    result={};matrix=[]
    for mode in ("event","idle"):
        d=out/mode
        raw=[json.loads(s) for s in (d/"raw.jsonl").read_text().splitlines()]
        expected=[(0,"initial")]+[(i,p) for i in range(1,29) for p in PHASES]+[(29,"shutdown")]
        if [(x["cycle"],x["phase"]) for x in raw]!=expected or len({x["pid"] for x in raw})!=1:raise ValueError("Raw phase coverage")
        if any(x["warmup"]!=(1<=x["cycle"]<=8) or (x["phase"].startswith("reset") and any(x[k] for k in ("revisions","results","workers"))) for x in raw):raise ValueError("Raw state")
        allrows=[read_ranges(d/f"checkpoint-{i}.ranges") for i in POINTS]
        a,b,c=map(unique,allrows)
        events=[json.loads((d/f"events-{i}.json").read_text()) for i in POINTS]
        own=[objects(d/f"checkpoint-{i}.objects") for i in POINTS]
        picks=selected(d)
        if len(picks)>6 or len(set(picks))!=len(picks):raise ValueError("Sample cap")
        for x in picks:
            rec=[v.get(str(x)) for v in events];live=[x in u for u in (a,b,c)]
            # Absence from unique map is not absence if address is ambiguous.
            ambiguous=any(x not in u and any(addr==x for z,addr in rr) for u,rr in zip((a,b,c),allrows))
            valid=[valid_seq(seq(r)) and (seq(r)[-1][0]=="ALLOC")==l for r,l in zip(rec,live)]
            row=dict(mode=mode,address=hex(x),sizes=[u.get(x,(0,0))[1] for u in (a,b,c)],
                     p0_p1="NOT_VERIFIED" if ambiguous else transition(rec[0],rec[1],live[0],live[1]),
                     p1_p2="NOT_VERIFIED" if ambiguous else transition(rec[1],rec[2],live[1],live[2]),
                     p1_ownership=owner(x,own[1]) if valid[1] and live[1] and not ambiguous else "UNATTRIBUTED",
                     p2_ownership=owner(x,own[2]) if valid[2] and live[2] and not ambiguous else "UNATTRIBUTED",
                     history_status=[r.get("status") if r else "NOT_QUERIED" for r in rec])
            matrix.append(row)
        gross=sum(n for (z,x),n in allrows[1].items() if (z,x) not in allrows[0] or allrows[0][z,x]!=n)
        sampled=sum(n for x,(z,n) in b.items() if x in picks and ((z,x) not in allrows[0] or allrows[0][z,x]!=n))
        result[mode]=dict(ranges=[len(rr) for rr in allrows],bytes=[sum(rr.values()) for rr in allrows],
                          positive_address_size_change_bytes=gross,sampled_positive_bytes=sampled,
                          sample_count=len(picks),phase_rows=len(raw),metrics=[x for x in raw if (x["cycle"],x["phase"]) in [(8,"reset2"),(28,"reset2"),(29,"shutdown")]])
    dump(out/"ownership-register.json",matrix)
    dump(out/"summary.json",dict(status="DIAGNOSTIC_ONLY_NOT_MEM05_OR_NQ06_PASS",modes=result,
         limitations=["Basic and ILD only, same as 024_20; ICN and Eye not exercised",
                      "Non-atomic snapshots; address matches not generation proofs; no cache boundedness claim",
                      "Unqueried addresses not attributed; VM_ALLOC not counted as heap ALLOC",
                      "QObject parent evidence is not general heap reference graph; no leak verdict",
                      "P0 histories only for one preselected address per mode; P1/P2 samples at most 6 per mode"]))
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
    work=pathlib.Path(os.environ["RUNNER_TEMP"])/"mem22";work.mkdir();src=work/"src";build=work/"build"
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
                        # 20 measured cycles each contain a 15-second settle plus phase overhead.
                        # Keep the original workflow/job caps and distinguish timeout from process exit.
                        budget={8:300,28:720,29:120}[cycle]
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
        reconcile22(out)
    finally:git("worktree","remove","--force",str(src))

if __name__=="__main__":
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="run":
        gen.preflight(out/"native-tools")
        native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("run SDK OUTPUT | manifest OUTPUT")
