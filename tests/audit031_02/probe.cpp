#include "si/channel_analysis/eye.hpp"
#include <iomanip>
#include <iostream>
#include <limits>
#include <numbers>
#include <string>

using namespace si;
using namespace si::channel;

int main(int argc,char **argv) {
  if(argc!=5) return 2;
  try {
    const std::string model=argv[1];
    const size_t samplesPerUI=static_cast<size_t>(std::stoul(argv[2]));
    const double capGHz=std::stod(argv[3]);
    const double delaySeconds=std::stod(argv[4])*1e-12;
    if(samplesPerUI<8 || samplesPerUI>128 || capGHz<=0) return 2;

    EyeSettings settings;
    settings.mode=EyeMode::Differential;
    settings.pattern=EyePattern::Prbs7;
    settings.bitRateHz=5e9;
    settings.referenceFrequencyHz=2.5e9;
    settings.analysisStopHz=capGHz*1e9;
    settings.fftLength=8192;
    settings.samplesPerUI=samplesPerUI;
    settings.electrical={-0.2,0.2,100,100,0,-1,1};

    ComplexTrace trace;
    trace.parameter="Sdd21";
    trace.stimulusOhm=trace.responseOhm=100;
    constexpr double step=10e6;
    constexpr double maximum=80e9;
    constexpr double twoPi=2.*std::numbers::pi;
    for(size_t i=0;i<=size_t(maximum/step);++i) {
      const double f=double(i)*step;
      trace.frequencyHz.push_back(f);
      if(model=="delay") {
        trace.transfer.push_back(0.9*std::polar(1.,-twoPi*f*delaySeconds));
      } else if(model=="lowpass") {
        trace.transfer.push_back(Complex{0.8,0}/Complex{1.,f/12e9});
      } else {
        std::cerr<<"unknown model\n";
        return 2;
      }
    }
    const auto result=calculateEye(trace,settings);
    if(!result.usable()) {
      std::cerr<<"Eye calculation was not usable\n";
      return 1;
    }
    const auto &eye=*result.value;
    std::cout<<std::setprecision(17);
    std::cout<<"RESULT "<<eye.eyeWidthUI<<' '<<eye.eyeHeightV<<' '
      <<eye.estimatedDelaySeconds<<' '<<int(eye.phaseAwareInterpolationUsed)<<' '
      <<eye.phaseSlopeDelaySeconds.value_or(std::numeric_limits<double>::quiet_NaN())
      <<' '<<eye.interpolationDelaySeconds<<'\n';
    std::cout<<"RX";
    for(double value:eye.receivedV) std::cout<<' '<<value;
    std::cout<<'\n';
    return 0;
  } catch(const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
