#include "si/channel_analysis/eye.hpp"
#include <iomanip>
#include <iostream>
#include <string>

using namespace si;
using namespace si::channel;

namespace {
ComplexTrace constantSdd21() {
  ComplexTrace trace;
  trace.parameter="Sdd21";
  trace.stimulusOhm=trace.responseOhm=100.;
  trace.frequencyHz.reserve(8001);
  trace.transfer.reserve(8001);
  for(size_t i=0;i<=8000;++i) {
    trace.frequencyHz.push_back(double(i)*10e6);
    trace.transfer.emplace_back(0.9,0.);
  }
  return trace;
}
EyeSettings settings(size_t fftLength,size_t samplesPerUI) {
  EyeSettings s;
  s.mode=EyeMode::Differential;
  s.pattern=EyePattern::Prbs7;
  s.bitRateHz=5e9;
  s.referenceFrequencyHz=2.5e9;
  s.analysisStopHz=20e9;
  s.fftLength=fftLength;
  s.samplesPerUI=samplesPerUI;
  s.electrical={-0.2,0.2,100.,100.,0.,-1.,1.};
  return s;
}
void emit(const char *prefix,const EyeData &data) {
  std::cout<<prefix<<"_interpolation_factor="<<data.fourierInterpolationFactor<<"\n"
           <<prefix<<"_original_min_v="<<data.minimumReceivedV<<"\n"
           <<prefix<<"_original_max_v="<<data.maximumReceivedV<<"\n"
           <<prefix<<"_interpolated_min_v="<<data.minimumInterpolatedReceivedV<<"\n"
           <<prefix<<"_interpolated_max_v="<<data.maximumInterpolatedReceivedV<<"\n"
           <<prefix<<"_eye_width_ui="<<data.eyeWidthUI<<"\n";
}
}
int main() {
  try {
    std::cout<<std::setprecision(17);
    const auto trace=constantSdd21();
    auto base=settings(8192,8);
    const auto normal=calculateEye(trace,base);
    if(!normal.usable()) throw Error("Wide-range reference Eye calculation was not usable");
    emit("case8192",*normal.value);

    base.electrical.rxInputMinimumV=-0.2;
    base.electrical.rxInputMaximumV=0.2;
    bool rejected=false;
    try {
      (void)calculateEye(trace,base);
    } catch(const Error &error) {
      rejected=true;
      std::cout<<"range_error="<<error.what()<<"\n";
    }
    if(!rejected) throw Error("RX range overflow was not rejected");
    std::cout<<"range_rejection=1\n";

    auto maximumSettings=settings(65536,128);
    // Keep the analysis cap at Nyquist so the independent reference remains
    // the same constant-gain periodic waveform while exercising the 16x grid.
    maximumSettings.bitRateHz=0.3125e9;
    maximumSettings.referenceFrequencyHz=0.15625e9;
    const auto maximum=calculateEye(trace,maximumSettings);
    if(!maximum.usable()) throw Error("16x interpolation reference Eye calculation was not usable");
    emit("case65536",*maximum.value);

    // 032_10: retain the maximum-grid interpolated-only overflow regression.
    maximumSettings.electrical.rxInputMinimumV=-0.2;
    maximumSettings.electrical.rxInputMaximumV=0.2;
    bool maximumRejected=false;
    try {
      (void)calculateEye(trace,maximumSettings);
    } catch(const Error &error) {
      maximumRejected=std::string(error.what()).find("Fourier-interpolated RX waveform")!=std::string::npos;
      std::cout<<"maximum_range_error="<<error.what()<<"\n";
    }
    if(!maximumRejected) throw Error("65536-point interpolated-only RX overflow was not rejected");
    std::cout<<"maximum_range_rejection=1\n";
    return 0;
  } catch(const std::exception &error) {
    std::cerr<<"032_01 probe FAIL: "<<error.what()<<"\n";
    return 1;
  }
}
