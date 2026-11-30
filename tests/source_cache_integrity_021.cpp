#include "si/core.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace si;
static void need(bool value, const char *why) { if (!value) throw Error(why); }
static void put(const fs::path &p, const std::string &s) {
  std::ofstream f(p,std::ios::binary); f<<s; f.close(); need(bool(f),"fixture write");
}
template<class F> static void rejected(F f) {
  bool failed=false; try { f(); } catch(const Error&) { failed=true; }
  need(failed,"invalid input accepted");
}
int main() {
  const auto root=fs::temp_directory_path()/("sparamview-021-"+std::to_string(
      std::chrono::steady_clock::now().time_since_epoch().count()));
  if (!fs::create_directory(root)) return 2;
  struct Cleanup { fs::path p; ~Cleanup(){std::error_code ec;fs::remove_all(p,ec);} } cleanup{root};
  try {
    auto src=root/"source.s1p", dir=root/"cache";
    std::ostringstream data; data<<"# Hz S RI R 50\n";
    for (int i=1;i<=50000;++i) data<<std::setw(6)<<std::setfill('0')<<i<<" .25 0\n";
    auto bytes=data.str(); put(src,bytes);
    const auto oldTime=fs::last_write_time(src);
    auto old=Cache::open(src,dir);
    need(old->trace({{0,1}},{{0,1}}).at(10000).real()==.25,"initial value");
    const auto pos=bytes.find("010001 .25");
    need(pos!=std::string::npos,"fixture location");
    bytes.replace(pos+8,2,"75"); put(src,bytes);fs::last_write_time(src,oldTime);
    auto fresh=Cache::open(src,dir);
    need(!fresh->reused(),"stale cache reused");
    need(fresh->meta().sha256==sha256File(src),"source digest");
    need(fresh->trace({{0,1}},{{0,1}}).at(10000).real()==.75,"changed source data");
    need(old->trace({{0,1}},{{0,1}}).at(10000).real()==.25,"old revision mutated");
    old.reset();fresh.reset();
    auto c=Cache::open(src,dir);
    need(c->reused(),"unchanged source not reused");
    const auto file=c->path(); c.reset();
    auto corrupt=[&](uint64_t offset,double value) {
      std::fstream f(file,std::ios::binary|std::ios::in|std::ios::out);
      f.seekp(static_cast<std::streamoff>(offset));
      f.write(reinterpret_cast<const char *>(&value),sizeof(value)); f.close();
      need(bool(f),"corruption fixture");
    };
    // v8 preserves the 512-byte header and frequency/complex payload layout.
    corrupt(512+64*8,.125);
    c=Cache::open(src,dir,nullptr,true);
    need(!c->reused() && c->trace({{0,1}},{{0,1}}).front().real()==.25,"finite corruption not rebuilt");
    c.reset();corrupt(512+64*8,.125);
    c=Cache::open(src,dir);
    need(!c->reused() && c->trace({{0,1}},{{0,1}}).front().real()==.25,"ordinary reopen corruption");
    c.reset();corrupt(0,.125);
    c=Cache::open(src,dir);
    need(!c->reused(),"header corruption");
    c.reset();corrupt(fs::file_size(file)-8,.125);
    c=Cache::open(src,dir);
    need(!c->reused(),"metadata corruption");
    c.reset();fs::resize_file(file,512);
    c=Cache::open(src,dir);
    need(!c->reused() && c->frequencies().size()==50000,"truncation");
    c.reset();corrupt(512+64*8,.125);fs::remove(src);
    rejected([&]{(void)Cache::open(src,dir);});
    auto db=root/"boundary.s2p";
    for (auto m : {Metric::RL,Metric::IL}) {
      const double limit=m==Metric::RL?-1.:-6.;
      for(double delta:{-1e-8,0.,1e-8}) {
        std::ostringstream s; s<<std::setprecision(17)<<"# Hz S DB R 50\n1 "
          <<limit+delta<<" 0 "<<limit+delta<<" 0 "<<limit+delta<<" 0 "<<limit+delta<<" 0\n";
        put(db,s.str());auto d=Cache::open(db,dir);
        Channel channel;channel.id=channel.name="c";channel.nearP=0;channel.farP=1;
        for(bool reverse:{false,true}) {
          Settings set;set.reverse=reverse;set.rl={true,limit,{}};set.il={true,limit,{}};
          auto r=analyze(loadTrace(*d,channel,m,set),m,set);
          const bool pass=m==Metric::RL?delta<=0:delta>=0;
          need(r.status==(pass?"OK":"NG"),"boundary verdict");
          if(delta==0)need(r.margin==0 && r.heatMargin.front()==0,"boundary margin");
        }
      }
    }
    Trace bad;bad.x={1,2};bad.s={{.1,0},{NaN,0}};
    rejected([&]{(void)analyze(bad,Metric::RL,Settings{});});
    rejected([&]{exportRawCsv(root/"invalid.csv",bad,Metric::RL,Settings{});});
    need(!fs::exists(root/"invalid.csv"),"invalid export created");
    bad.s={{.1,0},{.1,0}};bad.x={2,1};
    rejected([&]{(void)analyze(bad,Metric::RL,Settings{});});
    std::cout<<"PASS 021 source/cache and dB boundary checks\n";return 0;
  }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
