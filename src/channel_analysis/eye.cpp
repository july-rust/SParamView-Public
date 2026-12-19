#include "si/exact_value.hpp"
#include "si/channel_analysis/eye.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iomanip>
#include <limits>
#include <numbers>
#include <sstream>
#include <utility>

namespace si::channel {
namespace {
void require(bool ok, const char *reason) {
  if (!ok) throw Error(reason);
}
void check(const std::atomic_bool *flag) {
  if (flag && flag->load(std::memory_order_relaxed)) throw Cancelled();
}
bool positive(double x) { return std::isfinite(x) && x > 0; }
bool near(double x, double y) {
  return std::abs(x-y) <= 1e-8 * std::max({1., std::abs(x), std::abs(y)});
}
bool finite(Complex x) {
  return std::isfinite(x.real()) && std::isfinite(x.imag());
}
bool closeReal(Complex x) {
  return std::abs(x.imag()) <= 1e-9 * std::max(1., std::abs(x.real()));
}
void requireRxRange(const char *waveform, double minimumV, double maximumV,
                    double declaredMinimumV, double declaredMaximumV) {
  require(std::isfinite(minimumV) && std::isfinite(maximumV),
          "Nonfinite RX waveform range");
  if(minimumV >= declaredMinimumV-kEyeRxRangeToleranceV &&
     maximumV <= declaredMaximumV+kEyeRxRangeToleranceV) return;
  std::ostringstream message;
  message << std::setprecision(9) << waveform
          << " outside declared RX linear input range ["
          << declaredMinimumV*1000. << ", " << declaredMaximumV*1000.
          << "] mV; actual minimum " << minimumV*1000.
          << " mV, maximum " << maximumV*1000.
          << " mV (absolute tolerance " << kEyeRxRangeToleranceV*1000.
          << " mV)";
  throw Error(message.str());
}
// H(f)=G*j*f/(fc+j*f). A real signed gain is appropriate only over a
// sufficiently observed low-frequency band. Use independent alternating
// samples for fit/validation. Fail closed for unobserved poles, phase delay,
// non-one-pole behavior, noisy ratios or incompatible real measured DC.
bool observedHighPass(const ComplexTrace &trace, size_t first, EyeDcInfo &dc) {
  const double f0=trace.frequencyHz[first];
  const auto z0=trace.transfer[first];
  if(std::abs(z0.real())<1e-12) return false;
  const double seed=f0*z0.imag()/z0.real();
  if(!positive(seed) || seed<2*f0 || seed>trace.frequencyHz.back()/2)
    return false;
  std::vector<double> poles;
  size_t end=first, below=0, above=0, central=0;
  while(end<trace.transfer.size() && trace.frequencyHz[end]/seed<=4.) {
    const double f=trace.frequencyHz[end];
    const auto z=trace.transfer[end];
    if(f<seed*0.75) ++below;
    if(f>seed*1.25) ++above;
    if(f/seed>=0.5 && f/seed<=2.) {
      ++central;
      if((end-first)%2==0 && std::abs(z.real())>1e-12) {
        const double p=f*z.imag()/z.real();
        if(!positive(p)) return false;
        poles.push_back(p);
      }
    }
    ++end;
  }
  if(end-first<8 || below<2 || above<2 || central<4 || poles.size()<2)
    return false;
  std::sort(poles.begin(),poles.end());
  const double pole=poles[poles.size()/2];
  if(std::abs(seed/pole-1.)>0.05 || pole<2*f0) return false;
  for(double p:poles) if(std::abs(p/pole-1.)>0.05) return false;
  double dot=0, norm=0;
  for(size_t i=first;i<end;i+=2) {
    const Complex x{0,trace.frequencyHz[i]/pole};
    const Complex b=x/(Complex{1,0}+x);
    dot+=std::real(std::conj(b)*trace.transfer[i]);
    norm+=std::norm(b);
  }
  if(!positive(norm)) return false;
  const double gain=dot/norm;
  if(!std::isfinite(gain) || std::abs(gain)<0.01 || std::abs(gain)>1.0001)
    return false;
  double maxResidual=0;
  for(size_t i=first;i<end;++i) {
    const Complex x{0,trace.frequencyHz[i]/pole};
    const Complex expected=gain*x/(Complex{1,0}+x);
    const double err=std::abs(expected-trace.transfer[i]);
    // Provisional engineering gates, not a standard or measurement uncertainty.
    // Absolute 0.001 ceiling retained; relative gate protects the low-band fit.
    if(!std::isfinite(err) || err>0.001 || err>0.02*std::abs(expected))
      return false;
    maxResidual=std::max(maxResidual,err);
  }
  // A nonzero real observed DC may be genuine. Do not overwrite it.
  const bool original=first!=0;
  if(original && closeReal(trace.transfer.front()) &&
     std::abs(trace.transfer.front().real())>1e-9) return false;
  dc.acModel=true;
  dc.couplingModel="AC_LIKE_ONE_POLE";
  dc.acPoleHz=pole;
  dc.acGain=gain;
  dc.acFitMaxResidual=maxResidual;
  dc.modelSpreadAvailable=false; // residual is distinct from legacy model spread
  dc.value=original && closeReal(trace.transfer.front()) ?
    trace.transfer.front().real():0.;
  dc.status=original?(closeReal(trace.transfer.front())?"ORIGINAL DC":"CORRECTED DC"):
    "EXTRAPOLATED DC";
  dc.method="Observed one-pole RC high-pass (AC-like); alternating-sample fit and holdout";
  if(!original || !closeReal(trace.transfer.front())) {
    dc.effectiveStartHz=f0;
    dc.requiresConfirmation=f0>10000.;
  }
  dc.limited=true; // finite observed band and unqualified long-time channel response
  return true;
}
std::vector<uint8_t> sequence(const EyeSettings &s, size_t bits) {
  std::vector<uint8_t> out(bits);
  if (s.pattern == EyePattern::Alternating) {
    for (size_t i=0; i<bits; ++i) out[i] = uint8_t(i&1u);
  } else if (s.pattern == EyePattern::Prbs7) {
    unsigned reg = 0x7f;
    for (size_t i=0; i<bits; ++i) {
      out[i] = uint8_t(reg & 1u);
      const unsigned feedback = ((reg >> 6u) ^ (reg >> 5u)) & 1u;
      reg = ((reg << 1u) | feedback) & 0x7fu;
    }
  } else if (s.pattern == EyePattern::CustomBits) {
    require(s.customBits.size() >= 16 && s.customBits.size() <= bits,
      "Eye explicit bit pattern must have 16..FFT/samplesPerUI symbols");
    for (uint8_t b : s.customBits)
      require(b==0 || b==1, "Eye pattern must be binary NRZ");
    for (size_t i=0; i<bits; ++i)
      out[i] = s.customBits[i % s.customBits.size()];
  } else {
    throw Error("Unsupported eye pattern");
  }
  const size_t ones = size_t(std::count(out.begin(),out.end(),uint8_t{1}));
  require(ones >= 8 && (bits-ones) >= 8,
    "Eye pattern needs at least 8 high and 8 low symbols");
  return out;
}
Complex rotateLinearPhase(Complex value, double frequencyHz, double delaySeconds,
                          double sign) {
  constexpr double twoPi=2.*std::numbers::pi;
  const double angle=std::remainder(sign*twoPi*frequencyHz*delaySeconds,twoPi);
  return value*std::polar(1.,angle);
}
std::vector<Complex> spectrum(const ComplexTrace &trace, double cap,
                              double sampleRate, size_t n, const EyeDcInfo &dc,
                              const std::atomic_bool *flag, bool &active,
                              std::optional<double> phaseDelay = std::nullopt) {
  std::vector<Complex> h(n, Complex{0,0});
  const double df=sampleRate / double(n);
  size_t j=0;
  for (size_t k=0; k<=n/2; ++k) {
    if (!(k&1023u)) check(flag);
    const double f=df*double(k);
    if (f > cap) break; // stated ideal zero-above-cap *simulation*; no S extrapolation
    if(k==0) {
      h[k]={dc.value,0};
    } else if(f<=dc.firstPositiveHz) {
      const size_t first=trace.frequencyHz.front()==0?1:0;
      const double a=f/dc.firstPositiveHz;
      if(phaseDelay && trace.frequencyHz.front()==0 && dc.status=="ORIGINAL DC") {
        const Complex d0{dc.value,0};
        const Complex d1=rotateLinearPhase(trace.transfer[first],
          dc.firstPositiveHz,*phaseDelay,+1.);
        h[k]=rotateLinearPhase((1-a)*d0+a*d1,f,*phaseDelay,-1.);
      } else if(dc.acModel) {
        // Anchor the model to the measured first sample, tapering only the
        // small residual to zero at DC. No modification to measured samples.
        const Complex x{0,f/dc.acPoleHz}, x0{0,dc.firstPositiveHz/dc.acPoleHz};
        const Complex b=dc.acGain*x/(Complex{1,0}+x);
        const Complex b0=dc.acGain*x0/(Complex{1,0}+x0);
        h[k]=b+a*(trace.transfer[first]-b0)+(1-a)*Complex{dc.value,0};
      } else {
        h[k]=(1-a)*Complex{dc.value,0}+a*trace.transfer[first];
      }
    } else {
      if(j==0 && trace.frequencyHz.front()==0) j=1;
      while (j+2 < trace.frequencyHz.size() && trace.frequencyHz[j+1] < f) ++j;
      require(j+1<trace.frequencyHz.size() && f<=trace.frequencyHz[j+1],
              "Eye source spectrum does not cover cap");
      const double f0=trace.frequencyHz[j], f1=trace.frequencyHz[j+1];
      const double a=(f-f0)/(f1-f0);
      if(phaseDelay) {
        const Complex d0=rotateLinearPhase(trace.transfer[j],f0,*phaseDelay,+1.);
        const Complex d1=rotateLinearPhase(trace.transfer[j+1],f1,*phaseDelay,+1.);
        h[k]=rotateLinearPhase((1-a)*d0+a*d1,f,*phaseDelay,-1.);
      } else {
        h[k]=(1-a)*trace.transfer[j]+a*trace.transfer[j+1];
      }
    }
    require(finite(h[k]), "Invalid interpolated transfer value");
    if (std::abs(h[k]) > 1.0001) active=true;
  }
  require(closeReal(h[0]) && closeReal(h[n/2]),
          "Eye DC/Nyquist imaginary component violates Hermitian FFT");
  h[0]={h[0].real(),0};
  h[n/2]={h[n/2].real(),0};
  for(size_t k=1;k<n/2;++k) h[n-k]=std::conj(h[k]);
  return h;
}
// Split H into the observed slow high-pass pole and a band-limited residual.
// Evaluate an isolated unit step by finite linear summation against the
// continuous analytical pole step, not by repeating the short FFT stimulus.
// The residual IFFT uses centered signed times; this does not establish
// physical causality, an unobserved pole bound, or instrument correlation.
std::optional<std::array<double,3>> longAcStep(
    const ComplexTrace &trace, double cap, double sampleRate, size_t n,
    const EyeDcInfo &dc, double tau, const std::atomic_bool *flag) {
  bool active=false;
  auto residual=spectrum(trace,cap,sampleRate,n,dc,flag,active);
  residual[0]=Complex{dc.acGain,0};
  const double df=sampleRate/double(n);
  for(size_t k=1;k<=n/2;++k) {
    if(!(k&1023u)) check(flag);
    // H / (jf/(fc+jf)) = H * (1-j*fc/f).
    residual[k]*=Complex{1.,-dc.acPoleHz/(df*double(k))};
    if(!finite(residual[k])) return std::nullopt;
    if(k<n/2) residual[n-k]=std::conj(residual[k]);
  }
  if(!closeReal(residual[n/2])) return std::nullopt;
  residual[n/2]=Complex{residual[n/2].real(),0};
  fft(residual,true);
  check(flag);
  constexpr std::array<double,3> multipliers{1.,3.,5.};
  std::array<double,3> step{};
  for(size_t k=0;k<n;++k) {
    if(!(k&1023u)) check(flag);
    if(!finite(residual[k])) return std::nullopt;
    const double time=(k<n/2?double(k):double(k)-double(n))/sampleRate;
    for(size_t j=0;j<step.size();++j) {
      const double elapsed=multipliers[j]*tau-time;
      if(elapsed>=0.) step[j]+=residual[k].real()*std::exp(-elapsed/tau);
    }
  }
  for(double v:step) if(!std::isfinite(v)) return std::nullopt;
  return step;
}

std::vector<double> apply(const std::vector<double> &signal,
                          const std::vector<Complex> &h,
                          const std::atomic_bool *flag) {
  std::vector<Complex> values;
  values.reserve(signal.size());
  for(double x:signal) {
    require(std::isfinite(x), "Nonfinite eye stimulus");
    values.emplace_back(x,0);
  }
  check(flag);
  fft(values,false);
  check(flag);
  for(size_t k=0;k<values.size();++k) {
    if (!(k&1023u)) check(flag);
    values[k]*=h[k];
  }
  fft(values,true);
  check(flag);
  std::vector<double> result;
  result.reserve(values.size());
  for(Complex x:values) {
    require(finite(x), "Nonfinite eye convolution output");
    result.push_back(x.real());
  }
  return result;
}
// Eye-local FFT keeps the temporary high-resolution interpolation cancellable
// without changing the shared transform contract used by other analyzers.
void fftEye(std::vector<Complex> &values,bool inverse,
            const std::atomic_bool *flag) {
  const size_t n=values.size();
  require(n>=2 && n<=(1u<<20) && std::has_single_bit(n),
          "Eye interpolation FFT exceeds the bounded radix-2 resource limit");
  for(size_t i=0;i<n;++i) {
    if(!(i&4095u)) check(flag);
    require(finite(values[i]),"Nonfinite Eye interpolation FFT input");
  }
  for(size_t i=1,j=0;i<n;++i) {
    if(!(i&4095u)) check(flag);
    size_t bit=n>>1;
    for(;j&bit;bit>>=1) j^=bit;
    j^=bit;
    if(i<j) std::swap(values[i],values[j]);
  }
  for(size_t length=2;length<=n;length<<=1) {
    check(flag);
    const double angle=(inverse?2.0:-2.0)*std::numbers::pi/double(length);
    const Complex root=std::polar(1.0,angle);
    for(size_t i=0;i<n;i+=length) {
      Complex factor{1,0};
      for(size_t j=0;j<length/2;++j) {
        if(!(j&4095u)) check(flag);
        const Complex u=values[i+j];
        const Complex v=factor*values[i+j+length/2];
        values[i+j]=u+v;
        values[i+j+length/2]=u-v;
        factor*=root;
      }
    }
  }
  if(inverse) {
    for(size_t i=0;i<n;++i) {
      if(!(i&4095u)) check(flag);
      values[i]/=double(n);
    }
  }
}
// Exact trigonometric interpolation of the sampled periodic real waveform.
// Zero-padding preserves the measured FFT bins; the original Nyquist cosine
// is split equally between its positive and negative frequency components.
struct InterpolatedWaveform {
  std::vector<Complex> samples;
  double minimumV = 0, maximumV = 0;
};
InterpolatedWaveform upsamplePeriodic(const std::vector<double> &samples,
                                      size_t factor,
                                      const std::atomic_bool *flag) {
  const size_t n=samples.size();
  require(n>=2 && (n%2)==0 && factor>=2 &&
          n<=std::numeric_limits<size_t>::max()/factor,
          "Invalid periodic Eye interpolation grid");
  const size_t m=n*factor;
  require(m<=(1u<<20),"Sub-sample Eye interpolation exceeds the shared FFT resource ceiling");
  std::vector<Complex> source(n);
  for(size_t i=0;i<n;++i) {
    if(!(i&4095u)) check(flag);
    require(std::isfinite(samples[i]),"Nonfinite received Eye sample");
    source[i]={samples[i],0};
  }
  check(flag);
  fftEye(source,false,flag);
  require(closeReal(source[n/2]),"Received Eye waveform has invalid Nyquist component");
  source[n/2]={source[n/2].real(),0};
  std::vector<Complex> expanded(m,Complex{0,0});
  const double scale=double(factor);
  expanded[0]=source[0]*scale;
  for(size_t k=1;k<n/2;++k) {
    if(!(k&4095u)) check(flag);
    expanded[k]=source[k]*scale;
    expanded[m-k]=source[n-k]*scale;
  }
  const Complex nyquist=source[n/2]*(0.5*scale);
  expanded[n/2]=nyquist;
  expanded[m-n/2]=nyquist;
  std::vector<Complex>().swap(source);
  check(flag);
  fftEye(expanded,true,flag);
  // Reuse the existing post-IFFT finiteness scan to collect the complete
  // interpolated RX range; this adds no waveform copy, second traversal or FFT.
  double minimumV=std::numeric_limits<double>::infinity();
  double maximumV=-std::numeric_limits<double>::infinity();
  for(size_t i=0;i<m;++i) {
    if(!(i&4095u)) check(flag);
    require(finite(expanded[i]),"Nonfinite sub-sample Eye interpolation");
    const double value=expanded[i].real();
    minimumV=std::min(minimumV,value);
    maximumV=std::max(maximumV,value);
  }
  return {std::move(expanded),minimumV,maximumV};
}
// A conditional delay for an approximately linear measured phase model.
// Even a small principal increment cannot prove that the physical phase
// has no hidden 2*pi wraps. Never promote this fit to absolute transit time.
std::optional<double> measuredLinearPhaseDelay(const ComplexTrace &trace,
    double cap,const std::atomic_bool *cancelled) {
  const auto &f=trace.frequencyHz;
  const auto &h=trace.transfer;
  const size_t n=size_t(std::upper_bound(f.begin(),f.end(),cap)-f.begin());
  if(n<9) return {};
  constexpr double twoPi=2*std::numbers::pi;
  const auto increment=[&](size_t k) {
    return std::remainder(std::arg(h[k])-std::arg(h[k-1]),twoPi);
  };
  double largest=0;
  for(size_t k=0;k<n;++k) {
    if(!(k&1023u)) check(cancelled);
    largest=std::max(largest,std::abs(h[k]));
  }
  if(!std::isfinite(largest) || largest==0) return {};
  long double phase=0;
  for(size_t k=1;k<n;++k) {
    if(!(k&1023u)) check(cancelled);
    if(std::abs(h[k-1])<=largest*1e-9 || std::abs(h[k])<=largest*1e-9) return {};
    const double p=increment(k);
    if(std::abs(p)>0.8*std::numbers::pi) return {};
    phase+=p;
  }
  const double delay=-double(phase)/(twoPi*(f[n-1]-f[0]));
  if(!std::isfinite(delay*1e12) || delay<0) return {};
  for(size_t k=1;k<n;++k) {
    if(!(k&1023u)) check(cancelled);
    const double p=increment(k);
    if(std::abs(p+twoPi*delay*(f[k]-f[k-1]))>1e-6*(1+std::abs(p))) return {};
  }
  return delay;
}
} // namespace

std::optional<EyeDcInfo> inspectObservedAcModel(const ComplexTrace &trace) {
  validateTrace(trace);
  EyeDcInfo dc;
  const bool original=trace.frequencyHz.front()==0;
  const size_t first=original?1:0;
  dc.originalStartHz=trace.frequencyHz.front();
  dc.effectiveStartHz=dc.originalStartHz;
  dc.firstPositiveHz=trace.frequencyHz[first];
  if(observedHighPass(trace,first,dc)) return dc;
  return std::nullopt;
}

EyeSettings automaticEyeSettings(const ComplexTrace &trace, bool differential) {
  validateTrace(trace);
  EyeSettings settings;
  settings.mode=differential?EyeMode::Differential:EyeMode::SingleEnded;
  settings.pattern=EyePattern::Prbs7;
  settings.analysisStopHz=std::min(10e9,trace.frequencyHz.back());
  settings.bitRateHz=std::min(4.5e9,settings.analysisStopHz/1.5);
  settings.referenceFrequencyHz=settings.bitRateHz/2.;
  settings.electrical={-0.2,0.2,trace.stimulusOhm,trace.responseOhm,0,-1,1};
  return settings;
}

EyeDcInfo inspectEyeDc(const ComplexTrace &trace) {
  validateTrace(trace);
  EyeDcInfo dc;
  const bool original=trace.frequencyHz.front()==0;
  const size_t first=original?1:0;
  dc.originalStartHz=trace.frequencyHz.front();
  dc.firstPositiveHz=trace.frequencyHz[first];
  dc.effectiveStartHz=dc.originalStartHz;
  const double f=dc.firstPositiveHz;
  // When the original DC is real but there is no nearby positive sample,
  // preserve the supplied DC (legacy results) without claiming continuity.
  // A nonreal or clearly inconsistent sparse DC cannot be safely repaired.
  if(original && f>=100000.) {
    require(closeReal(trace.transfer[0]), "Invalid DC; first positive frequency >=100 kHz; cannot correct");
    dc.value=trace.transfer[0].real();
    dc.limited=true;
    if(trace.transfer.size()>=3 &&
       std::abs(trace.transfer[1]-trace.transfer[2])<0.02 &&
       std::abs(trace.transfer[1].imag())<0.02)
      require(std::abs(trace.transfer[0]-trace.transfer[1])<=0.1,
              "Sparse DC discontinuity; cannot distinguish physical low-frequency response from corrupt DC");
    return dc;
  }
  require(f<100000., "Eye effective start >=100 kHz; DC extrapolation blocked");
  if(observedHighPass(trace,first,dc)) return dc;
  // Three positive samples: real part is even for a real impulse response.
  // Compare constant, linear, even-quadratic and alternate-point estimates.
  // These are local engineering checks, NOT a bound on unobserved poles.
  if(trace.transfer.size()-first<3) {
    require(original && closeReal(trace.transfer[0]),
            "Insufficient positive samples for DC extrapolation");
    dc.value=trace.transfer[0].real(); dc.limited=true; return dc;
  }
  const auto z=trace.transfer[first];
  const double f2=trace.frequencyHz[first+1], f3=trace.frequencyHz[first+2];
  const double r2=f/f2, r3=f/f3;
  const auto z2=trace.transfer[first+1], z3=trace.transfer[first+2];
  const bool separated=1-r2>1e-6 && 1-r3>1e-6;
  const bool sparse=f2>std::max(100000.,10*f) || f3>std::max(100000.,20*f);
  double estimate=z.real(), spread=std::numeric_limits<double>::infinity();
  if(separated) {
    const double linear=(z.real()-r2*z2.real())/(1-r2);
    const double even=(z.real()-r2*r2*z2.real())/(1-r2*r2);
    const double alternate=(z.real()-r3*r3*z3.real())/(1-r3*r3);
    estimate=even;
    spread=std::max({std::abs(even-z.real()),std::abs(even-linear),
                    std::abs(even-alternate)});
    // Imaginary DC inferred from linear continuation should be zero.
    const double imagIntercept=(z.imag()-r2*z2.imag())/(1-r2);
    spread=std::max(spread,std::abs(imagIntercept));
  }
  const bool stable=std::isfinite(estimate) && spread<=0.001 &&
    (!sparse || std::abs(z.imag())<=0.01);
  dc.modelSpreadAvailable=std::isfinite(spread);
  dc.modelSpread=dc.modelSpreadAvailable?spread:0;
  if(original && closeReal(trace.transfer[0]) &&
     ((stable && std::abs(trace.transfer[0].real()-estimate)<=0.001) ||
      (!stable && std::abs(trace.transfer[0]-z)<=0.01))) {
    dc.value=trace.transfer[0].real();
    dc.limited=sparse || !stable;
    if(!dc.limited && std::abs(dc.value)>std::max(0.01,10.*spread))
      dc.couplingModel="DC_LIKE_LOCAL";
    return dc;
  }
  require(stable,"DC missing or suspect; low-frequency models disagree or data insufficient");
  // A physically real but discrepant measured DC may be a genuine unobserved
  // low-frequency pole/zero (e.g. AC coupling), not a corrupt source sample.
  // Do not overwrite it based solely on extrapolation. Nonreal DC violates
  // the real-system Hermitian contract and can be replaced if the fit is stable.
  require(!original || !closeReal(trace.transfer[0]),
          "Real DC conflicts with local extrapolation; cannot distinguish corrupt DC from an unobserved pole/zero");
  dc.effectiveStartHz=f;
  dc.value=estimate;
  dc.status=original?"CORRECTED DC":"EXTRAPOLATED DC";
  dc.method="Local even-real fit; constant/linear/alternate comparison";
  dc.requiresConfirmation=f>10000.;
  dc.limited=sparse || dc.requiresConfirmation || original;
  // A locally stable, materially nonzero transfer is DC-like, but cannot
  // exclude an unobserved lower pole. Preserve uncertainty for sparse data.
  if(!sparse && std::abs(dc.value)>std::max(0.01,10.*spread))
    dc.couplingModel="DC_LIKE_LOCAL";
  return dc;
}

EyeSettings eyeWithReferenceFrequency(EyeSettings s, double referenceHz) {
  require(positive(referenceHz) && positive(2.0*referenceHz),
          "Invalid NRZ reference frequency");
  s.referenceFrequencyHz=referenceHz;
  s.bitRateHz=2.0*referenceHz;
  return s;
}
Result<EyeData> calculateEye(const ComplexTrace &trace, const EyeSettings &s,
                             Provenance provenance,
                             const std::atomic_bool *cancelled) {
  provenance.algorithm=std::string(kEyeAlgorithmName);
  provenance.version=std::string(kEyeAlgorithmVersion);
  check(cancelled);
  validateTrace(trace);
  require(s.mode==EyeMode::SingleEnded || s.mode==EyeMode::Differential,
          "Single-ended or differential channel mode must be explicitly selected");
  const bool differential=s.mode==EyeMode::Differential;
  require((differential && (trace.parameter=="Sdd21" || trace.parameter=="Sdd12")) ||
          (!differential && (trace.parameter=="S21" || trace.parameter=="S12")),
          "Eye requires confirmed THRU S21/S12 or Sdd21/Sdd12 matching selected mode");
  require(positive(s.bitRateHz) && positive(s.analysisStopHz) &&
          positive(s.referenceFrequencyHz) &&
          s.referenceFrequencyHz <= s.analysisStopHz &&
          near(s.referenceFrequencyHz,s.bitRateHz/2.0) &&
          s.analysisStopHz >= s.bitRateHz/2,
          "Invalid independent eye bit rate, reference marker or analysis cap");
  require(std::has_single_bit(s.fftLength) &&
          s.fftLength>=1024 && s.fftLength<=65536 &&
          std::has_single_bit(s.samplesPerUI) &&
          s.samplesPerUI>=8 && s.samplesPerUI<=128 &&
          s.fftLength/s.samplesPerUI>=32 &&
          s.fftLength % s.samplesPerUI==0,
          "Eye FFT/samples-per-UI resource or radix-2 contract violated");
  const double sampleRate=s.bitRateHz*double(s.samplesPerUI);
  require(positive(sampleRate) && s.analysisStopHz<=0.5*sampleRate,
          "Eye analysis cap exceeds simulated sampling Nyquist");
  const auto dc=inspectEyeDc(trace);
  require(!dc.requiresConfirmation || s.acceptLimitedDc,
          "Eye DC extrapolation above 10 kHz requires explicit acknowledgement");
  const auto phaseDelay=measuredLinearPhaseDelay(trace,s.analysisStopHz,cancelled);
  require(!phaseDelay || *phaseDelay<=double(s.fftLength/4)/
          (s.bitRateHz*double(s.samplesPerUI)),
          "Eye measured phase delay exceeds the resolvable frame; circular delay");
  // The discrete Nyquist bin is self-conjugate and must remain real. Do not
  // restore a fractional propagation phase into that bin.
  const bool nyquistIncluded=near(s.analysisStopHz,0.5*sampleRate);
  require(s.analysisStopHz>=dc.firstPositiveHz,
          "Eye analysis cap below first positive source frequency");
  require(trace.frequencyHz.back()>=s.analysisStopHz,
          "Eye source stops below selected analysis cap; no extrapolation");
  std::optional<double> interpolationDelay;
  if(phaseDelay && !nyquistIncluded) {
    // Interpolation below an off-grid cap can use the first source sample
    // above it. Qualify that endpoint too; do not extend the simulated band.
    // Keep the existing in-band phase-slope diagnostic and rejection intact.
    const double coveredCap=*std::lower_bound(trace.frequencyHz.begin(),
      trace.frequencyHz.end(),s.analysisStopHz);
    const auto coveredDelay=exactValue(coveredCap, s.analysisStopHz) ? phaseDelay :
      measuredLinearPhaseDelay(trace,coveredCap,cancelled);
    if(coveredDelay && *coveredDelay<=double(s.fftLength/4)/sampleRate)
      interpolationDelay=coveredDelay;
  }
  const auto &e=s.electrical;
  require(std::isfinite(e.txLowV) && std::isfinite(e.txHighV) &&
          e.txHighV>e.txLowV,
          "Unknown or invalid absolute TX low/high voltage");
  require(positive(e.txSourceOhm) && positive(e.rxTerminationOhm) &&
          near(e.txSourceOhm,trace.stimulusOhm) &&
          near(e.rxTerminationOhm,trace.responseOhm) &&
          near(trace.stimulusOhm,trace.responseOhm),
          "Matched TX/RX and equal real S-parameter Zref required; renormalization not implemented");
  require(std::isfinite(e.rxInputMinimumV) &&
          std::isfinite(e.rxInputMaximumV) &&
          std::isfinite(e.rxThresholdV) &&
          e.rxInputMinimumV<e.rxThresholdV &&
          e.rxThresholdV<e.rxInputMaximumV,
          "Explicit RX input linear range and threshold required");
  const size_t n=s.fftLength, spp=s.samplesPerUI, bitCount=n/spp;
  const double dt=1.0/sampleRate;
  const double ui=1.0/s.bitRateHz;
  require(positive(dt) && positive(ui) && positive(sampleRate/double(n)) &&
          std::isfinite(double(n)*dt*1e12) && std::isfinite(ui*1e12),
          "Eye time grid exceeds finite display range");
  for(double v:{e.txLowV,e.txHighV,e.rxThresholdV,e.rxInputMinimumV,e.rxInputMaximumV})
    require(std::isfinite(v*1000), "Eye electrical value exceeds finite mV range");
  require(std::isfinite((e.txHighV-e.txLowV)*1000),
          "Eye voltage swing exceeds finite mV range");
  const auto bits=sequence(s,bitCount);
  bool active=false;
  auto h=spectrum(trace,s.analysisStopHz,sampleRate,n,dc,cancelled,active,
                  interpolationDelay);
  std::vector<Complex> impulseFft=h;
  fft(impulseFft,true);
  check(cancelled);
  size_t delay=0;
  double peak=0, total=0, negativeTail=0;
  for(size_t i=0;i<n;++i) {
    if (!(i&1023u)) check(cancelled);
    require(finite(impulseFft[i]), "Nonfinite eye impulse");
    const double mag=std::norm(impulseFft[i]);
    total+=mag;
    if(mag>peak) {peak=mag;delay=i;}
    if(i>=n-2*spp) negativeTail+=mag;
  }
  require(std::isfinite(total) && std::isfinite(negativeTail) &&
          total>1e-26 && delay<=n/4,
          "Eye transfer has zero energy or unresolved circular/negative delay");
  EyeData data;
  data.provenance=provenance;
  data.settings=s;
  data.dc=dc;
  data.fftLength=n;
  data.originalSamplesPerUI=spp;
  data.originalSampleIntervalSeconds=dt;
  data.originalGridIntervalUI=1.0/double(spp);
  data.eyeWidthCalculationMethod=std::string(kEyeWidthCalculationMethod);
  data.thresholdCrossingMethod=std::string(kEyeThresholdCrossingMethod);
  if(dc.acModel) {
    data.acTimeConstantSeconds=1./(2.*std::numbers::pi*dc.acPoleHz);
    data.acFrameDroopFraction=-std::expm1(-double(n)*dt/data.acTimeConstantSeconds);
    // Compute a finite long-run diagnostic in the observed low-band model,
    // independent of the periodic FFT. No allocation proportional to tau/UI.
    size_t run=1, maxRun=1;
    for(size_t i=1;i<bits.size();++i) {
      run=bits[i]==bits[i-1]?run+1:1;
      maxRun=std::max(maxRun,run);
    }
    // The preview repeats its finite frame, so include the boundary run.
    size_t head=1, tail=1;
    while(head<bits.size() && bits[head]==bits.front()) ++head;
    while(tail<bits.size() && bits[bits.size()-1-tail]==bits.back()) ++tail;
    if(bits.front()==bits.back()) maxRun=std::max(maxRun,head+tail);
    data.acRunBits=double(maxRun);
    data.acRunDroopFraction=-std::expm1(-data.acRunBits*ui/data.acTimeConstantSeconds);
    data.acFiveTauBits=std::ceil(5.*data.acTimeConstantSeconds/ui);
    require(positive(data.acFiveTauBits),"AC long-run duration exceeds finite range");
    data.acFiveTauRemainingFraction=std::exp(-data.acFiveTauBits*ui/data.acTimeConstantSeconds);
    // An isolated long step of the measured-band residual plus the fitted RC
    // pole is separate from Eye metrics. Re-evaluate on a second FFT grid.
    const size_t otherN=n<=32768?2*n:n/2;
    const auto longA=longAcStep(trace,s.analysisStopHz,sampleRate,n,dc,
      data.acTimeConstantSeconds,cancelled);
    const auto longB=longAcStep(trace,s.analysisStopHz,sampleRate,otherN,dc,
      data.acTimeConstantSeconds,cancelled);
    if(longA && longB) {
      data.acLongModelAvailable=true;
      data.acLongStepVPerV=otherN>n?*longB:*longA;
      for(size_t j=0;j<longA->size();++j)
        data.acLongGridMaxDelta=std::max(data.acLongGridMaxDelta,std::abs((*longA)[j]-(*longB)[j]));
      // Engineering grid-agreement criterion, not a physical error bound.
      data.acLongModelConverged=data.acLongGridMaxDelta<=0.001;
    }
  }
  data.frameBitCount=bitCount;
  data.reverse=(trace.parameter=="S12" || trace.parameter=="Sdd12");
  data.transferParameter=trace.parameter;
  data.bitRateHz=s.bitRateHz;
  data.referenceFrequencyHz=s.referenceFrequencyHz;
  data.analysisStopHz=s.analysisStopHz;
  data.unitIntervalSeconds=ui;
  data.timeStepSeconds=dt;
  data.estimatedDelaySeconds=double(delay)*dt;
  data.phaseSlopeDelaySeconds=phaseDelay;
  data.phaseAwareInterpolationUsed=interpolationDelay.has_value();
  data.complexLinearFallbackUsed=!data.phaseAwareInterpolationUsed;
  data.interpolationDelaySeconds=interpolationDelay.value_or(0.);
  data.bandLimited=s.analysisStopHz<0.5*sampleRate;
  data.impulse.stepSeconds=dt;
  data.impulse.binStepHz=sampleRate/double(n);
  data.unitPulse.stepSeconds=dt;
  data.unitPulse.binStepHz=data.impulse.binStepHz;
  data.impulse.seconds.reserve(n);
  data.impulse.values.reserve(n);
  data.unitPulse.seconds.reserve(n);
  data.timeSeconds.reserve(n);
  data.transmittedV.reserve(n);
  for(size_t i=0;i<n;++i) {
    const double time=double(i)*dt;
    data.timeSeconds.push_back(time);
    data.impulse.seconds.push_back(time);
    data.unitPulse.seconds.push_back(time);
    data.impulse.values.push_back(impulseFft[i].real());
    data.transmittedV.push_back(bits[i/spp]?e.txHighV:e.txLowV);
  }
  std::vector<double> unitSymbol(n,0.);
  std::fill_n(unitSymbol.begin(),spp,1.);
  data.unitPulse.values=apply(unitSymbol,h,cancelled);
  data.receivedV=apply(data.transmittedV,h,cancelled);
  const auto minmax=std::minmax_element(data.receivedV.begin(),data.receivedV.end());
  data.minimumReceivedV=*minmax.first;
  data.maximumReceivedV=*minmax.second;
  requireRxRange("Original RX waveform",data.minimumReceivedV,
                 data.maximumReceivedV,e.rxInputMinimumV,e.rxInputMaximumV);
  std::vector<double> phaseHeights(spp);
  std::vector<bool> opens(spp,false);
  double best=-std::numeric_limits<double>::infinity();
  size_t bestPhase=0, bestHighBit=0, bestLowBit=0;
  for(size_t p=0;p<spp;++p) {
    if (!(p&15u)) check(cancelled);
    double minHigh=std::numeric_limits<double>::infinity();
    double maxLow=-std::numeric_limits<double>::infinity();
    size_t minHighBit=0, maxLowBit=0;
    for(size_t bit=0;bit<bitCount;++bit) {
      const double v=data.receivedV[(bit*spp+delay+p)%n];
      if(bits[bit]) {
        if(v<minHigh) {minHigh=v;minHighBit=bit;}
      } else if(v>maxLow) {maxLow=v;maxLowBit=bit;}
    }
    phaseHeights[p]=minHigh-maxLow;
    require(std::isfinite(phaseHeights[p]), "Nonfinite eye height");
    opens[p]=(minHigh>e.rxThresholdV && maxLow<e.rxThresholdV);
    if(phaseHeights[p]>best) {
      best=phaseHeights[p];
      bestPhase=p;
      bestHighBit=minHighBit;
      bestLowBit=maxLowBit;
      data.minimumHighV=minHigh;
      data.maximumLowV=maxLow;
    }
  }
  data.eyeHeightV=best;
  data.samplingPhaseUI=double(bestPhase)/double(spp);
  data.samplingPhaseThresholdOpen=opens[bestPhase];
  require(std::isfinite(best*1000) &&
          std::isfinite(data.minimumReceivedV*1000) &&
          std::isfinite(data.maximumReceivedV*1000) &&
          std::isfinite((data.maximumReceivedV-data.minimumReceivedV)*1000),
          "Eye result exceeds finite mV range");
  // Evaluate the complete periodic waveform on a 32x zero-padded Fourier
  // grid, then refine both threshold crossings between adjacent fine samples.
  // This interpolates the existing simulated waveform; it does not add a TX
  // edge model or claim external measurement accuracy.
  // Keep the temporary FFT at or below the existing 2^20-sample Core limit:
  // 32x for FFT lengths through 32768, 16x at the maximum 65536-point grid.
  const size_t widthOversampleFactor=std::min<size_t>(32,(1u<<20)/n);
  auto fineWaveform=upsamplePeriodic(data.receivedV,widthOversampleFactor,cancelled);
  data.minimumInterpolatedReceivedV=fineWaveform.minimumV;
  data.maximumInterpolatedReceivedV=fineWaveform.maximumV;
  requireRxRange("Fourier-interpolated RX waveform",
                 data.minimumInterpolatedReceivedV,
                 data.maximumInterpolatedReceivedV,
                 e.rxInputMinimumV,e.rxInputMaximumV);
  data.rxLinearRangeValidated=true;
  data.fourierInterpolationFactor=widthOversampleFactor;
  data.interpolatedSamplesPerUI=spp*widthOversampleFactor;
  data.interpolationGridIntervalUI=1.0/double(data.interpolatedSamplesPerUI);
  data.interpolationGridIntervalSeconds=ui*data.interpolationGridIntervalUI;
  const auto &fineReceived=fineWaveform.samples;
  const size_t phaseCount=spp*widthOversampleFactor;
  // The margin is not UI-periodic: advancing phase by one UI also advances
  // the sample into the next symbol while the decision label remains the
  // original bit. Evaluate a three-UI window with fixed symbol association
  // so both physical threshold crossings are present; never wrap phaseMargin.
  const size_t windowSize=3*phaseCount;
  std::vector<double> phaseMargin(windowSize,
      std::numeric_limits<double>::infinity());
  const auto frameSize=static_cast<std::ptrdiff_t>(fineReceived.size());
  for(size_t q=0;q<windowSize;++q) {
    if(!(q&31u)) check(cancelled);
    const auto phase=static_cast<std::ptrdiff_t>(q)-
                     static_cast<std::ptrdiff_t>(phaseCount);
    double margin=std::numeric_limits<double>::infinity();
    for(size_t bit=0;bit<bitCount;++bit) {
      const auto base=static_cast<std::ptrdiff_t>(
        (bit*phaseCount+delay*widthOversampleFactor)%fineReceived.size());
      const size_t index=static_cast<size_t>((base+phase+frameSize)%frameSize);
      const double v=fineReceived[index].real();
      margin=std::min(margin,bits[bit]?v-e.rxThresholdV:e.rxThresholdV-v);
    }
    require(std::isfinite(margin),"Nonfinite sub-sample Eye threshold margin");
    phaseMargin[q]=margin;
  }
  double longest=0.;
  const bool allOpen=std::all_of(phaseMargin.begin(),phaseMargin.end(),
    [](double v){return v>0.;});
  if(allOpen) {
    longest=double(phaseCount);
  } else {
    for(size_t start=1;start<windowSize;++start) {
      if(!(phaseMargin[start]>0. && phaseMargin[start-1]<=0.)) continue;
      size_t count=0;
      while(start+count<windowSize && phaseMargin[start+count]>0.) ++count;
      if(count==0 || start+count>=windowSize) continue;
      const double before=phaseMargin[start-1];
      const double first=phaseMargin[start];
      const double leftFraction=-before/(first-before);
      const double last=phaseMargin[start+count-1];
      const double after=phaseMargin[start+count];
      const double rightFraction=last/(last-after);
      const double startPhase=double(start)-double(phaseCount);
      const double left=startPhase-1.+leftFraction;
      const double right=startPhase+double(count)-1.+rightFraction;
      if(right>=0. && left<double(phaseCount))
        longest=std::max(longest,right-left);
    }
  }
  data.eyeWidthUI=std::clamp(longest/double(phaseCount),0.,1.);
  data.eyeWidthSeconds=data.eyeWidthUI*data.unitIntervalSeconds;
  const size_t overlayCount=std::min<size_t>(bitCount,64);
  data.overlayPhaseUI.reserve(2*spp);
  for(size_t p=0;p<2*spp;++p)
    data.overlayPhaseUI.push_back(double(p)/double(spp));
  // Keep rendering/export bounded, but select from the entire periodic frame.
  // Always retain the two actual traces defining the reported maximum height,
  // and at least one of every present adjacent-bit class (00/01/10/11).
  // The remaining traces are distributed across the frame; no voltage synthesis.
  std::vector<size_t> overlayBits;
  overlayBits.reserve(overlayCount);
  std::vector<bool> selected(bitCount,false);
  auto addBit=[&](size_t bit) {
    if(overlayBits.size()<overlayCount && !selected[bit]) {
      selected[bit]=true;
      overlayBits.push_back(bit);
    }
  };
  addBit(bestHighBit);
  addBit(bestLowBit);
  std::array<bool,4> pairSeen{};
  for(size_t bit=0;bit<bitCount;++bit) {
    if(!(bit&1023u)) check(cancelled);
    const size_t pair=2*size_t(bits[bit])+size_t(bits[(bit+1)%bitCount]);
    if(!pairSeen[pair]) {addBit(bit);pairSeen[pair]=true;}
  }
  // Start immediately after a transition so circular runs are never split.
  // Reserve the endpoint of the longest run of each bit value (ties use the
  // smallest source symbol index). The overlay remains bounded to 64.
  size_t origin=0;
  while(origin<bitCount && bits[origin]==bits[(origin+bitCount-1)%bitCount]) ++origin;
  if(origin<bitCount) {
    std::array<size_t,2> lengths{}, endpoints{};
    size_t runLength=0;
    for(size_t k=0;k<bitCount;++k) {
      const size_t bit=(origin+k)%bitCount;
      ++runLength;
      if(bits[bit]!=bits[(bit+1)%bitCount]) {
        const size_t value=bits[bit];
        if(runLength>lengths[value] || (runLength==lengths[value] && bit<endpoints[value])) {
          lengths[value]=runLength;
          endpoints[value]=bit;
        }
        runLength=0;
      }
    }
    for(size_t value=0;value<2;++value) if(lengths[value]) addBit(endpoints[value]);
  }
  for(size_t k=0;k<overlayCount;++k) addBit(k*bitCount/overlayCount);
  for(size_t bit=0;bit<bitCount && overlayBits.size()<overlayCount;++bit) addBit(bit);
  std::sort(overlayBits.begin(),overlayBits.end());
  data.overlayV.reserve(overlayCount);
  data.overlayBitIndices=overlayBits;
  for(size_t bit:overlayBits) {
    if (!(bit&15u)) check(cancelled);
    std::vector<double> segment;
    segment.reserve(2*spp);
    const size_t start=(bit*spp+delay)%n;
    for(size_t p=0;p<2*spp;++p)
      segment.push_back(data.receivedV[(start+p)%n]);
    data.overlayV.push_back(std::move(segment));
  }
  Result<EyeData> result;
  result.provenance=data.provenance;
  result.status=Status::Warning; // simulated, ideal out-of-band filter, no PHY pass
  result.diagnostics.push_back({Severity::Warning,"SIMULATED_ONLY",
     "Deterministic periodic NRZ modeled waveform, not a measured eye, BER or PHY compliance"});
  result.diagnostics.push_back({Severity::Warning,"ABSOLUTE_DELAY_NOT_QUALIFIED",
    "Impulse peak is circular frame alignment only; phase-slope estimate assumes no hidden wraps, not absolute transit time"});
  result.diagnostics.push_back({Severity::Info,"SUB_SAMPLE_EYE_WIDTH",
    "Eye Width uses bounded 16x/32x Fourier zero-padding and interpolated threshold crossings"});
  if(data.phaseAwareInterpolationUsed)
    result.diagnostics.push_back({Severity::Info,"PHASE_AWARE_INTERPOLATION",
      "Guarded linear-phase de-embedding/interpolation/restoration was applied"});
  else
    result.diagnostics.push_back({Severity::Info,"COMPLEX_LINEAR_INTERPOLATION",
      nyquistIncluded && phaseDelay ?
        "Phase-aware interpolation skipped because the analysis cap includes discrete Nyquist" :
        "Existing complex-linear interpolation retained because phase qualification was unavailable"});
  if(trace.frequencyHz.front()>0)
    result.diagnostics.push_back({Severity::Warning,"UNOBSERVED_DC_NOT_QUALIFIED",
      "Unmeasured DC and below-band poles cannot be identified by local extrapolation"});
  result.diagnostics.push_back({Severity::Info,
    dc.status=="ORIGINAL DC"?"ORIGINAL_DC":
    dc.status=="CORRECTED DC"?"CORRECTED_DC":"EXTRAPOLATED_DC",
    dc.method});
  if(dc.acModel) {
    result.diagnostics.push_back({Severity::Info,"AC_LIKE_MODEL",
      "Observed low-band one-pole high-pass fit; not proof of capacitor topology"});
    result.diagnostics.push_back({Severity::Warning,"BASELINE_WANDER_NOT_QUALIFIED",
      "Model-based long-step diagnostic only; finite periodic eye does not qualify physical long-pattern channel response"});
    if(!data.acLongModelAvailable || !data.acLongModelConverged)
      result.diagnostics.push_back({Severity::Warning,"AC_LONG_GRID_UNQUALIFIED",
        "Band-limited isolated step residual did not establish grid agreement"});
    else
      result.diagnostics.push_back({Severity::Info,"AC_LONG_GRID_AGREEMENT",
        "Band-limited isolated model step at 1/3/5 tau agrees on two FFT grids; not a physical error bound"});
    if(double(n)*dt < 5.*data.acTimeConstantSeconds)
      result.diagnostics.push_back({Severity::Warning,"AC_FRAME_SHORT",
        "FFT frame shorter than five estimated RC time constants; long response not resolved"});
  }
  if(dc.limited)
    result.diagnostics.push_back({Severity::Warning,"DC_QUALITY_LIMITED",
      "DC continuity, correction or extrapolation is limited by available low-frequency data; unobserved poles cannot be excluded"});
  if(dc.requiresConfirmation)
    result.diagnostics.push_back({Severity::Warning,"DC_FREQUENCY_ACKNOWLEDGED",
      "Effective start above 10 kHz; user acknowledged DC extrapolation limitations"});
  if(data.bandLimited)
    result.diagnostics.push_back({Severity::Warning,"IDEAL_BAND_LIMIT",
      "Above selected measured analysis cap, H is set to zero for simulation ONLY; unknown physical response"});
  if(negativeTail/total > 0.02)
    result.diagnostics.push_back({Severity::Warning,"PRECURSOR_ENERGY",
      "Circular impulse has significant negative-time/precursor tail; causality not qualified"});
  if(active)
    result.diagnostics.push_back({Severity::Warning,"GAIN_ABOVE_UNITY",
      "Transfer magnitude exceeds unity; passivity has not been independently verified"});
  if(!data.samplingPhaseThresholdOpen && data.eyeWidthUI>0)
    result.diagnostics.push_back({Severity::Warning,"MAX_HEIGHT_PHASE_NOT_THRESHOLD_OPEN",
      "Maximum separation phase does not satisfy the declared threshold; not a valid decision phase"});
  if(data.eyeHeightV<=0 || data.eyeWidthUI==0)
    result.diagnostics.push_back({Severity::Warning,"CLOSED_EYE",
      "Simulated eye is closed at declared RX threshold; no numerical pass/fail compliance"});
  result.diagnostics.push_back({Severity::Info,"PERIODIC_FRAME",
    "Finite repeated FFT frame; sampled width and pattern-dependent separation, not continuous-time or statistical eye"});
  result.value=std::move(data);
  return result;
}
} // namespace si::channel
