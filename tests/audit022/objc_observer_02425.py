"""024_25: bounded Objective-C observer trace, not ownership or leak proof."""
from cf_observer_02424 import *
import cf_observer_02424 as prev
BASE="268168f4a10ef4fc38521ecf13de10209cf32d27"
BRANCH="qualification/02425-native-objc-observer-lifetime"
FILES={"tests/audit022/objc_observer_02425.py",".github/workflows/qualification-02425-objc-observer.yml"}

def trace_read(p):
    rows=[];pending={};events=[];ambiguous=set();overlaps=set();active={}
    for i,r in enumerate(csv.reader(p.open()),1):
        if len(r)!=20 or int(r[0])!=i or int(r[17])!=0:raise ValueError("Trace sequence/loss")
        seq,clock,pid,tid=map(int,r[:4]);kind=r[4];call=int(r[5]);api=r[6]
        center,observer,name,obj,cb,caller,image,symbol=r[7:15]
        cycle=int(r[15]);phase=r[16];token,cls=r[18:]
        if rows and (clock<rows[-1]["clock"] or pid!=rows[0]["pid"]):raise ValueError("Clock/PID")
        row=dict(seq=seq,clock=clock,pid=pid,tid=tid,kind=kind,call=call,api=api,center=center,observer=observer,name=name,object=obj,callback=cb,caller=caller,image=image,symbol=symbol,cycle=cycle,phase=phase,token=token,observer_class=cls)
        rows.append(row)
        if kind=="M":
            if api!="MARK" or call!=0:raise ValueError("Marker")
        elif kind=="B":
            if call!=seq or token!="0" or api not in ("ADD","ADD_BLOCK","REMOVE","REMOVE_ALL"):raise ValueError("Begin")
            for other in pending.values():
                if other["center"]==center:
                    overlaps.update((call,other["call"]))
            pending[call]=row
        elif kind=="E":
            b=pending.pop(call,None)
            if b is None or any(b[k]!=row[k] for k in ("tid","api","center","observer","object","callback")):raise ValueError("Call pair")
            if api=="ADD_BLOCK":
                if token=="0" or observer!="0":raise ValueError("Missing block token")
            elif token!="0":raise ValueError("Unexpected token")
            ev=b;ev.update(end_seq=seq,token=token,token_class=cls)
            events.append(ev)
        else:raise ValueError("Unknown kind")
    if pending or not rows:raise ValueError("Incomplete trace")
    # A public removeObserver: call may delegate to the public named overload.
    # Count that pair as one logical operation only if exact nesting, thread,
    # arguments and the diagnostic wrapper's caller symbol all agree.
    delegated={}
    for child in events:
        if child["api"]!="REMOVE" or child["name"]!="-" or child["object"]!="0":continue
        if child["symbol"]!="remove_all".encode().hex() or child["image"] in ("-","!"):continue
        if not bytes.fromhex(child["image"]).decode(errors="replace").endswith("/observer.dylib"):continue
        parents=[e for e in events if e["api"]=="REMOVE_ALL" and e["tid"]==child["tid"] and e["center"]==child["center"] and e["observer"]==child["observer"] and e["seq"]<child["seq"]<child["end_seq"]<e["end_seq"]]
        if len(parents)==1:delegated[child["seq"]]=parents[0]["seq"]
    # Only disambiguate isolated one-to-one delegation; preserve all raw calls.
    delegated={k:v for k,v in delegated.items() if list(delegated.values()).count(v)==1}
    residual=set()
    for i,a in enumerate(events):
        for b in events[i+1:]:
            if a["center"]!=b["center"] or max(a["seq"],b["seq"])>=min(a["end_seq"],b["end_seq"]):continue
            if delegated.get(a["seq"])==b["seq"] or delegated.get(b["seq"])==a["seq"]:continue
            residual.update((a["seq"],b["seq"]))
    overlaps=residual
    for e in sorted(events,key=lambda x:x["end_seq"]):
        o=e["token"] if e["api"]=="ADD_BLOCK" else e["observer"]
        e["effective_observer"]=o
        if e["seq"] in delegated:
            e["delegated_to"]=delegated[e["seq"]]
            e["verdict"]="DELEGATED_REMOVE_NOT_COUNTED"
            continue
        key=(e["center"],o);k=key+(e["name"],e["object"],e["callback"],e["api"])
        if e["call"] in overlaps or e["name"]=="!" or e["callback"]=="!" or o=="0":ambiguous.add(key)
        if e["api"] in ("ADD","ADD_BLOCK"):
            if k in active:ambiguous.add(key)
            active[k]=e;e["verdict"]="OBSERVED_ADD"
        else:
            matches=[x for x in active if x[:2]==key and (e["api"]=="REMOVE_ALL" or ((e["name"]=="-" or x[2]==e["name"]) and (e["object"]=="0" or x[3]==e["object"])))]
            for x in matches:active.pop(x)
            e["matched"]=len(matches);e["verdict"]="OBSERVED_REMOVAL" if matches else "UNMATCHED_EVENT"
    for e in events:
        if (e["center"],e["effective_observer"]) in ambiguous:e["verdict"]="NOT_VERIFIED"
    return rows,events,[dict(registration=list(k),add_seq=b["seq"],status="NOT_VERIFIED" if k[:2] in ambiguous else "OBSERVED_ADD_WITHOUT_OBSERVED_REMOVAL") for k,b in active.items()],len(overlaps)

