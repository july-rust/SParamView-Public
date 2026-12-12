#pragma once
// 012_07: phase-preserving, band-limited, deterministic NRZ channel-eye model.
// Numerical exploration ONLY: never a measured eye, BER, or PHY conformance.
#include "si/channel_analysis/common.hpp"
#include <atomic>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace si::channel {

// Absolute RX linear-range comparison tolerance, applied identically to the
// original sampled waveform and the Fourier-interpolated waveform.
inline constexpr double kEyeRxRangeToleranceV = 1e-10;
// Stable provenance identifiers for the v1.4.7 sub-sample Eye Width algorithm.
inline constexpr std::string_view kEyeAlgorithmName = "Phase-preserving deterministic NRZ Eye";
inline constexpr std::string_view kEyeAlgorithmVersion = "031_02-sub-sample-phase-aware-v1";
inline constexpr std::string_view kEyeWidthCalculationMethod =
    "PERIODIC_FOURIER_ZERO_PADDED_GRID_WITH_LINEAR_THRESHOLD_CROSSING_REFINEMENT";
inline constexpr std::string_view kEyeThresholdCrossingMethod =
    "LINEAR_INTERPOLATION_OF_MINIMUM_SIGNED_THRESHOLD_MARGIN";

enum class EyeMode { Unspecified, SingleEnded, Differential };
enum class EyePattern { Alternating, Prbs7, CustomBits };

// All electrical fields default to NaN: no invented PHY voltage, termination,
// source impedance, threshold or RX input range. Voltage denotes the incident
// single-ended or differential voltage at the S-parameter reference plane.
// S21/Sdd21 is a voltage wave ratio ONLY for a matched two-port with equal Zref.
struct EyeElectrical {
  double txLowV = std::numeric_limits<double>::quiet_NaN();
  double txHighV = std::numeric_limits<double>::quiet_NaN();
  double txSourceOhm = std::numeric_limits<double>::quiet_NaN();
  double rxTerminationOhm = std::numeric_limits<double>::quiet_NaN();
  double rxThresholdV = std::numeric_limits<double>::quiet_NaN();
  double rxInputMinimumV = std::numeric_limits<double>::quiet_NaN();
  double rxInputMaximumV = std::numeric_limits<double>::quiet_NaN();
};
struct EyeSettings {
  EyeMode mode = EyeMode::Unspecified;
  EyePattern pattern = EyePattern::Prbs7;
  // NRZ referenceFrequencyHz == bitRateHz/2; analysisStopHz is independent.
  double bitRateHz = std::numeric_limits<double>::quiet_NaN();
  double referenceFrequencyHz = std::numeric_limits<double>::quiet_NaN();
  double analysisStopHz = std::numeric_limits<double>::quiet_NaN();
  EyeElectrical electrical;
  size_t fftLength = 8192;     // radix-2, sample-rate = baud * samplesPerUI
  size_t samplesPerUI = 32;    // radix-2, minimum 8, integer symbol edges
  std::vector<uint8_t> customBits;
  bool acceptLimitedDc = false; // explicit acknowledgement for >10 kHz and <100 kHz
};
// Adjusting the NRZ reference MUST also change symbol rate and UI.
EyeSettings eyeWithReferenceFrequency(EyeSettings settings, double referenceHz);

