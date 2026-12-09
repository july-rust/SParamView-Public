#include "si/channel_analysis/eye.hpp"
#include <iomanip>
#include <iostream>
using namespace si::channel;
template<class Seq> void emit(const char *tag,const Seq &x) {
  std::cout<<tag;
  for(auto value:x) std::cout<<' '<<value;
  std::cout<<'\n';
}
int main() {
  std::cout<<std::setprecision(17);
  std::string param, pattern, model;
  size_t n,m,count;
  int ack, cancel, requestedDiff;
  double rate,cap,zin,zout,threshold,rmin,rmax,low,high;
  std::cin>>param>>model>>pattern>>n>>m>>rate>>cap>>zin>>zout>>low>>high>>threshold>>rmin>>rmax>>ack>>cancel>>requestedDiff>>count;
  ComplexTrace t;
  t.parameter=param;t.stimulusOhm=zin;t.responseOhm=zout;
  for(size_t i=0;i<count;++i) {
    double f,re,im;std::cin>>f>>re>>im;
    t.frequencyHz.push_back(f);t.transfer.emplace_back(re,im);
  }
  try {
    auto s=automaticEyeSettings(t,requestedDiff);
    if(model!="auto") {
      s.fftLength=n;s.samplesPerUI=m;s.bitRateHz=rate;s.referenceFrequencyHz=rate/2;s.analysisStopHz=cap;
      s.electrical.txLowV=low;s.electrical.txHighV=high;s.electrical.rxThresholdV=threshold;
      s.electrical.rxInputMinimumV=rmin;s.electrical.rxInputMaximumV=rmax;
      if(pattern!="PRBS") {
        s.pattern=EyePattern::CustomBits;
        for(char b:pattern) s.customBits.push_back(static_cast<uint8_t>(b-'0'));
      }
    }
    s.acceptLimitedDc=ack;
    std::atomic_bool cancelled{cancel!=0};
    auto result=calculateEye(t,s,{},&cancelled);
    const auto &v=result.value.value();
    std::cout<<"OK "<<v.eyeHeightV<<' '<<v.eyeWidthUI<<' '<<v.samplingPhaseUI<<' '<<v.estimatedDelaySeconds<<' '<<v.timeStepSeconds<<' '<<v.dc.value<<' '<<v.dc.acPoleHz<<' '<<v.acRunBits<<' '<<v.dc.requiresConfirmation<<' '<<v.dc.limited<<' '<<v.reverse<<' '<<v.bitRateHz<<' '<<v.analysisStopHz<<' '<<v.referenceFrequencyHz<<' '<<v.dc.acModel<<'\n';
    std::cout<<"status "<<v.dc.status<<'\n';
    std::cout<<"diag";
    for(const auto &diag:result.diagnostics) std::cout<<' '<<diag.code;
    std::cout<<'\n';
    emit("tx",v.transmittedV);emit("rx",v.receivedV);emit("impulse",v.impulse.values);
    emit("pulse",v.unitPulse.values);emit("phases",v.overlayPhaseUI);
    for(const auto& row:v.overlayV) emit("overlay",row);
  } catch(const std::exception &e) {std::cout<<"REJECT "<<e.what()<<'\n';}
}
