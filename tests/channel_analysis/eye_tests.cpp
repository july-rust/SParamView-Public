#include "si/channel_analysis/eye.hpp"
#include <atomic>
#include <algorithm>
#include <complex>
#include <vector>
#include <cmath>
#include <iostream>
#include <functional>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
using namespace si;
using namespace si::channel;
namespace {
void check(bool pass, const char *message) {
  if(!pass) throw std::runtime_error(message);
}
void close(double actual, double expected, double tolerance, const char *what) {
  if(!std::isfinite(actual) || std::abs(actual-expected)>tolerance)
    throw std::runtime_error(what);
}
template<class Fn> void reject(Fn fn,const char *why) {
  bool caught=false;
  try {fn();} catch(const Error&) {caught=true;}
  check(caught,why);
}
template<class Fn> std::string rejectMessage(Fn fn,const char *why) {
  try {fn();} catch(const Error &error) {return error.what();}
  throw std::runtime_error(why);
}
ComplexTrace thru(double fmax=16e9, double delaySeconds=0,
                  double gain=1, bool differential=true) {
  ComplexTrace t;
  t.stimulusOhm=t.responseOhm=differential?100:50;
  t.parameter=differential?"Sdd21":"S21";
  for(int i=0;i<=16;++i) {
    const double f=fmax*double(i)/16;
    t.frequencyHz.push_back(f);
    t.transfer.push_back(gain*std::polar(1.,-2*std::acos(-1.)*f*delaySeconds));
  }
  return t;
}
ComplexTrace constantGainTrace(double gain) {
  ComplexTrace trace;
  trace.parameter="Sdd21";
  trace.stimulusOhm=trace.responseOhm=100.;
  trace.frequencyHz.reserve(8001);
  trace.transfer.reserve(8001);
  for(size_t i=0;i<=8000;++i) {
    trace.frequencyHz.push_back(double(i)*10e6);
    trace.transfer.emplace_back(gain,0.);
  }
  return trace;
}
ComplexTrace gridAlignedDelay(const EyeSettings &s, double delaySeconds) {
  ComplexTrace t;
  t.stimulusOhm=t.responseOhm=100;
  t.parameter="Sdd21";
  const double fs=s.bitRateHz*double(s.samplesPerUI);
  for(size_t k=0;k<=s.fftLength/2;++k) {
    const double f=fs*double(k)/double(s.fftLength);
    t.frequencyHz.push_back(f);
    t.transfer.push_back(std::polar(1.,-2*std::acos(-1.)*f*delaySeconds));
  }
  return t;
}
EyeSettings exact() {
  EyeSettings s;
  s.mode=EyeMode::Differential;
  s.pattern=EyePattern::Prbs7;
  s.bitRateHz=4e9;
  s.referenceFrequencyHz=2e9;
  s.analysisStopHz=16e9;
  s.fftLength=2048;
  s.samplesPerUI=8;
  s.electrical.txLowV=-0.2;
  s.electrical.txHighV=+0.2;
  s.electrical.txSourceOhm=100;
  s.electrical.rxTerminationOhm=100;
  s.electrical.rxThresholdV=0;
  s.electrical.rxInputMinimumV=-0.5;
  s.electrical.rxInputMaximumV=0.5;
  return s;
}
double independentSubSampleWidth(const std::vector<double> &samples,
                                const std::vector<uint8_t> &bits,size_t spp,
                                size_t delay,double threshold) {
  const size_t n=samples.size(),factor=32,m=n*factor,phases=spp*factor;
  check(n>=2 && n%2==0 && spp>0 && !bits.empty() &&
        (n/spp)%bits.size()==0,"independent width input dimensions");
  std::vector<Complex> spectrum(n/2+1);
  for(size_t k=0;k<=n/2;++k) {
    Complex sum{0,0};
    const Complex step=std::polar(1.,-2.*std::numbers::pi*double(k)/double(n));
    Complex phase{1,0};
    for(size_t i=0;i<n;++i) {sum+=samples[i]*phase;phase*=step;}
    spectrum[k]=sum;
  }
  std::vector<double> fine(m,spectrum[0].real()/double(n));
  for(size_t k=1;k<n/2;++k) {
    const Complex step=std::polar(1.,2.*std::numbers::pi*double(k)/double(m));
    Complex phase{1,0};
    for(size_t q=0;q<m;++q) {
      fine[q]+=2.*std::real(spectrum[k]*phase)/double(n);
      phase*=step;
    }
  }
  for(size_t q=0;q<m;++q)
    fine[q]+=spectrum[n/2].real()*std::cos(std::numbers::pi*double(q)/double(factor))/double(n);
  const size_t windowSize=3*phases;
  std::vector<double> margin(windowSize,std::numeric_limits<double>::infinity());
  const auto frameSize=static_cast<std::ptrdiff_t>(m);
  for(size_t q=0;q<windowSize;++q) {
    const auto phase=static_cast<std::ptrdiff_t>(q)-static_cast<std::ptrdiff_t>(phases);
    for(size_t bit=0;bit<n/spp;++bit) {
      const auto base=static_cast<std::ptrdiff_t>((bit*phases+delay*factor)%m);
      const size_t index=static_cast<size_t>((base+phase+frameSize)%frameSize);
      margin[q]=std::min(margin[q],
        bits[bit%bits.size()]?fine[index]-threshold:threshold-fine[index]);
    }
  }
  if(std::all_of(margin.begin(),margin.end(),[](double v){return v>0.;})) return 1.;
  double longest=0.;
  for(size_t start=1;start<windowSize;++start) {
    if(!(margin[start]>0. && margin[start-1]<=0.)) continue;
    size_t count=0;
    while(start+count<windowSize && margin[start+count]>0.) ++count;
    if(count==0 || start+count>=windowSize) continue;
    const double leftFraction=-margin[start-1]/(margin[start]-margin[start-1]);
    const double rightFraction=margin[start+count-1]/
      (margin[start+count-1]-margin[start+count]);
    const double startPhase=double(start)-double(phases);
    const double left=startPhase-1.+leftFraction;
    const double right=startPhase+double(count)-1.+rightFraction;
    if(right>=0. && left<double(phases))
      longest=std::max(longest,right-left);
  }
  return std::clamp(longest/double(phases),0.,1.);
}

}
int main() {
  try {
    EyeSettings unconfigured;
    check(std::isnan(unconfigured.bitRateHz) &&
          std::isnan(unconfigured.electrical.txHighV),
          "Manual eye must require explicit bit rate and electrical values");
    reject([&]{(void)calculateEye(thru(),unconfigured);},
           "Unconfigured manual eye must fail closed");
    auto s=exact();
    auto ideal=calculateEye(thru(),s);
    check(ideal.usable() && ideal.value->simulated,"ideal deterministic model");
    close(ideal.value->eyeHeightV,0.4,1e-10,"ideal eye height oracle");
    std::vector<uint8_t> idealBits(ideal.value->frameBitCount);
    for(size_t bit=0;bit<idealBits.size();++bit)
      idealBits[bit]=uint8_t(ideal.value->transmittedV[bit*s.samplesPerUI]>0);
    close(ideal.value->eyeWidthUI,
      independentSubSampleWidth(ideal.value->transmittedV,idealBits,s.samplesPerUI,0,0),
      1e-10,"ideal sub-sample width oracle");
    check(std::abs(ideal.value->eyeWidthUI-1.0)<=0.01,
          "ideal Through retains a near-one-UI eye opening");

    close(kEyeRxRangeToleranceV,1e-10,0.,"documented absolute RX range tolerance");

    // 032_01: the discrete RX samples fit ±200 mV, but the full Fourier
    // interpolation used by Eye Width reaches beyond both declared limits.
    const auto rangeTrace=constantGainTrace(0.9);
    auto rangeSettings=exact();
    rangeSettings.bitRateHz=5e9;
    rangeSettings.referenceFrequencyHz=2.5e9;
    rangeSettings.analysisStopHz=20e9;
    rangeSettings.fftLength=8192;
    rangeSettings.samplesPerUI=8;
    rangeSettings.electrical={-0.2,0.2,100.,100.,0.,-1.,1.};
    Provenance eyeProvenance;
    eyeProvenance.sourceSha256="03202-source-sha256";
    eyeProvenance.revision="03202-revision";
    eyeProvenance.mappingIdentity="03202-mapping";
    eyeProvenance.settingsIdentity="03202-settings";
    eyeProvenance.algorithm="legacy-eye-algorithm";
    eyeProvenance.version="012_54-ac-candidate";
    eyeProvenance.workspaceGeneration=17;
    eyeProvenance.mappingGeneration=23;
    const auto rangeSafe=calculateEye(rangeTrace,rangeSettings,eyeProvenance);
    check(rangeSafe.usable(),"Wide-range RX interpolation reference must be usable");
    close(rangeSafe.value->minimumReceivedV,-0.18,1e-12,"original RX minimum");
    close(rangeSafe.value->maximumReceivedV,+0.18,1e-12,"original RX maximum");
    close(rangeSafe.value->eyeHeightV,0.36,1e-12,
          "existing Eye Height definition remains unchanged");
    close(rangeSafe.value->minimumInterpolatedReceivedV,
          -0.23635116080345667,2e-12,"Fourier-interpolated RX minimum");
    close(rangeSafe.value->maximumInterpolatedReceivedV,
          +0.23740838091324162,2e-12,"Fourier-interpolated RX maximum");
    close(rangeSafe.value->eyeWidthUI,0.9965043100497664,1e-10,
          "pre-fix sub-sample Eye Width golden");
    check(rangeSafe.value->provenance.algorithm==std::string(kEyeAlgorithmName) &&
          rangeSafe.value->provenance.version==std::string(kEyeAlgorithmVersion) &&
          rangeSafe.provenance.algorithm==std::string(kEyeAlgorithmName) &&
          rangeSafe.provenance.version==std::string(kEyeAlgorithmVersion),
          "Core did not replace stale Eye algorithm provenance");
    check(rangeSafe.value->provenance.sourceSha256==eyeProvenance.sourceSha256 &&
          rangeSafe.value->provenance.revision==eyeProvenance.revision &&
          rangeSafe.value->provenance.mappingIdentity==eyeProvenance.mappingIdentity &&
          rangeSafe.value->provenance.settingsIdentity==eyeProvenance.settingsIdentity &&
          rangeSafe.value->provenance.workspaceGeneration==17 &&
          rangeSafe.value->provenance.mappingGeneration==23 &&
          rangeSafe.provenance.sourceSha256==eyeProvenance.sourceSha256,
          "Eye result did not preserve source/mapping/revision/settings identity");
    check(rangeSafe.value->fftLength==8192 &&
          rangeSafe.value->originalSamplesPerUI==8 &&
          rangeSafe.value->fourierInterpolationFactor==32 &&
          rangeSafe.value->interpolatedSamplesPerUI==256 &&
          rangeSafe.value->rxLinearRangeValidated &&
          rangeSafe.value->complexLinearFallbackUsed &&
          !rangeSafe.value->phaseAwareInterpolationUsed &&
          rangeSafe.value->interpolationDelaySeconds==0.,
          "Core Eye interpolation metadata is incomplete for the 8192-point fallback case");
    close(rangeSafe.value->originalSampleIntervalSeconds,1./(5e9*8),1e-24,
          "original sample interval");
    close(rangeSafe.value->originalGridIntervalUI,1./8.,1e-15,
          "original UI grid interval");
    close(rangeSafe.value->interpolationGridIntervalUI,1./256.,1e-15,
          "interpolated UI grid interval");
    close(rangeSafe.value->interpolationGridIntervalSeconds,1./(5e9*256),1e-24,
          "interpolated time grid interval");
    check(rangeSafe.value->eyeWidthCalculationMethod==std::string(kEyeWidthCalculationMethod) &&
          rangeSafe.value->thresholdCrossingMethod==std::string(kEyeThresholdCrossingMethod),
          "Core Eye calculation method identifiers are missing");
    check(!rangeSafe.value->phaseAwareInterpolationUsed,
          "Nyquist-included case must retain complex-linear interpolation policy");

    auto upperOnly=rangeSettings;
    upperOnly.electrical.rxInputMinimumV=-0.3;
    upperOnly.electrical.rxInputMaximumV=+0.2;
    const auto upperError=rejectMessage([&]{(void)calculateEye(rangeTrace,upperOnly);},
      "upper-only Fourier RX overflow was accepted");
    check(upperError.find("Fourier-interpolated RX waveform")!=std::string::npos &&
          upperError.find("[-300, 200] mV")!=std::string::npos &&
          upperError.find("actual minimum")!=std::string::npos &&
          upperError.find("maximum")!=std::string::npos,
          "upper-only RX diagnostic omitted declared range or actual extrema");
    auto lowerOnly=rangeSettings;
    lowerOnly.electrical.rxInputMinimumV=-0.2;
    lowerOnly.electrical.rxInputMaximumV=+0.3;
    reject([&]{(void)calculateEye(rangeTrace,lowerOnly);},
           "lower-only Fourier RX overflow was accepted");
    auto bothSides=rangeSettings;
    bothSides.electrical.rxInputMinimumV=-0.2;
    bothSides.electrical.rxInputMaximumV=+0.2;
    reject([&]{(void)calculateEye(rangeTrace,bothSides);},
           "two-sided Fourier RX overflow was accepted");
    auto asymmetric=rangeSettings;
    asymmetric.electrical.rxInputMinimumV=-0.24;
    asymmetric.electrical.rxInputMaximumV=+0.25;
    check(calculateEye(rangeTrace,asymmetric).usable(),
          "asymmetric RX range containing the full interpolated waveform rejected");

    // The exact interpolated extrema are inclusive. A half-tolerance excursion
    // is accepted; an excursion beyond the same absolute tolerance is rejected.
    auto exactBoundary=rangeSettings;
    exactBoundary.electrical.rxInputMinimumV=rangeSafe.value->minimumInterpolatedReceivedV;
    exactBoundary.electrical.rxInputMaximumV=rangeSafe.value->maximumInterpolatedReceivedV;
    check(calculateEye(rangeTrace,exactBoundary).usable(),
          "exact Fourier-interpolated RX range boundary rejected");
    auto withinTolerance=exactBoundary;
    withinTolerance.electrical.rxInputMinimumV+=0.5*kEyeRxRangeToleranceV;
    withinTolerance.electrical.rxInputMaximumV-=0.5*kEyeRxRangeToleranceV;
    check(calculateEye(rangeTrace,withinTolerance).usable(),
          "RX range excursion within shared absolute tolerance rejected");
    auto beyondUpperTolerance=exactBoundary;
    beyondUpperTolerance.electrical.rxInputMaximumV-=2*kEyeRxRangeToleranceV;
    reject([&]{(void)calculateEye(rangeTrace,beyondUpperTolerance);},
           "RX upper excursion beyond shared tolerance accepted");
    auto beyondLowerTolerance=exactBoundary;
    beyondLowerTolerance.electrical.rxInputMinimumV+=2*kEyeRxRangeToleranceV;
    reject([&]{(void)calculateEye(rangeTrace,beyondLowerTolerance);},
           "RX lower excursion beyond shared tolerance accepted");
    auto originalOutOfRange=rangeSettings;
    originalOutOfRange.electrical.rxInputMaximumV=
      rangeSafe.value->maximumReceivedV-2*kEyeRxRangeToleranceV;
    const auto originalError=rejectMessage(
      [&]{(void)calculateEye(rangeTrace,originalOutOfRange);},
      "original sampled RX range check was removed");
    check(originalError.find("Original RX waveform")!=std::string::npos &&
          originalError.find("maximum")!=std::string::npos,
          "original RX range diagnostic did not identify the discrete waveform");

    // 032_10: maximum FFT, Nyquist-aligned constant-gain PRBS7 fixture.
    // The original samples fit the RX range; only Fourier overshoot fails.
    auto maximumRange=rangeSettings;
    maximumRange.fftLength=65536;
    maximumRange.samplesPerUI=128;
    maximumRange.bitRateHz=0.3125e9;
    maximumRange.referenceFrequencyHz=0.15625e9;
    const auto maximumSafe=calculateEye(rangeTrace,maximumRange);
    check(maximumSafe.usable(),"maximum FFT wide-range calculation failed");
    check(maximumSafe.value->fftLength==65536 &&
          maximumSafe.value->fourierInterpolationFactor==16 &&
          maximumSafe.value->interpolatedSamplesPerUI==2048 &&
          maximumSafe.value->rxLinearRangeValidated,
          "maximum FFT interpolation provenance mismatch");
    close(maximumSafe.value->minimumReceivedV,-0.18,1e-12,"maximum FFT original RX minimum");
    close(maximumSafe.value->maximumReceivedV,+0.18,1e-12,"maximum FFT original RX maximum");
    check(maximumSafe.value->minimumReceivedV>=-0.2 &&
          maximumSafe.value->maximumReceivedV<=+0.2 &&
          maximumSafe.value->minimumInterpolatedReceivedV<-0.2 &&
          maximumSafe.value->maximumInterpolatedReceivedV>+0.2,
          "maximum FFT did not reproduce interpolated-only RX overflow");
    maximumRange.electrical.rxInputMinimumV=-0.2;
    maximumRange.electrical.rxInputMaximumV=+0.2;
    const auto maximumError=rejectMessage(
      [&]{(void)calculateEye(rangeTrace,maximumRange);},
      "maximum FFT Fourier RX overflow was accepted");
    check(maximumError.find("Fourier-interpolated RX waveform")!=std::string::npos &&
          maximumError.find("[-200, 200] mV")!=std::string::npos &&
          maximumError.find("actual minimum")!=std::string::npos &&
          maximumError.find("maximum")!=std::string::npos,
          "maximum FFT rejection did not identify interpolated RX range");

    // Exercise every valid FFT/Samples-per-UI pairing. The engine requires
    // at least 32 PRBS symbols, so combinations below that ratio are invalid.
    const auto checkGridMatrix = [&] {
      for(size_t fftLength:{size_t(1024),size_t(2048),size_t(4096),size_t(8192),
                            size_t(16384),size_t(32768),size_t(65536)}) {
        for(size_t samplesPerUI:{size_t(8),size_t(16),size_t(32),size_t(64),size_t(128)}) {
          if(fftLength/samplesPerUI<32) continue;
          auto matrix=rangeSettings;
          matrix.fftLength=fftLength;
          matrix.samplesPerUI=samplesPerUI;
          matrix.electrical.rxInputMinimumV=-1.;
          matrix.electrical.rxInputMaximumV=+1.;
          const auto result=calculateEye(rangeTrace,matrix);
          check(result.usable() &&
                std::isfinite(result.value->minimumInterpolatedReceivedV) &&
                std::isfinite(result.value->maximumInterpolatedReceivedV) &&
                std::isfinite(result.value->eyeWidthUI),
                "valid FFT/Samples-per-UI range matrix failed");
          const size_t expectedFactor=std::min<size_t>(32,(1u<<20)/fftLength);
          check(fftLength*result.value->fourierInterpolationFactor<=(1u<<20),
                "Fourier interpolation exceeded the shared FFT resource ceiling");
          if(fftLength==32768 || fftLength==65536) {
            check(result.value->fourierInterpolationFactor==(fftLength==32768?32u:16u) &&
                  fftLength*result.value->fourierInterpolationFactor==(1u<<20),
                  "FFT resource ceiling transition must retain 32x at 32768 and 16x at 65536");
          }
          check(result.value->fftLength==fftLength &&
                result.value->originalSamplesPerUI==samplesPerUI &&
                result.value->fourierInterpolationFactor==expectedFactor &&
                result.value->interpolatedSamplesPerUI==samplesPerUI*expectedFactor &&
                result.value->rxLinearRangeValidated &&
                result.value->complexLinearFallbackUsed!=result.value->phaseAwareInterpolationUsed,
                "FFT/Samples/UI interpolation provenance mismatch");
          close(result.value->originalGridIntervalUI,1./double(samplesPerUI),1e-15,
                "matrix original UI grid interval");
          close(result.value->interpolationGridIntervalUI,
                1./double(samplesPerUI*expectedFactor),1e-15,
                "matrix interpolation UI grid interval");
          close(result.value->originalSampleIntervalSeconds,
                1./(matrix.bitRateHz*double(samplesPerUI)),1e-24,
                "matrix original sample interval");
          close(result.value->interpolationGridIntervalSeconds,
                1./(matrix.bitRateHz*double(samplesPerUI*expectedFactor)),1e-24,
                "matrix interpolation time grid interval");
        }
      }
    };
    checkGridMatrix();
    auto nyquistExcluded=rangeSettings;
    nyquistExcluded.analysisStopHz=19.995e9;
    const auto phaseAware=calculateEye(rangeTrace,nyquistExcluded);
    check(phaseAware.usable() && phaseAware.value->phaseAwareInterpolationUsed &&
          !phaseAware.value->complexLinearFallbackUsed &&
          phaseAware.value->interpolationDelaySeconds==0. &&
          std::isfinite(phaseAware.value->minimumInterpolatedReceivedV) &&
          std::isfinite(phaseAware.value->maximumInterpolatedReceivedV),
          "Nyquist-excluded constant-phase case did not use phase-aware interpolation and validate RX extrema");
    // A two-pole low-pass can produce an opening whose midpoint is just
    // before phase zero while the actual valid interval overlaps the central
    // decision-phase range. Both crossings must be retained.
    auto shifted=exact();
    shifted.bitRateHz=1e9;
    shifted.referenceFrequencyHz=0.5e9;
    shifted.analysisStopHz=10e9;
    shifted.fftLength=2048;
    shifted.samplesPerUI=32;
    shifted.pattern=EyePattern::CustomBits;
    shifted.customBits={0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1};
    ComplexTrace twoPole;
    twoPole.parameter="Sdd21";
    twoPole.stimulusOhm=twoPole.responseOhm=100;
    const double shiftedFs=shifted.bitRateHz*double(shifted.samplesPerUI);
    constexpr double poleTau=1.5e-9;
    for(size_t k=0;k<=shifted.fftLength/2;++k) {
      const double f=shiftedFs*double(k)/double(shifted.fftLength);
      const Complex denominator{1.,2.*std::numbers::pi*f*poleTau};
      twoPole.frequencyHz.push_back(f);
      twoPole.transfer.push_back(Complex{1.,0.}/(denominator*denominator));
    }
    const auto overlap=calculateEye(twoPole,shifted);
    check(overlap.usable() && overlap.value->eyeHeightV>0 &&
          overlap.value->samplingPhaseThresholdOpen,
          "two-pole opening must remain threshold-open");
    const size_t overlapDelay=size_t(std::llround(overlap.value->estimatedDelaySeconds*shiftedFs));
    close(overlap.value->eyeWidthUI,
      independentSubSampleWidth(overlap.value->receivedV,shifted.customBits,
                                shifted.samplesPerUI,overlapDelay,
                                shifted.electrical.rxThresholdV),
      1e-10,"two-pole independent sub-sample width");
    close(overlap.value->eyeWidthUI,1.0,0.01,
      "opening overlapping central phase range must be retained");

    close(ideal.value->unitIntervalSeconds,250e-12,1e-18,"4 Gb/s UI");
    check(ideal.value->overlayV.size()==64 &&
          ideal.value->overlayPhaseUI.size()==16,"two-UI overlay layout");
    for(size_t i=0;i<ideal.value->receivedV.size();++i)
      close(ideal.value->receivedV[i],ideal.value->transmittedV[i],1e-10,
            "identity channel discrete Fourier oracle");
    // A long initial run used to hide both logic levels and transitions in the
    // first-64 overlay, despite a valid full-frame height and width.
    auto longRun=s; longRun.fftLength=1024; longRun.pattern=EyePattern::CustomBits;
    longRun.customBits.assign(128,0);
    std::fill(longRun.customBits.begin()+80,longRun.customBits.end(),uint8_t{1});
    const auto longEye=calculateEye(thru(),longRun);
    const auto &ld=*longEye.value;
    close(ld.eyeHeightV,0.4,1e-10,"long-run full-frame height");
    close(ld.eyeWidthUI,
      independentSubSampleWidth(ld.transmittedV,longRun.customBits,longRun.samplesPerUI,0,0),
      1e-10,"long-run independent sub-sample width");
    check(ld.overlayV.size()==64,"long-run bounded overlay");
    std::array<bool,4> pairs{};
    for(const auto &segment:ld.overlayV) {
      const auto phase=longRun.samplesPerUI/2;
      pairs[2*size_t(segment[phase]>0)+size_t(segment[phase+longRun.samplesPerUI]>0)]=true;
    }
    check(std::all_of(pairs.begin(),pairs.end(),[](bool b){return b;}),
          "overlay includes 00/01/10/11 including circular transition");
    check(ld.overlayV==calculateEye(thru(),longRun).value->overlayV,
          "deterministic full-frame overlay selection");
    auto circular=longRun;
    circular.customBits.assign(128,0);
    std::fill(circular.customBits.begin()+20,circular.customBits.begin()+80,uint8_t{1});
    std::fill(circular.customBits.begin()+88,circular.customBits.begin()+98,uint8_t{1});
    const auto circularEye=calculateEye(thru(),circular);
    const auto &cd=*circularEye.value;
    // The longest zero run crosses the frame boundary (98..127,0..19).
    // The longest one run ends at symbol 79.
    for(size_t endpoint : {size_t(19),size_t(79)}) {
      const auto it=std::find(cd.overlayBitIndices.begin(),cd.overlayBitIndices.end(),endpoint);
      check(it!=cd.overlayBitIndices.end(),"EYE-02 longest run endpoint retained");
      const auto &segment=cd.overlayV[size_t(it-cd.overlayBitIndices.begin())];
      for(size_t j=0;j<segment.size();++j)
        close(segment[j],cd.receivedV[(endpoint*circular.samplesPerUI+j)%cd.receivedV.size()],
              1e-12,"EYE-02 exact circular RX segment");
    }
    // Exact integer-sample phase delay is an independent analytic DFT golden.
    const double dt=1.0/(s.bitRateHz*double(s.samplesPerUI));
    auto delayed=calculateEye(gridAlignedDelay(s,4*dt),s);
    close(delayed.value->estimatedDelaySeconds,4*dt,1e-15,"integer delay");
    close(delayed.value->eyeHeightV,0.4,1e-10,"delayed ideal eye height");
    for(size_t i=0;i<ideal.value->receivedV.size();++i) {
      const size_t delayedIndex=(i+4)%ideal.value->receivedV.size();
      close(delayed.value->receivedV[delayedIndex],
            ideal.value->transmittedV[i],1e-10,"phase preserved (not |H|)");
    }
    // Audit 019 EYE-01: a whole frame of pure delay is invisible to
    // periodic FFT alignment. Dense measured phase distinguishes the model
    // under the explicitly conditional no-hidden-wrap assumption.
    auto aliasSettings=s;
    aliasSettings.bitRateHz=1e9; aliasSettings.referenceFrequencyHz=.5e9;
    aliasSettings.analysisStopHz=4e9;
    const auto denseDelay=[&](double delay) {
      ComplexTrace trace;trace.parameter="Sdd21";trace.stimulusOhm=trace.responseOhm=100;
      for(size_t k=0;k<=16384;++k) {
        const double hz=4e9*double(k)/16384.;
        trace.frequencyHz.push_back(hz);
        trace.transfer.push_back(std::polar(1.,-2*std::acos(-1.)*hz*delay));
      }
      return trace;
    };
    const auto shortDelay=calculateEye(denseDelay(1.625e-9),aliasSettings);
    check(shortDelay.usable() && shortDelay.value->phaseSlopeDelaySeconds.has_value(),
          "EYE-01 conditional short delay");
    close(*shortDelay.value->phaseSlopeDelaySeconds,1.625e-9,1e-17,"EYE-01 short slope");
    close(shortDelay.value->estimatedDelaySeconds,1.625e-9,1e-17,"EYE-01 short frame alignment");
    reject([&]{(void)calculateEye(denseDelay(257.625e-9),aliasSettings);},
           "EYE-01 known whole-frame circular alias must reject");
    const auto sparseDelay=calculateEye(gridAlignedDelay(aliasSettings,257.625e-9),aliasSettings);
    check(std::any_of(sparseDelay.diagnostics.begin(),sparseDelay.diagnostics.end(),
      [](const auto &d){return d.code=="ABSOLUTE_DELAY_NOT_QUALIFIED";}),"EYE-01 aliased grid has no absolute proof");
    auto attenuation=calculateEye(thru(16e9,0,0.5),s);
    close(attenuation.value->eyeHeightV,0.2,1e-10,"half-gain eye voltage");
    auto higher=s; higher.electrical.txLowV=-0.4;
    higher.electrical.txHighV=0.4;
    higher.electrical.rxInputMinimumV=-1;
    higher.electrical.rxInputMaximumV=1;
    auto doubled=calculateEye(thru(),higher);
    close(doubled.value->eyeHeightV,0.8,1e-10,"explicit TX amplitude scaling");
    // User-selectable reference frequency MUST update bit rate/UI, not just a label.
    const auto moved=eyeWithReferenceFrequency(s,3e9);
    const auto reff=calculateEye(thru(),moved);
    close(reff.value->bitRateHz,6e9,1,"NRZ new 6 Gb/s for 3 GHz reference");
    close(reff.value->unitIntervalSeconds,1.0/6e9,1e-18,
          "reference adjustment must change actual waveform UI");
    auto mismatched=s; mismatched.referenceFrequencyHz=7e9;
    reject([&]{(void)calculateEye(thru(),mismatched);},
           "incoherent NRZ reference vs data rate must be rejected");
    // 10 GHz capped simulation: no extrapolation, explicit brick-wall warning.
    auto capped=s;capped.analysisStopHz=10e9;
    auto band=calculateEye(thru(),capped);
    check(band.usable() && band.value->bandLimited &&
          band.status==Status::Warning,
          "band-limited simulated eye must stay marked non-qualified");
    close(band.value->analysisStopHz,10e9,1,"selected cap");
    // Off-grid cap: the last interpolated FFT bin uses a source sample
    // beyond the cap. A phase break or null at that endpoint must disable
    // phase-aware interpolation without discarding the in-band diagnostic.
    auto offGrid=s; offGrid.analysisStopHz=9.99e9;
    ComplexTrace bracket;
    bracket.parameter="Sdd21"; bracket.stimulusOhm=bracket.responseOhm=100;
    for(size_t k=0;k<=500;++k) {
      const double hz=20e6*double(k);
      bracket.frequencyHz.push_back(hz);
      bracket.transfer.push_back(0.9*std::polar(1.,-2.*std::numbers::pi*hz*250e-12));
    }
    const auto validBracket=calculateEye(bracket,offGrid);
    check(validBracket.usable() && validBracket.value->phaseAwareInterpolationUsed &&
          std::isfinite(validBracket.value->minimumInterpolatedReceivedV) &&
          std::isfinite(validBracket.value->maximumInterpolatedReceivedV),
          "off-grid cap with qualified upper endpoint uses phase interpolation and validates RX extrema");
    auto brokenBracket=bracket;
    brokenBracket.transfer.back()*=std::polar(1.,0.6);
    const auto broken=calculateEye(brokenBracket,offGrid);
    check(broken.usable() && broken.value->phaseSlopeDelaySeconds.has_value() &&
          !broken.value->phaseAwareInterpolationUsed && broken.value->complexLinearFallbackUsed &&
          std::isfinite(broken.value->minimumInterpolatedReceivedV) &&
          std::isfinite(broken.value->maximumInterpolatedReceivedV),
          "off-grid phase-break complex-linear fallback validates RX extrema");
    brokenBracket.transfer.back()={0.,0.};
    const auto nullBracket=calculateEye(brokenBracket,offGrid);
    check(nullBracket.usable() && nullBracket.value->phaseSlopeDelaySeconds.has_value() &&
          !nullBracket.value->phaseAwareInterpolationUsed &&
          std::isfinite(nullBracket.value->minimumInterpolatedReceivedV) &&
          std::isfinite(nullBracket.value->maximumInterpolatedReceivedV),
          "off-grid null-endpoint complex-linear fallback validates RX extrema");
    // 4.5 Gb/s / 2.25 GHz / 10 GHz with fully supplied user electrical input.
    auto m=s;
    m.bitRateHz=4.5e9;
    m.referenceFrequencyHz=2.25e9;
    m.analysisStopHz=10e9;
    auto example=calculateEye(thru(16e9),m);
    check(example.usable() && example.value->bitRateHz==4.5e9 &&
          example.value->referenceFrequencyHz==2.25e9 &&
          example.value->analysisStopHz==10e9,
          "Explicit 4.5 Gb/s numerical example");
    // Explicit NRZ conditions are not a named PHY or compliance model.
    auto faster=eyeWithReferenceFrequency(m,3e9);
    check(calculateEye(thru(16e9),faster).usable(),
          "Explicit 6 Gb/s NRZ conditions must not inherit a PHY cap");
    check(example.status==Status::Warning,"no PHY conformance claim");
    auto reversed=thru();reversed.parameter="Sdd12";
    check(calculateEye(reversed,s).usable(),"reverse THRU supported");
    auto single=s; single.mode=EyeMode::SingleEnded;
    single.electrical.txSourceOhm=50;
    single.electrical.rxTerminationOhm=50;
    check(calculateEye(thru(16e9,0,1,false),single).usable(),
          "single-ended THRU with matched impedance");
    // Fail-closed gate matrix: no implicit voltage/termination/DC/bandfill.
    auto bad=s;bad.electrical.rxThresholdV=std::numeric_limits<double>::quiet_NaN();
    reject([&]{(void)calculateEye(thru(),bad);},"missing RX threshold");
    bad=s;bad.electrical.rxTerminationOhm=50;
    reject([&]{(void)calculateEye(thru(),bad);},"unmatched RX impedance");
    bad=s;bad.electrical.txSourceOhm=50;
    reject([&]{(void)calculateEye(thru(),bad);},"unmatched TX impedance");
    bad=s;bad.electrical.txHighV=bad.electrical.txLowV;
    reject([&]{(void)calculateEye(thru(),bad);},"zero TX voltage swing");
    bad=s;bad.electrical.rxInputMinimumV=0.01;
    reject([&]{(void)calculateEye(thru(),bad);},"RX threshold out of range");
    bad=s;bad.electrical.rxInputMinimumV=-0.1;
    bad.electrical.rxInputMaximumV=0.1;
    reject([&]{(void)calculateEye(thru(),bad);},"RX out-of-linear-range signal");
    bad=s;bad.analysisStopHz=17e9;
    reject([&]{(void)calculateEye(thru(),bad);},"analysis above sampling Nyquist");
    bad=s;bad.referenceFrequencyHz=17e9;
    reject([&]{(void)calculateEye(thru(),bad);},"marker above cap");
    bad=s;bad.bitRateHz=0;
    reject([&]{(void)calculateEye(thru(),bad);},"zero bit rate");
    bad=s;bad.fftLength=2000;
    reject([&]{(void)calculateEye(thru(),bad);},"non-radix-2 FFT");
    bad=s;bad.pattern=EyePattern::CustomBits;
    bad.customBits.assign(16,1);
    reject([&]{(void)calculateEye(thru(),bad);},"all-one custom pattern");
    bad=s;bad.pattern=EyePattern::CustomBits;
    bad.customBits={1,0,2,1,0,0,1,1,0,1,0,1,0,1,0,0};
    reject([&]{(void)calculateEye(thru(),bad);},"non-binary custom bits");
    auto noDc=thru();noDc.frequencyHz.erase(noDc.frequencyHz.begin());
    noDc.transfer.erase(noDc.transfer.begin());
    reject([&]{(void)calculateEye(noDc,s);},"missing measured DC");
    reject([&]{(void)calculateEye(thru(10e9),s);},"source cap incomplete");
    auto unknown=thru();unknown.parameter="Sdd11";
    reject([&]{(void)calculateEye(unknown,s);},"reflection is not THRU");
    auto mixed=thru();mixed.responseOhm=50;
    reject([&]{(void)calculateEye(mixed,s);},"different port reference impedances");
    auto corrupted=thru();corrupted.transfer[4]={NAN,0};
    reject([&]{(void)calculateEye(corrupted,s);},"nonfinite complex spectrum");
    std::atomic_bool cancelled{true};
    bool cancelledFlag=false;
    try {(void)calculateEye(thru(),s,{},&cancelled);}
    catch(const Cancelled&) {cancelledFlag=true;}
    check(cancelledFlag,"cancellation must propagate");
    // Independent two-tap circular convolution: no production FFT or metric
    // helper used for the oracle. First tap 0.75, one-UI echo 0.25.
    auto echo=s; echo.fftLength=1024; echo.pattern=EyePattern::CustomBits;
    echo.customBits={0,0,1,1,0,1,0,1,1,0,0,1,0,1,1,0};
    const size_t count=echo.fftLength, spp=echo.samplesPerUI;
    const double fs=echo.bitRateHz*double(spp);
    ComplexTrace taps; taps.parameter="Sdd21";
    taps.stimulusOhm=taps.responseOhm=100;
    const double pi=std::acos(-1.);
    for(size_t k=0;k<=count/2;++k) {
      const double f=fs*double(k)/double(count);
      taps.frequencyHz.push_back(f);
      taps.transfer.push_back(0.75+0.25*std::polar(1.,-2*pi*double(k*spp)/double(count)));
    }
    auto echoed=calculateEye(taps,echo);
    const auto &ed=*echoed.value;
    const auto checkTwoTapSample = [&](size_t i) {
      const double x=echo.customBits[(i/spp)%echo.customBits.size()]?0.2:-0.2;
      const size_t prev=(i+count-spp)%count;
      const double xp=echo.customBits[(prev/spp)%echo.customBits.size()]?0.2:-0.2;
      close(ed.transmittedV[i],x,1e-12,"custom pattern");
      close(ed.receivedV[i],0.75*x+0.25*xp,1e-10,"two-tap direct convolution");
      close(ed.impulse.values[i],i==0?0.75:i==spp?0.25:0,1e-10,"two-tap impulse");
      const double pulse=(i<spp?0.75:0)+(i>=spp && i<2*spp?0.25:0);
      close(ed.unitPulse.values[i],pulse,1e-10,"two-tap pulse");
    };
    for(size_t i=0;i<count;++i) checkTwoTapSample(i);
    close(ed.eyeHeightV,0.2,1e-10,"two-tap worst separation");
    const size_t echoDelay=size_t(std::llround(ed.estimatedDelaySeconds*fs));
    close(ed.eyeWidthUI,
      independentSubSampleWidth(ed.receivedV,echo.customBits,spp,echoDelay,
                                echo.electrical.rxThresholdV),
      1e-10,"two-tap independent sub-sample width");
    check(ed.frameBitCount==count/spp && ed.overlayV.size()==64 &&
          ed.settings.customBits==echo.customBits && ed.samplingPhaseThresholdOpen,
          "immutable settings and frame/overlay distinction");
    auto closed=echo; closed.electrical.rxThresholdV=0.15;
    const auto shut=calculateEye(taps,closed);
    close(shut.value->eyeHeightV,0.2,1e-10,"height independent of threshold");
    close(shut.value->eyeWidthUI,
      independentSubSampleWidth(shut.value->receivedV,echo.customBits,spp,echoDelay,
                                closed.electrical.rxThresholdV),
      1e-10,"closed threshold sub-sample width");
    check(!shut.value->samplingPhaseThresholdOpen,"closed threshold phase");
    // Independent direct inverse DFT on a clipped, nonuniform complex trace.
    auto nonuniform=echo; nonuniform.analysisStopHz=9.3e9;
    ComplexTrace irregular; irregular.parameter="Sdd21";
    irregular.stimulusOhm=irregular.responseOhm=100;
    irregular.frequencyHz={0,0.7e9,2.1e9,4.9e9,8.3e9,11.4e9,16e9};
    irregular.transfer={{0.9,0},{0.85,-0.1},{0.7,-0.25},{0.45,-0.3},{0.25,-0.2},{0.1,-0.1},{0.05,0}};
    const auto nr=calculateEye(irregular,nonuniform);
    const auto &nd=*nr.value;
    std::vector<double> oracle(count,0);
    const auto accumulateImpulseResponse = [&] {
      for(size_t k=0;k<=count/2;++k) {
        const double f=fs*double(k)/double(count);
        if(f>nonuniform.analysisStopHz)break;
        auto upper=std::upper_bound(irregular.frequencyHz.begin(),irregular.frequencyHz.end(),f);
        const size_t idx=size_t(upper-irregular.frequencyHz.begin())-1;
        const double fraction=(f-irregular.frequencyHz[idx])/(irregular.frequencyHz[idx+1]-irregular.frequencyHz[idx]);
        const auto z=irregular.transfer[idx]+fraction*(irregular.transfer[idx+1]-irregular.transfer[idx]);
        for(size_t i=0;i<count;++i)
          oracle[i]+=(k==0?z.real():2*std::real(z*std::polar(1.,2*pi*double(k*i)/double(count))))/double(count);
      }
    };
    accumulateImpulseResponse();
    std::vector<double> oracleReceived(count,0.);
    const auto checkConvolutionSample = [&](size_t i) {
      close(nd.impulse.values[i],oracle[i],2e-12,"direct nonuniform DFT");
      double y=0,pulse=0;
      for(size_t j=0;j<count;++j) {
        const size_t at=(i+count-j)%count;
        const double x=echo.customBits[(at/spp)%echo.customBits.size()]?0.2:-0.2;
        y+=oracle[j]*x;
        if(at<spp)pulse+=oracle[j];
      }
      oracleReceived[i]=y;
      close(nd.receivedV[i],y,2e-11,"direct nonuniform convolution");
      close(nd.unitPulse.values[i],pulse,2e-11,"direct nonuniform pulse");
    };
    for(size_t i=0;i<count;++i) checkConvolutionSample(i);
    // Independently enumerate all phase metrics from oracle-aligned waveform.
    const auto delayIndex=size_t(std::max_element(oracle.begin(),oracle.end(),
      [](double a,double b){return std::abs(a)<std::abs(b);})-oracle.begin());
    close(nd.estimatedDelaySeconds,double(delayIndex)/fs,1e-18,"nonuniform delay");
    double bestHeight=-1e9;
    for(size_t phase=0;phase<spp;++phase) {
      double hi=1e9,lo=-1e9;
      for(size_t symbol=0;symbol<count/spp;++symbol) {
        const double v=nd.receivedV[(symbol*spp+delayIndex+phase)%count];
        if(echo.customBits[symbol%echo.customBits.size()])hi=std::min(hi,v);
        else lo=std::max(lo,v);
      }
      bestHeight=std::max(bestHeight,hi-lo);
    }
    close(nd.eyeHeightV,bestHeight,1e-10,"independent height");
    const auto checkLimitingTraces = [&] {
      // Independently locate the actual full-frame limiting high and low traces
      // at the selected phase, and require their complete two-UI segments.
      const size_t phase=size_t(std::llround(nd.samplingPhaseUI*double(spp)));
      size_t highBit=0, lowBit=0;
      double minHigh=std::numeric_limits<double>::infinity();
      double maxLow=-std::numeric_limits<double>::infinity();
      for(size_t bit=0;bit<count/spp;++bit) {
        const double v=nd.receivedV[(bit*spp+delayIndex+phase)%count];
        if(echo.customBits[bit%echo.customBits.size()]) {
          if(v<minHigh) {minHigh=v;highBit=bit;}
        } else if(v>maxLow) {maxLow=v;lowBit=bit;}
      }
      for(size_t bit:{highBit,lowBit}) {
        bool found=false;
        for(const auto &segment:nd.overlayV) {
          bool match=segment.size()==2*spp;
          for(size_t j=0;match && j<2*spp;++j)
            match=segment[j]==nd.receivedV[(bit*spp+delayIndex+j)%count];
          found=found||match;
        }
        check(found,"overlay retains full-frame height-defining trace");
      }
    };
    checkLimitingTraces();
    const double independentWidth=independentSubSampleWidth(
      oracleReceived,echo.customBits,spp,delayIndex,echo.electrical.rxThresholdV);
    close(nd.eyeWidthUI,independentWidth,1e-10,"independent continuous sub-sample width");
    close(nd.eyeWidthSeconds,independentWidth/echo.bitRateHz,1e-18,"sub-sample width seconds");
    // Independent PRBS recurrence and period check (x^7+x^6+1).
    std::vector<int> prbs(256,0); prbs[0]=1;
    for(size_t i=7;i<prbs.size();++i)prbs[i]=prbs[i-7]^prbs[i-6];
    for(size_t i=0;i<prbs.size();++i)
      close(ideal.value->transmittedV[i*s.samplesPerUI],prbs[i]?0.2:-0.2,1e-12,"PRBS recurrence");
    check(std::count(prbs.begin(),prbs.begin()+127,1)==64 &&
          std::equal(prbs.begin(),prbs.begin()+127,prbs.begin()+127),"PRBS127 period");
    for(size_t period=1;period<127;++period)
      check(!std::equal(prbs.begin(),prbs.begin()+127,prbs.begin()+period),"PRBS short period");
    auto maxGrid=s; maxGrid.fftLength=65536; maxGrid.samplesPerUI=128;
    maxGrid.analysisStopHz=16e9;
    auto maxResult=calculateEye(thru(),maxGrid);
    check(maxResult.usable() && maxResult.value->receivedV.size()==65536 &&
          maxResult.value->overlayV.size()==64,"bounded maximum FFT");
    auto tiny=s; tiny.bitRateHz=1e-310; tiny.referenceFrequencyHz=5e-311;
    tiny.analysisStopHz=2e-310;
    reject([&]{(void)calculateEye(thru(),tiny);},"nonrepresentable time grid");
    auto huge=s; huge.electrical.txHighV=1e308;
    reject([&]{(void)calculateEye(thru(),huge);},"nonrepresentable mV");
    auto imaginary=thru(); imaginary.transfer.front()={1,0.5};
    reject([&]{(void)calculateEye(imaginary,s);},"nonreal DC");
    // 012_52: exact independent gain oracle and every operating-policy edge.
    auto lowTrace=[](double start, bool withDc=false) {
      auto t=thru(16e9,0,0.5);
      t.frequencyHz.erase(t.frequencyHz.begin());
      t.transfer.erase(t.transfer.begin());
      t.frequencyHz.insert(t.frequencyHz.begin(),{start,2*start,3*start});
      t.transfer.insert(t.transfer.begin(),3,Complex{0.5,0});
      if(withDc) {t.frequencyHz.insert(t.frequencyHz.begin(),0);t.transfer.insert(t.transfer.begin(),Complex{0.5,0});}
      return t;
    };
    for(double f:{1.,1000.,5000.,9999.,10000.,10001.,50000.,99999.,100000.,100001.,1e6}) {
      auto t=lowTrace(f);
      auto approved=s; approved.acceptLimitedDc=true;
      if(f>=100000.) {
        reject([&]{(void)calculateEye(t,approved);},"blocked frequency cannot be overridden");
        continue;
      }
      auto dc=inspectEyeDc(t);
      check(dc.requiresConfirmation==(f>10000.) && dc.status=="EXTRAPOLATED DC","frequency boundary policy");
      check(dc.couplingModel=="DC_LIKE_LOCAL","nonzero stable local DC-like model");
      if(f>10000.)reject([&]{(void)calculateEye(t,s);},"explicit limited DC acknowledgement required");
      const auto actual=calculateEye(t,approved);
      close(actual.value->dc.value,0.5,0.001,"analytic gain DC");
      close(actual.value->eyeHeightV,0.2,0.004,"analytic gain height");
      std::vector<uint8_t> gainBits(actual.value->frameBitCount);
      for(size_t bit=0;bit<gainBits.size();++bit)
        gainBits[bit]=uint8_t(actual.value->transmittedV[bit*s.samplesPerUI]>0);
      const size_t gainDelay=size_t(std::llround(actual.value->estimatedDelaySeconds*
        s.bitRateHz*double(s.samplesPerUI)));
      close(actual.value->eyeWidthUI,
        independentSubSampleWidth(actual.value->receivedV,gainBits,s.samplesPerUI,
                                  gainDelay,s.electrical.rxThresholdV),
        1e-10,"analytic gain independent sub-sample width");
      for(size_t i=0;i<actual.value->receivedV.size();++i)
        close(actual.value->receivedV[i],0.5*actual.value->transmittedV[i],1e-10,"independent gain waveform");
      close(t.frequencyHz.front(),f,0,"original frequency remains immutable");
      close(std::abs(t.transfer.front()-Complex{0.5,0}),0,0,"original complex sample remains immutable");
    }
    auto good=lowTrace(1000,true);
    check(inspectEyeDc(good).status=="ORIGINAL DC","original DC preserved");
    auto damaged=good;damaged.transfer.front()={0.9,0.2};
    auto repaired=calculateEye(damaged,s);
    check(repaired.value->dc.status=="CORRECTED DC","corrupt DC corrected");
    close(repaired.value->dc.value,0.5,0.001,"corrected analytical DC");
    close(std::abs(damaged.transfer.front()-Complex{0.9,0.2}),0,0,"damaged source untouched");
    // A real DC discrepancy alone is not proof of corruption: a real
    // AC-coupled channel may have a pole well below the first measured f.
    auto realSpike=good;realSpike.transfer.front()={0.9,0};
    reject([&]{(void)calculateEye(realSpike,s);},"real DC ambiguity must not be silently corrected");
    auto hiddenPole=good;
    for(size_t i=0;i<hiddenPole.transfer.size();++i) {
      const Complex x{0,hiddenPole.frequencyHz[i]/0.01};
      hiddenPole.transfer[i]=x/(Complex{1,0}+x);
    }
    reject([&]{(void)calculateEye(hiddenPole,s);},"real AC-coupled zero DC must not become unity");
    auto blocked=lowTrace(100000,true);blocked.transfer.front()={0.5,0.2};
    reject([&]{(void)calculateEye(blocked,s);},"invalid original DC cannot bypass cutoff");
    auto unstable=lowTrace(1000);unstable.transfer[1]={0.2,0.4};
    reject([&]{(void)calculateEye(unstable,s);},"unstable local fit blocked");
    // DC-sensitive waveform (nonzero mean) and analytic RC high-pass.
    auto acSettings=s;acSettings.analysisStopHz=10e9;
    acSettings.electrical.txLowV=0.1;acSettings.electrical.txHighV=0.5;
    acSettings.electrical.rxInputMinimumV=-2;acSettings.electrical.rxInputMaximumV=2;
    auto ac=lowTrace(1000,true);
    for(size_t i=0;i<ac.transfer.size();++i) {
      const Complex x{0,ac.frequencyHz[i]/1e8};
      ac.transfer[i]=x/(Complex{1,0}+x);
    }
    auto acMissing=ac;acMissing.frequencyHz.erase(acMissing.frequencyHz.begin());acMissing.transfer.erase(acMissing.transfer.begin());
    auto acRef=calculateEye(ac,acSettings);auto acEx=calculateEye(acMissing,acSettings);
    close(acEx.value->dc.value,0,0.001,"AC coupling analytic zero DC");
    double mse=0;
    for(size_t i=0;i<acRef.value->receivedV.size();++i) {
      const double e=acRef.value->receivedV[i]-acEx.value->receivedV[i];mse+=e*e;
    }
    close(std::sqrt(mse/acRef.value->receivedV.size()),0,0.004,"AC coupling waveform RMSE");
    close(acEx.value->eyeHeightV,acRef.value->eyeHeightV,0.004,"AC coupling height comparison");
    close(acEx.value->eyeWidthUI,acRef.value->eyeWidthUI,0.01,"AC coupling width comparison");
    check(std::isfinite(acEx.value->minimumInterpolatedReceivedV) &&
          std::isfinite(acEx.value->maximumInterpolatedReceivedV),
          "AC-coupled interpolated RX extrema must remain finite");
    // Analytic H(f) evaluated on the exact FFT grid, with independent direct
    // inverse DFT and explicit pattern convolution, not production interpolation.
    auto modelSettings=echo;modelSettings.analysisStopHz=10e9;
    modelSettings.electrical.rxInputMinimumV=-2;modelSettings.electrical.rxInputMaximumV=2;
    modelSettings.electrical.txLowV=0.1;modelSettings.electrical.txHighV=0.5;
    const double mfs=modelSettings.bitRateHz*modelSettings.samplesPerUI;
    const size_t mn=modelSettings.fftLength, ms=modelSettings.samplesPerUI;
    const double delay=4/mfs;
    const std::vector<std::function<Complex(double)>> models={
      [=](double f){return std::polar(1.,-2*pi*f*delay);},
      [](double f){return Complex{1,0}/Complex{1,f/1e9};},
      [](double f){const Complex x{0,f/1e8};return x/(Complex{1,0}+x);},
      [=](double f){return std::polar(0.8*std::exp(-0.15*std::sqrt(f/1e9)),-2*pi*f*delay);}
    };
    const auto checkAnalyticModel = [&](const auto &model) {
      ComplexTrace input;input.parameter="Sdd21";input.stimulusOhm=input.responseOhm=100;
      input.frequencyHz={1000,2000,3000};
      for(size_t k=1;k<=mn/2;++k)input.frequencyHz.push_back(mfs*double(k)/double(mn));
      for(double f:input.frequencyHz)input.transfer.push_back(model(f));
      auto reference=input;reference.frequencyHz.insert(reference.frequencyHz.begin(),0);
      reference.transfer.insert(reference.transfer.begin(),model(0));
      const auto result=calculateEye(input,modelSettings), original=calculateEye(reference,modelSettings);
      const auto &v=*result.value,&o=*original.value;
      close(v.dc.value,model(0).real(),0.001,"analytic model DC");
      std::vector<double> impulseOracle(mn,model(0).real()/double(mn));
      for(size_t k=1;k<mn/2;++k) {
        const double f=mfs*double(k)/double(mn);if(f>modelSettings.analysisStopHz)break;
        for(size_t i=0;i<mn;++i)
          impulseOracle[i]+=2*std::real(model(f)*std::polar(1.,2*pi*double(k*i)/double(mn)))/double(mn);
      }
      double err2=0, cumulative=0, cumulativeRef=0;
      for(size_t i=0;i<mn;++i) {
        double expected=0,pulse=0;
        for(size_t j=0;j<mn;++j) {
          const size_t at=(i+mn-j)%mn;
          const bool bit=modelSettings.customBits[(at/ms)%modelSettings.customBits.size()]!=0;
          expected+=impulseOracle[j]*(bit?0.5:0.1);
          if(at<ms)pulse+=impulseOracle[j];
        }
        close(v.impulse.values[i],impulseOracle[i],0.001,"independent model impulse");
        close(v.unitPulse.values[i],pulse,0.004,"independent model pulse");
        cumulative+=v.impulse.values[i];cumulativeRef+=impulseOracle[i];
        close(cumulative,cumulativeRef,0.001,"independent model cumulative step");
        err2+=(expected-v.receivedV[i])*(expected-v.receivedV[i]);
      }
      close(std::sqrt(err2/mn),0,0.004,"independent model waveform RMSE");
      close(v.eyeHeightV,o.eyeHeightV,0.004,"model eye height comparison");
      close(v.eyeWidthUI,o.eyeWidthUI,0.01,"model width comparison");
      close(v.estimatedDelaySeconds,o.estimatedDelaySeconds,1/mfs,"model timing alignment");
    };
    for(const auto &model:models) checkAnalyticModel(model);
    auto sparse=thru();sparse.frequencyHz.insert(sparse.frequencyHz.begin()+1,1000);
    sparse.transfer.insert(sparse.transfer.begin()+1,Complex{1,0});
    sparse.frequencyHz.erase(sparse.frequencyHz.begin());sparse.transfer.erase(sparse.transfer.begin());
    check(inspectEyeDc(sparse).limited && inspectEyeDc(sparse).couplingModel=="UNDETERMINED",
          "sparse low-band reconstruction must disclose limitation");
    auto ambiguous=sparse;ambiguous.transfer[0]={0.5,0.4};
    reject([&]{(void)calculateEye(ambiguous,s);},"sparse ambiguous AC pole must not be invented");
    // 012_54: observed 15.863 kHz pole with low-band points on both sides.
    // Independent analytic circuit formula uses separate real/imag components.
    {
      constexpr double fc=15863., gain=0.93;
      auto measured=lowTrace(1000);
      measured.frequencyHz.clear(); measured.transfer.clear();
      for(double f:{1000.,2000.,4000.,8000.,10000.,12000.,16000.,20000.,24000.,32000.,48000.,60000.,80000.}) {
        measured.frequencyHz.push_back(f);
        const double x=f/fc;
        measured.transfer.emplace_back(gain*x*x/(1+x*x),gain*x/(1+x*x));
      }
      for(size_t k=1;k<=512;++k) {
        const double f=16e9*double(k)/512.;
        const double x=f/fc;
        measured.frequencyHz.push_back(f);
        measured.transfer.emplace_back(gain*x*x/(1+x*x),gain*x/(1+x*x));
      }
      const auto estimate=inspectEyeDc(measured);
      check(estimate.acModel && estimate.couplingModel=="AC_LIKE_ONE_POLE" && estimate.limited && !estimate.requiresConfirmation,
            "observed AC pole must be accepted with limited provenance");
      close(estimate.value,0,1e-12,"AC zero DC");
      close(estimate.acPoleHz,fc,1e-6,"analytic pole");
      close(estimate.acGain,gain,1e-12,"analytic gain");
      close(estimate.acFitMaxResidual,0,1e-12,"held-out complex response");
      auto result=calculateEye(measured,acSettings);
      const auto &eye=*result.value;
      const double tau=1./(2*pi*fc);
      close(eye.acTimeConstantSeconds,tau,1e-15,"analytic RC time constant");
      close(eye.acFrameDroopFraction,1.-std::exp(-double(eye.timeSeconds.size())*eye.timeStepSeconds/tau),
            1e-12,"analytic RC droop, not full channel step");
      // Independent brute-force run length from the input waveform, including
      // the wrap boundary; compare a time-domain state recurrence to exp().
      size_t longest=0, same=0;
      const size_t samples=eye.settings.samplesPerUI;
      const size_t frameSymbols=eye.transmittedV.size()/samples;
      double previous=eye.transmittedV[(frameSymbols-1)*samples];
      for(size_t i=0;i<2*frameSymbols;++i) {
        const double now=eye.transmittedV[(i%frameSymbols)*samples];
        same=std::abs(now-previous)<1e-12?same+1:1;
        longest=std::max(longest,same); previous=now;
      }
      close(eye.acRunBits,double(longest),0,"longest periodic NRZ run");
      const double ui=eye.unitIntervalSeconds;
      const double decay=std::exp(-ui/tau);
      double remaining=1.;
      for(size_t i=0;i<longest;++i) remaining*=decay;
      close(eye.acRunDroopFraction,1.-remaining,1e-12,"independent run droop");
      const auto longBits=size_t(std::ceil(5.*tau/ui));
      close(eye.acFiveTauBits,double(longBits),0,"five tau duration");
      remaining=1.;
      for(size_t i=0;i<longBits;++i) remaining*=decay;
      close(eye.acFiveTauRemainingFraction,remaining,1e-11,"independent long-run state recurrence");
      check(eye.acLongModelAvailable && eye.acLongModelConverged,"isolated long step grid agreement");
      const std::array<double,3> tauMultipliers{1.,3.,5.};
      for(size_t j=0;j<tauMultipliers.size();++j)
        close(eye.acLongStepVPerV[j],gain*std::exp(-tauMultipliers[j]),0.001,
              "isolated channel RC step vs independent continuous analytical response");
      check(std::any_of(result.diagnostics.begin(),result.diagnostics.end(),
        [](const auto &d){return d.code=="BASELINE_WANDER_NOT_QUALIFIED";}),
        "periodic preview must not qualify long response");
      auto badHoldout=measured; badHoldout.transfer[5]+=Complex{0.01,0.01};
      reject([&]{(void)inspectEyeDc(badHoldout);},"held-out AC fit mismatch rejected");
      auto contradictory=measured;
      contradictory.frequencyHz.insert(contradictory.frequencyHz.begin(),0.);
      contradictory.transfer.insert(contradictory.transfer.begin(),Complex{0.5,0});
      reject([&]{(void)inspectEyeDc(contradictory);},"observed conflicting real DC rejected");
    }
    // The auto configuration does not infer a PHY; manual reproduction must
    // give the same deterministic output from the existing periodic engine.
    {
      auto autoTrace=thru(16e9,0,0.5);
      const auto automatic=automaticEyeSettings(autoTrace,true);
      auto explicitSettings=automatic;
      explicitSettings.bitRateHz=4.5e9;explicitSettings.referenceFrequencyHz=2.25e9;
      explicitSettings.analysisStopHz=10e9;
      explicitSettings.electrical={-0.2,0.2,autoTrace.stimulusOhm,autoTrace.responseOhm,0,-1,1};
      const auto autoEye=calculateEye(autoTrace,automatic);
      const auto manualEye=calculateEye(autoTrace,explicitSettings);
      close(autoEye.value->eyeHeightV,manualEye.value->eyeHeightV,1e-12,"auto/manual Eye height");
      close(autoEye.value->eyeWidthUI,manualEye.value->eyeWidthUI,1e-12,"auto/manual Eye width");
      close(autoEye.value->minimumInterpolatedReceivedV,
            manualEye.value->minimumInterpolatedReceivedV,1e-12,
            "auto/manual interpolated RX minimum");
      close(autoEye.value->maximumInterpolatedReceivedV,
            manualEye.value->maximumInterpolatedReceivedV,1e-12,
            "auto/manual interpolated RX maximum");
      close(autoEye.value->bitRateHz,4.5e9,0,"assumed rate cap");
      auto amplitude=automatic;amplitude.electrical.txLowV*=1.1;amplitude.electrical.txHighV*=1.1;
      close(calculateEye(autoTrace,amplitude).value->eyeHeightV,
        1.1*autoEye.value->eyeHeightV,1e-12,"Eye amplitude sensitivity");
    }
    std::cout<<"012_54 observed AC pole and analytical droop candidate PASS\n";
    std::cout<<"012_52 DC policy, gain oracle, AC coupling and damaged DC PASS\n";
    std::cout<<"012_46 Eye independent DFT, convolution, metrics, PRBS and resource PASS\n";
    std::cout<<"012_07 Eye deterministic golden, phase and fail-closed PASS\n";
    return 0;
  }catch(const std::exception &e) {
    std::cerr<<"012_07 Eye FAIL: "<<e.what()<<"\n";
    return 1;
  }
}