def control25(out):
    d=out/"observer-control";d.mkdir()
    source=pathlib.Path(__file__).with_suffix(".m");lib=d/"observer.dylib";exe=d/"control"
    flags=["clang","-std=c11","-arch","arm64","-mmacosx-version-min=12.0","-g","-O0","-fno-objc-arc","-fblocks","-Wall","-Wextra","-Werror","-Wno-deprecated-declarations"]
    runlog(flags+["-dynamiclib",source,"-framework","Foundation","-o",lib],os.environ,d/"library-build.log",60)
    runlog(flags+["-DCONTROL",source,"-framework","Foundation","-o",exe],os.environ,d/"control-build.log",60)
    machine(exe,"macos-arm64")
    runlog([exe],os.environ,d/"baseline.log",30)
    if "CALLBACK_LIFETIME_CONTROL_PASS" not in (d/"baseline.log").read_text():raise ValueError("Baseline callbacks/lifetime")
    trace=d/"observer.csv"
    runlog([exe],trace_env(os.environ,lib,trace),d/"callback.log",30)
    log=(d/"callback.log").read_text();m=re.search(r"(?m)^([0-9a-f]+),([0-9a-f]+),([0-9a-f]+)$",log)
    if not m or "CALLBACK_LIFETIME_CONTROL_PASS" not in log:raise ValueError("Instrumented callbacks/lifetime")
    rows,ev,remaining,overlap=trace_read(trace)
    # Public method nesting can occur; retain evidence but fail closed if the
    # controlled explicit operation sequence is not unambiguously recovered.
    def ops(o):return [(e["api"],e["name"],e.get("matched")) for e in sorted(ev,key=lambda x:x["seq"]) if e["effective_observer"]==o and "delegated_to" not in e]
    a="SPV25-A".encode().hex();b="SPV25-B".encode().hex()
    if any(e["callback"]!="notice:".encode().hex() for e in ev if e["api"]=="ADD" and e["effective_observer"] in (m[1],m[2])):raise ValueError("Selector encoding control")
    if ops(m[1])!=[("ADD",a,None),("ADD",b,None),("REMOVE",a,1),("REMOVE_ALL","-",1)] or ops(m[2])!=[("ADD",a,None),("REMOVE_ALL","-",1)] or ops(m[3])!=[("ADD_BLOCK",a,None),("REMOVE_ALL","-",1)] or any(e['verdict']=='NOT_VERIFIED' for e in ev if e['effective_observer'] in (m[1],m[2],m[3])) or any(r['registration'][1] in (m[1],m[2],m[3]) for r in remaining):raise ValueError("Control event correspondence")
    if [(r["cycle"],r["phase"]) for r in rows if r["kind"]=="M"]!=[(0,"control-start"),(1,"control-retained"),(2,"control-end")]:raise ValueError("Control markers")
    retained=next(r["seq"] for r in rows if r["kind"]=="M" and r["cycle"]==1)
    bops=[e for e in ev if e["effective_observer"]==m[2] and "delegated_to" not in e]
    if not bops[0]["end_seq"]<retained<bops[1]["seq"]:raise ValueError("Retained control")
    dump(d/"receipt.json",dict(status="CONTROL_PASS",events=ev,remaining=remaining,library_sha256=sha(lib),exe_sha256=sha(exe),scope="observable callback and deallocation controls, not zero instrumentation effect"))

