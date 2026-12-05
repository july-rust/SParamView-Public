#include "si/channel_analysis/eye.hpp"
#include <iostream>
#include <chrono>
using namespace si::channel;
int main(int argc,char**argv) {
  const int n=std::stoi(argv[1]), rep=std::stoi(argv[2]);
  ComplexTrace channel;
  channel.stimulusOhm=channel.responseOhm=50;
  channel.parameter="S21";
  for(int i=0;i<=4096;++i){
    channel.frequencyHz.push_back(i*16e9/4096);
    channel.transfer.emplace_back(0.8,0.0);
  }
  auto s=automaticEyeSettings(channel,false);
  s.bitRateHz=4e9; s.referenceFrequencyHz=2e9;
  s.analysisStopHz=16e9; s.samplesPerUI=8; s.fftLength=n;
  double check=0;
  for(int i=0;i<rep;++i){
    auto r=calculateEye(channel,s);
    if(!r.usable()||r.value->receivedV.size()!=static_cast<size_t>(n))return 2;
    check+=r.value->eyeHeightV;
  }
  std::cout<<check/rep<<" V mean height\n";
}
