#include "si/channel_analysis/eye.hpp"
#include <iomanip>
#include <iostream>
int main(int argc,char **argv) {
  if(argc!=3) return 2;
  auto cache=si::Cache::open(argv[1],argv[2]);
  std::vector<si::Channel> mapping(2);
  for(int i=0;i<2;++i) {
    mapping[i].id=i==0?"stable-A":"stable-B";
    mapping[i].group=i==0?"A":"B";
    mapping[i].name="same-net-label";
    mapping[i].nearP=2*i;mapping[i].farP=2*i+1;
  }
  try {
    (void)si::channel::SourceSnapshot::capture(cache,mapping,"audit",1,1);
    return 3;
  } catch(const si::Error &e) {std::cout<<"DUPLICATE "<<e.what()<<"\n";}
  for(auto &c:mapping) {c.name=c.id;c.alias="same-net-label";}
  auto source=si::channel::SourceSnapshot::capture(cache,mapping,"audit",1,1);
  std::cout<<std::setprecision(17);
  for(const auto &ch:mapping) for(bool reverse:{false,true}) {
    auto t=si::channel::extract(source,ch.id,si::Metric::IL,reverse);
    auto s=si::channel::automaticEyeSettings(t,false);
    s.fftLength=2048;s.samplesPerUI=8;s.bitRateHz=1e9;
    s.referenceFrequencyHz=0.5e9;s.analysisStopHz=4e9;
    auto e=si::channel::calculateEye(t,s);
    std::cout<<ch.id<<" "<<reverse<<" "<<t.parameter<<" "<<e.value->eyeHeightV
      <<" "<<e.value->minimumReceivedV<<" "<<e.value->maximumReceivedV<<"\n";
  }
}
