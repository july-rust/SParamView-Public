#include "si/core.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
using namespace si;
// Direct reference: the pre-022-optimization prominence/spacing definition.
// Independently scan both neighborhoods for every local maximum.
static std::vector<Peak> reference(const Trace &t, Metric m, const Settings &s) {
  std::vector<double> y, score;
  for (auto z : t.s) {
    double db = logMagnitude(z);
    y.push_back(db); score.push_back(m==Metric::IL ? -db : db);
  }
  if(s.markers<=0) return {};
  const auto global=static_cast<size_t>(std::max_element(score.begin(),score.end())-score.begin());
  std::vector<Peak> result{{t.x[global],y[global],true}};
  if(s.markers==1)return result;
  const size_t radius=std::max<size_t>(2,y.size()/250), separation=std::max<size_t>(1,y.size()/40);
  std::vector<size_t> candidates,selected{global};
  for(size_t i=1;i+1<y.size();++i){
    const double v=score[i];
    if(!std::isfinite(v)||v<=score[i-1]||v<score[i+1])continue;
    double a=v,b=v;
    for(size_t j=i>radius?i-radius:0;j<i;++j)a=std::min(a,score[j]);
    for(size_t j=i+1;j<std::min(y.size(),i+radius+1);++j)b=std::min(b,score[j]);
    if(v-std::max(a,b)>=s.prominence)candidates.push_back(i);
  }
  std::sort(candidates.begin(),candidates.end(),[&](size_t a,size_t b){return score[a]>score[b];});
  for(auto i:candidates){
    if(std::any_of(selected.begin(),selected.end(),[&](size_t j){return std::max(i,j)-std::min(i,j)<separation;}))continue;
    selected.push_back(i);result.push_back({t.x[i],y[i],false});
    if(int(result.size())>=s.markers)break;
  }
  return result;
}
int main(){try{
  unsigned checks=0;
  for(size_t n:{size_t(2),size_t(17),size_t(300),size_t(12000),size_t(100000)}){
    std::mt19937 rng(55); Trace t;t.parameter="S21";
    for(size_t i=0;i<n;++i){t.x.push_back(double(i)*1e5);t.s.emplace_back(i%211==0?0.0:.1+double(rng()%8000)/10000,0);}
    // A second fixture exercises exact ties, plateaus and infinities.
    Trace plateau=t;for(size_t i=0;i<n;++i)plateau.s[i]=Complex((i%61==0)?0.0:((i/7)%2?.2:.8),0);
    for(auto *data:{&t,&plateau})for(auto metric:{Metric::RL,Metric::IL,Metric::NEXT,Metric::FEXT})
      for(int markers:{0,1,3,8})for(double prominence:{0.,.15,10.}){
        Settings s;s.markers=markers;s.prominence=prominence;
        const auto expected=reference(*data,metric,s);const auto actual=analyze(*data,metric,s).peaks;
        if(expected.size()!=actual.size())throw Error("Peak count mismatch");
        for(size_t i=0;i<expected.size();++i)
          if(expected[i].x!=actual[i].x||expected[i].y!=actual[i].y||expected[i].global!=actual[i].global||actual[i].manual)
            throw Error("Peak identity mismatch");
        ++checks;
      }
  }
  std::cout<<"PASS: "<<checks<<" exact brute-force peak comparisons, zero magnitude, plateaus and ties\n";
  return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
