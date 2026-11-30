#include "si/channel_analysis/ild.hpp"
#include "si/channel_analysis/icn.hpp"
#include "si/channel_analysis/com.hpp"
#include <iomanip>
#include <iostream>
using namespace si::channel;
ComplexTrace readTrace(){
    ComplexTrace t;
    size_t n{};
    std::cin >> n >> t.stimulusOhm >> t.responseOhm;
    t.parameter="synth";
    for(size_t i=0;i<n;++i){
        double f{},a{},b{};
        std::cin >> f >> a >> b;
        t.frequencyHz.push_back(f);
        t.transfer.emplace_back(a,b);
    }
    if(!std::cin) throw std::runtime_error("bad harness input");
    return t;
}
int main(){
    std::cout << std::setprecision(17);
    std::string task; int automatic{};
    std::cin >> task >> automatic;
    try {
        if(task=="ILD"){
            int m{}; IldSettings s;
            std::cin >> m >> s.startHz >> s.stopHz;
            s.model=static_cast<IldFitModel>(m);
            auto t=readTrace();
            double pole{};
            if(automatic) s=automaticIldSettings(t,&pole);
            auto result=calculateIld(t,s);
            auto &d=result.value.value();
            std::cout<<"OK "<<d.rangeStartHz<<" "<<d.rangeStopHz<<" "<<pole<<" "
                     <<d.rmsDb<<" "<<d.peakAbsoluteDb;
            for(double a:d.coefficients) std::cout<<" "<<a;
            for(double a:d.deviationDb) std::cout<<" "<<a;
        } else if(task=="ICN"){
            IcnSettings s; size_t paths{};
            std::cin >> paths >> s.startHz >> s.stopHz >> s.symbolRateHz
                     >> s.txPeakToPeakV >> s.riseTimeSeconds >> s.rxBandwidthHz;
            std::vector<IcnAggressorInput> ag;
            for(size_t i=0;i<paths;++i){
                int end{}; std::string id;
                std::cin >> id >> end;
                ag.push_back({id,static_cast<IcnEnd>(end),readTrace()});
            }
            if(automatic) s=automaticIcnSettings(ag.at(0).transfer);
            auto result=calculateIcn(ag,s);
            auto &d=result.value.value();
            std::cout<<"OK "<<d.actualStartHz<<" "<<d.actualStopHz<<" "<<int(result.status)
                     <<" "<<d.nextRmsV<<" "<<d.fextRmsV<<" "<<d.totalRmsV<<" "
                     <<s.txPeakToPeakV<<" "<<s.symbolRateHz<<" "<<s.riseTimeSeconds<<" "<<s.rxBandwidthHz;
            for(const auto &a:d.aggressors) std::cout<<" "<<a.powerPercent;
        } else {
            ComSettings s;
            if(!automatic) s.profileId="unrecognized";
            auto d=calculateCom({},s);
            std::cout<<"OK "<<int(d.status)<<" "<<d.value.has_value();
        }
    } catch(const std::exception &e){std::cout<<"REJECT "<<e.what();}
    std::cout<<"\n";
}
