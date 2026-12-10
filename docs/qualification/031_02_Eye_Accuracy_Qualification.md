# 031_02 — Eye Accuracy Improvement Qualification

## Status

IN PROGRESS — implementation candidate created; exact-head numerical qualification and required CI are pending.

## Baseline

- Repository: `july-rust/SParamView-Public`
- Base commit: `052f07eec7d499b9bdf4840952089b06a2493bb2`
- Protected release: `v1.4.6`
- Scope: Eye-specific sub-sample width and guarded phase-aware interpolation only.

## Implementation candidate

1. Eye Width uses bounded Fourier zero-padding of the periodic received waveform: 32x through a 32768-point Eye FFT and 16x at the maximum 65536-point Eye FFT. The original Nyquist cosine is split between positive and negative frequency bins to preserve real-signal trigonometric interpolation. The temporary transform is capped at the existing 2^20-sample Core FFT limit and checks cancellation during its stages.
2. The independent reference first calculates the same product-grid discrete NRZ output from the analytic channel, then evaluates its periodic Fourier series at 4096 samples/UI. It qualifies interpolation without silently changing the product's TX pulse model.
2. The Eye opening margin is evaluated across every high and low symbol at each fine phase. Entry and exit threshold crossings are linearly refined between adjacent fine-grid points.
3. Complex interpolation removes and restores a measured linear phase delay only when the existing strict phase qualification succeeds.
4. Phase-aware interpolation is disabled when the analysis cap includes discrete Nyquist, because that bin is self-conjugate and must remain real.
5. Existing complex-linear interpolation remains the fallback. AC/DC conditioning and shared TDR code are unchanged.

## Qualification

`tests/audit031_02/qualify.py` compares the product probe with an independent high-resolution NumPy Fourier-series reference of the same discrete NRZ model for 8, 16, 32, 64 and 128 Samples/UI, checks grid-aligned and non-grid-aligned pure delays, and verifies nonlinear-phase and Nyquist fallbacks.

The test reports:
- Eye Width absolute error (target <= 0.01 UI).
- Existing sampled Eye Height agreement (target <= 1% TX Vpp).
- RX waveform maximum error.
- Phase interpolation error reduction versus complex-linear interpolation.
- Guarded fallback behavior.

No external oscilloscope correlation, BER, or PHY compliance is claimed.

## Pending evidence

- Exact-head 031_02 workflow.
- Existing three-platform CI.
- Existing CodeQL checks.
- ASan/UBSan regression.
- Final memory/runtime comparison.
- PR review and merge disposition.

The official v1.4.6 tag and assets must remain unchanged. No v1.4.7 tag or release package is created by this task.
