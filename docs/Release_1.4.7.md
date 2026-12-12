# SParamView v1.4.7 — Eye accuracy and diagnostics

- [Official packages and SHA-256 checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.7)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Previous official release: v1.4.6](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.6)
- [031_02 Eye numerical qualification](qualification/031_02_Eye_Accuracy_Qualification.md)
- [031_02 implementation PR #149](https://github.com/july-rust/SParamView-Public/pull/149) · [031_03 GUI and documentation PR #151](https://github.com/july-rust/SParamView-Public/pull/151) · [031_04 ownership and CodeQL PR #152](https://github.com/july-rust/SParamView-Public/pull/152)

## Summary

SParamView v1.4.7 improves the numerical resolution of simulated NRZ Eye Width, makes interpolation and analysis limitations more visible, and fixes one confirmed Qt widget-lifetime defect. The existing Eye Height calculation, Touchstone input formats, project format, TDR algorithms, and ILD/ICN numerical engines are retained.

## Eye numerical accuracy

- Eye Width is evaluated from the existing periodic received waveform using bounded Fourier zero-padding and sub-sample threshold-crossing refinement. The interpolation factor is 32x for Eye FFT lengths up to 32768 points and 16x at the maximum 65536-point Eye FFT, within the existing 2^20-sample temporary FFT ceiling.
- The original Nyquist cosine is split between positive and negative frequency bins so the interpolated waveform remains real and preserves the sampled periodic signal.
- Eye opening is evaluated across the high and low symbols in a non-wrapped three-UI phase window with fixed symbol association. Both threshold crossings are linearly refined between adjacent fine-grid samples.
- Strictly qualified linear-phase data can use guarded phase de-embedding, interpolation and phase restoration. The upper source sample is included when the analysis cap falls between source frequencies. Phase-aware interpolation is disabled when the cap includes discrete Nyquist; existing complex-linear interpolation remains the fallback.
- Existing sampled Eye Height, DC conditioning, analysis-cap behavior and shared TDR code are unchanged. Cancellation checks and the bounded FFT resource limit are retained.

## Numerical qualification

The independent reference qualification covers 8, 16, 32, 64 and 128 Samples/UI, grid-aligned and off-grid pure delays, nonlinear-phase fallback and Nyquist fallback.

- Maximum synthetic Eye Width absolute error: 0.0000950512 UI, against the unchanged 0.01 UI target.
- Maximum synthetic sampled Eye Height error: 4.22e-8 V.
- Pinned public TE measured-S4P regression maximum Eye Width error: 3.73835e-7 UI. The measured channel used the complex-linear fallback; this result is numerical agreement with the independent reference, not oscilloscope correlation.
- For the two synthetic pure-delay cases, the qualified phase-aware path reduced the reported peak waveform error to approximately 1.85e-14 V. This is a bounded numerical test result, not a general performance or physical-channel claim.

## GUI, diagnostics and localization

- Eye Width display and diagnostics identify the sub-sample Fourier method rather than presenting the result as limited to the original sampled phase grid.
- Diagnostics report whether guarded phase-aware interpolation was actually used, and explain FFT/UI, analysis cap, Brick-wall band limitation and simulation assumptions.
- English, Korean and Japanese wording is aligned with the implemented behavior; focused language round-trip and diagnostics tests are retained.

## Reliability and CodeQL disposition

- The hidden TDR reflection checkbox is now parented to the TDR settings widget. It retains its hidden settings role while being released with the owning MainWindow.
- The 031_04 targeted review examined 14 resource-lifetime alerts and one missing-return alert: one real unparented-widget lifetime defect was fixed; the other 13 widget warnings were reviewed against their existing Qt parent/layout ownership chains; the reported string-conversion missing-return alert was a false positive because the function has an unconditional return.
- No blanket CodeQL suppression or unsafe manual deletion of Qt-owned widgets was introduced.

## Platforms and package contents

- Windows x64
- Windows ARM64 (native package execution)
- macOS Apple Silicon (arm64)

The release includes user and QA ZIP packages for both Windows architectures, macOS Apple Silicon ZIP and DMG packages, SHA-256 files, the corresponding Qt 6.8.5 source archive and receipt, English and Korean user guides, README_FIRST, the final release-status JSON and validation evidence.

The release workflow verifies the exact source commit, package provenance, package inventories, native package smoke tests and SHA-256 digests. The previous v1.4.6 tag and release assets remain immutable.

## Scope and limitations

SParamView remains an engineering-reference tool. Eye Diagram is a band-limited simulated NRZ analysis, not measured BER. This release does not claim IEEE/SNIA/MIPI PHY compliance, external oscilloscope correlation, or exhaustive physical-display/DPI certification. Quick TDR remains a derived preview rather than an instrument-equivalent measurement. COM remains deferred.
