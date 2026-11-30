#include "si/core.hpp"
#include <iostream>
#include <iomanip>
using namespace si;
static void printComplex(Complex z) {std::cout << " " << z.real() << " " << z.imag();}
static Channel chan(char** a) {
  Channel c;c.id="v";c.name="Victim";c.nearP=std::stoi(a[0]);c.nearN=std::stoi(a[1]);c.farP=std::stoi(a[2]);c.farN=std::stoi(a[3]);return c;
}
int main(int argc,char** a){
 try{
  std::cout<<std::setprecision(17);
  std::string mode=a[1];
  auto c=Cache::open(a[2],a[3]);
  auto m=c->meta();
  if(mode=="matrix"){
   std::cout<<"META "<<m.version<<" "<<m.ports<<" "<<m.points<<"\nREF";
   for(auto r:m.reference)std::cout<<" "<<r;
   std::cout<<"\nFREQ";for(auto f:c->frequencies())std::cout<<" "<<f;
   for(auto& label:m.labels)std::cout<<"\nLABEL "<<label;
   for(unsigned i=0;i<m.ports;++i)for(unsigned j=0;j<m.ports;++j){
     std::cout<<"\nS "<<i<<" "<<j;
     for(auto z:c->trace({{int(i),1}},{{int(j),1}}))printComplex(z);
   }
   std::cout<<"\n";return 0;
  }
  if(mode=="compare"){
   auto other=Cache::open(a[4],a[3]);Channel v;v.id=v.name="v";v.nearP=0;v.farP=1;
   Settings s;auto metric=static_cast<Metric>(std::stoi(a[5]));
   auto delta=compare(loadTrace(*c,v,metric,s),loadTrace(*other,v,metric,s),metric);
   for(size_t i=0;i<delta.frequency.size();++i)std::cout<<"DELTA "<<delta.frequency[i]<<" "<<delta.rawDb[i]<<" "<<delta.improvement[i]<<"\n";
   return 0;
  }
  if(mode=="tdr"){
    Trace t;t.x=c->frequencies();t.s=c->trace({{0,1}},{{0,1}});t.referenceOhm=m.reference[0];
    Settings s;s.kaiserBeta=std::stod(a[4]);s.tdrStopSeconds=std::stod(a[5]);
    auto d=transformTdr(t,s);
    std::cout<<"QUALITY "<<d.quality<<"\nNOTE "<<d.note<<"\n";
    for(size_t i=0;i<d.time.size();++i)std::cout<<"T "<<d.time[i]<<" "<<d.reflection[i]<<" "<<d.impedance[i]<<"\n";
    return 0;
  }
  Settings s;s.reverse=std::stoi(a[4]);
  auto metric=static_cast<Metric>(std::stoi(a[5]));
  auto v=chan(a+6);auto g=chan(a+10);g.name="Aggressor";g.id="a";
  bool xt=metric==Metric::NEXT||metric==Metric::FEXT;
  auto channels=std::vector<Channel>{v};if(xt)channels.push_back(g);
  validateMapping(channels,m);
  auto tr=loadTrace(*c,v,metric,s,xt?&g:nullptr,nullptr,static_cast<Termination>(std::stoi(a[14])));
  auto& lim=const_cast<Limit&>(s.limit(metric));lim.enabled=true;lim.constant=std::stod(a[15]);
  if(argc>17){s.startHz=std::stod(a[16]);s.stopHz=std::stod(a[17]);}
  if(argc>18){for(int j=18;j+1<argc;j+=2)lim.points.push_back({std::stod(a[j]),std::stod(a[j+1])});}
  auto r=analyze(tr,metric,s);
  std::cout<<"A "<<r.status<<" "<<r.worst<<" "<<r.worstX<<" "<<r.margin<<" "<<r.marginX<<" "<<tr.referenceOhm<<" "<<tr.responseReferenceOhm<<"\n";
  for(size_t i=0;i<tr.x.size();++i){std::cout<<"TR "<<tr.x[i];printComplex(tr.s[i]);std::cout<<"\n";}
  for(size_t i=0;i<r.plotX.size();++i)std::cout<<"P "<<r.plotX[i]<<" "<<r.plotY[i]<<"\n";
 }catch(const std::exception& e){std::cout<<"ERROR "<<e.what()<<"\n";return 3;}
}