// Eye-only DC conditioning; does not alter source, TDR or other analyzers.
struct EyeDcInfo {
  double originalStartHz = 0, effectiveStartHz = 0, firstPositiveHz = 0;
  double value = 0, modelSpread = 0;
  std::string status = "ORIGINAL DC", method = "Original";
  // Classification of observed/locally reconstructed transfer, not topology.
  std::string couplingModel = "UNDETERMINED";
  bool requiresConfirmation = false, limited = false, modelSpreadAvailable = false;
  // Observed one-pole AC-like transfer, not proof of physical capacitor topology.
  bool acModel = false;
  double acPoleHz = 0, acGain = 0, acFitMaxResidual = 0;
  // Analytic one-pole droop is not full measured-channel long-pattern qualification.
};
// Throws on unsupported/invalid data; a sparse original real DC may be retained
// as unqualified, never advertised as verified physical DC.
EyeDcInfo inspectEyeDc(const ComplexTrace &trace);
// Measured-band model inspection independent of Eye's missing-DC cutoff.
// A null result does not establish DC coupling or physical topology.
std::optional<EyeDcInfo> inspectObservedAcModel(const ComplexTrace &trace);
// Deterministic engineering preview settings, never inferred PHY settings.
EyeSettings automaticEyeSettings(const ComplexTrace &trace, bool differential);
struct EyeData {
  // The complete calculation provenance travels with the numerical result.
  Provenance provenance;
  EyeDcInfo dc;
  std::vector<double> timeSeconds, transmittedV, receivedV;
  TimeSeries impulse, unitPulse;
  // Bounded full-frame selection of two-UI RX traces, including present bit-pair
  // classes and the two traces defining the maximum-height phase.
  std::vector<std::vector<double>> overlayV;
  std::vector<size_t> overlayBitIndices; // actual source symbol of each overlay
  std::vector<double> overlayPhaseUI;
  double bitRateHz = 0, referenceFrequencyHz = 0, analysisStopHz = 0;
  double unitIntervalSeconds = 0, timeStepSeconds = 0;
  size_t fftLength = 0, originalSamplesPerUI = 0;
  size_t fourierInterpolationFactor = 0, interpolatedSamplesPerUI = 0;
  double originalSampleIntervalSeconds = 0, originalGridIntervalUI = 0;
  double interpolationGridIntervalUI = 0, interpolationGridIntervalSeconds = 0;
  std::string eyeWidthCalculationMethod, thresholdCrossingMethod;
  double acTimeConstantSeconds = 0, acFrameDroopFraction = 0;
  // Ideal low-band model only. NRZ runs start from a settled opposite level.
  double acRunBits = 0, acRunDroopFraction = 0, acFiveTauBits = 0;
  double acFiveTauRemainingFraction = 0;
  // Band-limited, model-dependent isolated unit step at 1/3/5 tau. The
  // slow pole is separated analytically; two FFT grids check residual sensitivity.
  bool acLongModelAvailable = false, acLongModelConverged = false;
  std::array<double,3> acLongStepVPerV{};
  double acLongGridMaxDelta = 0;
  // Legacy field: circular impulse-peak alignment only, NOT absolute delay.
  double samplingPhaseUI = 0, estimatedDelaySeconds = 0;
  // Conditional linear-phase delay from measured samples. No independent
  // between-sample phase bound/reference-plane calibration is available.
  std::optional<double> phaseSlopeDelaySeconds;
  bool phaseAwareInterpolationUsed = false;
  double interpolationDelaySeconds = 0;
  double eyeHeightV = 0, eyeWidthSeconds = 0, eyeWidthUI = 0;
  double minimumHighV = 0, maximumLowV = 0;
  // Original discrete RX sample extrema; retained under the legacy field names.
  double minimumReceivedV = 0, maximumReceivedV = 0;
  // Full Fourier-interpolated RX extrema used by the sub-sample Eye Width path.
  double minimumInterpolatedReceivedV = 0, maximumInterpolatedReceivedV = 0;
  EyeSettings settings;
  size_t frameBitCount = 0;
  bool samplingPhaseThresholdOpen = false;
  bool complexLinearFallbackUsed = false;
  bool rxLinearRangeValidated = false;
  bool bandLimited = false, simulated = true;
  std::string victimId; // populated by the verified source adapter
  bool reverse = false;
  std::string transferParameter;
  // Deterministic worst-case sampled high/low separation for the GIVEN
  // periodic bit sequence; never an eye-mask, statistical BER, or compliance.
};
Result<EyeData> calculateEye(const ComplexTrace &through,
                             const EyeSettings &settings,
                             Provenance provenance = {},
                             const std::atomic_bool *cancelled = nullptr);
} // namespace si::channel
