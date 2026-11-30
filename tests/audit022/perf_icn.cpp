#include "si/channel_analysis/icn.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace si::channel;
int main(int argc,char **argv) {
  if(argc!=4) return 2;
  const int points=std::stoi(argv[1]),paths=std::stoi(argv[2]),reps=std::stoi(argv[3]);
  std::vector<IcnAggressorInput> inputs;
  for(int p=0;p<paths;++p) {
    ComplexTrace t;t.parameter="S21";t.stimulusOhm=t.responseOhm=50;
    for(int j=0;j<points;++j) {
      const double f=8e9*j/(points-1);
      t.frequencyHz.push_back(f);
      t.transfer.emplace_back(.1/(1+.1*p),0.);
    }
    inputs.push_back({std::to_string(p),p%2?IcnEnd::Fext:IcnEnd::Next,std::move(t)});
  }
  IcnSettings s;s.startHz=0;s.stopHz=8e9;s.symbolRateHz=2e9;
  s.txPeakToPeakV=.8;s.riseTimeSeconds=30e-12;s.rxBandwidthHz=5e9;
  double sum=0;
  for(int i=0;i<reps;++i){
    auto result=calculateIcn(inputs,s);
    if(!result.usable() || !std::isfinite(result.value->totalRmsV)) return 3;
    sum+=result.value->totalRmsV;
  }
  std::cout<<std::setprecision(17)<<sum/reps<<" V mean RMS\n";
}
