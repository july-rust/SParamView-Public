// Qualification-only probe of original Touchstone parser, mapping and Eye core.
#include "si/channel_analysis/eye.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sys/resource.h>
int main(int argc, char** argv) {
  if (argc != 3) return 2;
  try {
    auto cache=si::Cache::open(argv[1],argv[2]);
    si::Channel ch;
    ch.id=ch.name="measured-thru";
    ch.nearP=0; ch.nearN=2; ch.farP=1; ch.farN=3;
    auto src=si::channel::SourceSnapshot::capture(cache,{ch},"031-measured",1,1);
    auto t=si::channel::extract(src,ch.id,si::Metric::IL);
    std::cout<<std::setprecision(17);
    for(size_t i=0;i<t.frequencyHz.size();++i)
      std::cout<<"H "<<t.frequencyHz[i]<<' '<<t.transfer[i].real()<<' '<<t.transfer[i].imag()<<'\n';
    for(double cap:{5e9,10e9,20e9,40e9}) {
      auto s=si::channel::automaticEyeSettings(t,true);
      s.fftLength=8192; s.samplesPerUI=32; s.bitRateHz=5e9;
      s.referenceFrequencyHz=2.5e9; s.analysisStopHz=cap;
      auto start=std::chrono::steady_clock::now();
      auto result=si::channel::calculateEye(t,s);
      auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
      const auto& e=result.value.value();
      std::cout<<"E "<<cap<<' '<<e.eyeHeightV<<' '<<e.eyeWidthUI<<' '<<e.estimatedDelaySeconds<<' '<<ms<<' '<<int(e.phaseAwareInterpolationUsed)<<'\n';
      std::cout<<"RX";
      for(double v:e.receivedV) std::cout<<' '<<v;
      std::cout<<'\n';
    }
    struct rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0) return 3;
    std::cout<<"RSS_KIB "<<usage.ru_maxrss<<'\n';
  } catch(const std::exception& e) {std::cerr<<e.what()<<'\n'; return 1;}
}
