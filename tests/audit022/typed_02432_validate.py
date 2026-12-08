"""Independent validator of native raw 024_32 events. No producer imports."""
import csv, pathlib, re, sys
root=pathlib.Path(sys.argv[1])
def load(name):
    with (root/name).open(newline="") as f:
        return [{k:int(v) for k,v in r.items()} for r in csv.DictReader(f)]
def require(condition,msg):
    if not condition: raise ValueError(msg)
def validate(rows):
    live={}; gens=set(); previous=0; last_tick=0
    for r in rows:
        seq,tick,gen,kind,ptr,val=(r[k] for k in ("seq","ticks","gen","kind","ptr","value"))
        require(seq==previous+1 and tick>=last_tick,"sequence/time")
        previous,last_tick=seq,tick
        if kind==1:
            require(ptr and ptr not in live and gen==seq and gen not in gens and val>0,"allocation")
            live[ptr]=[gen,1];gens.add(gen)
        elif kind in (2,3,4):
            require(ptr in live and live[ptr][0]==gen,"unknown generation")
            if kind==4:
                require(live[ptr][1]==0,"free with references");del live[ptr]
            else:
                count=live[ptr][1]+(1 if kind==2 else -1)
                require(count>=0 and val==count,"ref count")
                live[ptr][1]=count
        elif kind==5:
            require((not ptr and gen==0) or (ptr in live and live[ptr][0]==gen),"observation")
        else: raise ValueError("unknown event")
    require(not live,"unreleased allocation")
def rejected(rows):
    try: validate(rows)
    except ValueError:return True
    return False
normal=load("normal.csv")
validate(normal)
# Independent case-specific expected event sequences and observed reference relations.
patterns={1:[1,5,3,4,5],2:[1,2,5,5,3,3,4],
          3:[1,2,5,5,1,3,5,5,3,4,3,4],
          4:[1,2,3,5,5,3,4,5],5:[1,3,4,1,3,4],
          6:[1,2,3,5,5,3,4,5]}
for n,p in patterns.items():
    r=[x for x in normal if x["scenario"]==n]
    require([x["kind"] for x in r]==p,f"case {n} event pattern")
    obs=[x["gen"] for x in r if x["kind"]==5]
    if n==1: require(obs[0]>0 and obs[1]==0,"clear")
    if n==2: require(obs[0]==obs[1]>0,"share")
    if n==3: require(obs[0]==obs[1]==obs[2]>0 and obs[3]>0 and obs[3]!=obs[2],"detach")
    if n==4: require(obs[0]==obs[2]==0 and obs[1]>0,"remove")
    if n==5: require(r[0]["ptr"]==r[3]["ptr"] and r[0]["gen"]!=r[3]["gen"],"reuse fixture")
    if n==6: require(obs[0]>0 and obs[1]==obs[2]==0,"last reference")
    print(f"TC32-{n:02d} PASS")
require(set(x["scenario"] for x in normal)==set(patterns),"unexpected scenario")
log=(root/"control.log").read_text()
def receipt(file):
    m=re.search(re.escape(file)+r" attempted=(\d+) written=(\d+) dropped=(\d+)",log)
    require(m is not None,"missing receipt")
    return tuple(map(int,m.groups()))
require(receipt("normal.csv")== (len(normal),len(normal),0),"normal loss")
overflow=load("overflow.csv")
require(receipt("overflow.csv")== (3,2,1) and len(overflow)==2,"overflow not detected")
print("TC32-07 PASS (rejected via receipt)")
invalid=load("invalid.csv")
require(rejected(invalid),"invalid generation not rejected")
require(rejected(normal[:1]+normal),"duplicate not rejected")
require(rejected(normal[:2]+normal[3:]),"gap not rejected")
require(rejected(normal[:2]+[normal[3],normal[2]]+normal[4:]),"out of order not rejected")
print("TC32-08 PASS")
print("CONTROL TYPE ONLY; reuse fixture only; no QRenderRule or product owner verdict")
