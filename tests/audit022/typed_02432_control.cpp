// 024_32 native diagnostic-only control; no QtWidgets or product runtime.
#include <QtCore/QHash>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mach/mach_time.h>
#include <pthread.h>

struct Q32Key {
    int value;
    friend bool operator==(Q32Key a,Q32Key b) noexcept {return a.value==b.value;}
    friend size_t qHash(Q32Key k,size_t seed=0) noexcept {return ::qHash(k.value,seed);}
};
using H=QHash<Q32Key,int>;
struct Event {uint64_t seq,ticks,tid,gen; int scenario,kind; uintptr_t ptr; size_t value;};
struct Live {uintptr_t ptr; uint64_t gen;};
static Event buffer[4096];
static Live live[4096];
static size_t used=0, limit=4096, dropped=0;
static uint64_t seq=0;
static int scenario=0;
static std::atomic_flag lock=ATOMIC_FLAG_INIT;
extern "C" void q32_event(int kind,uintptr_t ptr,size_t value) noexcept {
    while(lock.test_and_set(std::memory_order_acquire)) {}
    auto n=++seq;
    if(used>=limit) {++dropped;lock.clear(std::memory_order_release);return;}
    uint64_t gen=0;
    if(ptr) {
        for(auto &slot:live) if(slot.ptr==ptr){gen=slot.gen;if(kind==4)slot={};break;}
        if(kind==1 && gen==0) {
            for(auto &slot:live) if(!slot.ptr){slot={ptr,n};gen=n;break;}
        }
    }
    buffer[used++]={n,mach_continuous_time(),static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pthread_self())),gen,scenario,kind,ptr,value};
    lock.clear(std::memory_order_release);
}
static void expect(bool v){if(!v) std::abort();}
static void obs(const H &h,size_t id){q32_event(5,h.q32Pointer(),id);}
static void save(const char *name){
    auto *f=std::fopen(name,"w");expect(f!=nullptr);
    std::fprintf(f,"seq,ticks,tid,gen,scenario,kind,ptr,value\n");
    for(size_t i=0;i<used;++i){
        auto e=buffer[i];std::fprintf(f,"%llu,%llu,%llu,%llu,%d,%d,%llu,%llu\n",
        (unsigned long long)e.seq,(unsigned long long)e.ticks,(unsigned long long)e.tid,
        (unsigned long long)e.gen,e.scenario,e.kind,(unsigned long long)e.ptr,(unsigned long long)e.value);
    }
    expect(std::fclose(f)==0);
    std::printf("%s attempted=%llu written=%zu dropped=%zu\n",name,(unsigned long long)seq,used,dropped);
}
static void reset(){used=0;seq=0;dropped=0;for(auto &x:live)x={};}
int main(){
    scenario=1;{H a;a.detach();obs(a,1);a.clear();obs(a,1);}
    scenario=2;{H a;a.detach();{H b(a);expect(a.isSharedWith(b));obs(a,1);obs(b,2);}}
    scenario=3;{H a;a.insert({7},11);H b(a);obs(a,1);obs(b,2);
        b.detach();expect(!a.isSharedWith(b));expect(a.value({7})==11&&b.value({7})==11);
        obs(a,1);obs(b,2);}
    scenario=4;{H a;a.detach();H b(a);a.clear();obs(a,1);obs(b,2);b.clear();obs(b,2);}
    scenario=5;{ // deterministic trace fixture, NOT real allocator address reuse
        int slot=0;auto p=reinterpret_cast<uintptr_t>(&slot);
        q32_event(1,p,40);q32_event(3,p,0);q32_event(4,p,0);
        q32_event(1,p,40);q32_event(3,p,0);q32_event(4,p,0);
    }
    scenario=6;{H a;a.detach();H b(a);b.clear();obs(a,1);obs(b,2);a.clear();obs(a,1);}
    expect(dropped==0);save("normal.csv");
    reset();scenario=7;limit=2;q32_event(5,0,1);q32_event(5,0,2);q32_event(5,0,3);
    expect(dropped==1);save("overflow.csv");
    reset();scenario=8;limit=4096;
    // A malformed negative control: down on unknown pointer.
    q32_event(3,123,0);save("invalid.csv");
}
