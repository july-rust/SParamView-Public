#include "../../../src/atomic_output.hpp"
#include "si/channel_analysis/eye.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
int main(int argc, char** argv){
 if(argc!=4) return 2;
 try {
  const auto cache=si::Cache::open(argv[1],argv[2],nullptr,true);
  const auto channels=si::suggestMapping(cache->meta());
  si::validateMapping(channels,cache->meta());
  const auto snap=si::channel::SourceSnapshot::capture(cache,channels,"real",1,1);
  si::detail::writeAtomicOutput(argv[3], {argv[1], cache->path()}, std::ios::out,
      [&](std::ostream &out) {
    out<<std::setprecision(17);
    std::cout<<std::setprecision(17)<<"sha256 "<<cache->meta().sha256<<"\n";
    for(const auto& c:channels) for(bool rev:{false,true}){
      const auto tr=si::channel::extract(snap,c.id,si::Metric::IL,rev);
      for(size_t i=0;i<tr.transfer.size();++i)
       out<<c.nearP<<' '<<c.nearN<<' '<<c.farP<<' '<<c.farN<<' '<<rev<<' '<<tr.frequencyHz[i]<<' '<<tr.transfer[i].real()<<' '<<tr.transfer[i].imag()<<'\n';
      try{
       const auto opt=si::channel::automaticEyeSettings(tr,true);
       const auto e=si::channel::calculateEye(tr,opt);
       std::cout<<"eye "<<c.nearP<<' '<<rev<<' '<<e.usable();
       if(e.value) std::cout<<' '<<e.value->eyeHeightV<<' '<<e.value->eyeWidthUI<<' '<<opt.bitRateHz<<' '<<e.value->dc.couplingModel;
       for(auto& d:e.diagnostics) std::cout<<'|'<<d.code;
       std::cout<<'\n';
      } catch(const std::exception& e){std::cout<<"eyeerror "<<e.what()<<'\n';}
    }
  });
  return 0;
 } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