def capture25(pid,d,cycle):
    rr=read_ranges(d/f"checkpoint-{cycle}.ranges");r=unique(rr)
    state=d/"selection.json";picks=json.loads(state.read_text()) if state.exists() else []
    if cycle==8:picks=sorted(r,key=lambda a:(abs(r[a][1]-13312),a))[:2]
    elif cycle==18:
        prior=unique(read_ranges(d/"checkpoint-8.ranges"))
        picks+=sorted((a for a in r if a not in picks and prior.get(a)!=r[a]),key=lambda a:(abs(r[a][1]-13312),a))[:1]
    if len(picks)>3:raise ValueError("Sample cap")
    dump(state,picks);result={}
    for a in picks:
        try:result[str(a)]={"events":gen.history_query(pid,a,str(cycle),f"{a:x}",d,"malloc_history"),"live":r.get(a),"status":"CAPTURED"}
        except (RuntimeError,subprocess.TimeoutExpired) as e:result[str(a)]={"status":"NOT_VERIFIED","reason":str(e),"live":r.get(a)}
    dump(d/f"events-{cycle}.json",result)

def reconcile25(out):
    prev.reconcile24_original(out)
    register=json.loads((out/"observer-allocation-register.json").read_text())
    for x in register:
        d=out/x["mode"];rows,events,_,_=trace_read(d/"observer.csv")
        address=int(x["address"],16)
        x["exact_observer_address_events"]=[e["seq"] for e in events if int(e["effective_observer"],16)==address]
        x["exact_center_address_events"]=[e["seq"] for e in events if int(e["center"],16)==address]
        x["observer_allocation_link"]="NOT_VERIFIED" # numerical address match is not generation or retaining ownership
    dump(out/"observer-allocation-register.json",register)
    summary=json.loads((out/"summary.json").read_text())
    for mode in ("event","idle"):
        d=out/mode;rows,events,remaining,overlap=trace_read(d/"observer.csv")
        s=summary["modes"][mode]
        s["api_counts"]={api:sum(e["api"]==api for e in events) for api in ("ADD","ADD_BLOCK","REMOVE","REMOVE_ALL")}
        s["viewbridge_direct_caller_events"]=[e["seq"] for e in events if e["image"] not in ("-","!") and re.search(r"ViewBridge|NSRemoteView",bytes.fromhex(e["image"]).decode(errors="replace"),re.I)]
        s["remaining_observed"]=len(remaining)
        s["delegated_remove_calls"]=sum("delegated_to" in e for e in events)
    summary["limitations"]=["Public NSNotificationCenter base-class methods only; subclass overrides/private paths and automatic deregistration may escape trace","No strong observer/token references in tracer; observable callback/deallocation control is not proof of zero perturbation","Immediate caller and exact pointer equality do not prove generation or retaining ownership","No direct retaining link established","Basic+ILD only; non-atomic snapshots and instrumentation effects"]
    dump(out/"summary.json",summary)

if __name__=="__main__":
    prev.BASE=BASE;prev.BRANCH=BRANCH;prev.FILES=FILES
    prev.trace_read=trace_read;prev.capture_checkpoint=capture25
    prev.reconcile24_original=prev.reconcile24;prev.reconcile24=reconcile25
    cmd=sys.argv[1];out=pathlib.Path(sys.argv[-1]).resolve()
    if cmd=="preflight":
        out.mkdir(parents=True,exist_ok=True);prev.preflight(out)
    elif cmd=="control":
        control25(out)
        gen.EXPECTED_BRANCH=BRANCH;gen.EXPECTED_PARENT=BASE;gen.EXPECTED_FILES=FILES
        gen.control(out/"generation-control")
    elif cmd=="run":
        gen.preflight(out/"native-tools")
        if json.loads((out/"observer-control/receipt.json").read_text())["status"]!="CONTROL_PASS" or json.loads((out/"generation-control/validation.json").read_text())["status"]!="CONTROL_QUALIFIED":raise ValueError("Control gate")
        prev.native(pathlib.Path(sys.argv[2]),out)
    elif cmd=="manifest":manifest(out)
    else:raise SystemExit("preflight|control|run SDK OUTPUT|manifest OUTPUT")
