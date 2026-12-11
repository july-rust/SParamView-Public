# 031_02 — Eye Accuracy Improvement Qualification

## Status

IN PROGRESS — corrected numerical references and all native platform CI passed at head `79eea4b54e1d76cba1fd5c5b1e76caf39019a2f4`. Final source review identified an off-grid cap endpoint coverage gap in the phase-interpolation guard. The targeted correction requires exact-head requalification before merge.

## Baseline

- Repository: `july-rust/SParamView-Public`
- Base commit: `052f07eec7d499b9bdf4840952089b06a2493bb2`
- Protected release: `v1.4.6`
- Scope: Eye-specific sub-sample width and guarded phase-aware interpolation only.

## Implementation candidate

1. Eye Width uses bounded Fourier zero-padding of the periodic received waveform: 32x through a 32768-point Eye FFT and 16x at the maximum 65536-point Eye FFT. The original Nyquist cosine is split between positive and negative frequency bins to preserve real-signal trigonometric interpolation. The temporary transform is capped at the existing 2^20-sample Core FFT limit and checks cancellation during its stages.
2. The independent reference first calculates the same product-grid discrete NRZ output from the analytic channel, then evaluates its periodic Fourier series at 4096 samples/UI. It qualifies interpolation without silently changing the product's TX pulse model.
3. The Eye opening margin is evaluated across every high and low symbol at each fine phase, in a non-wrapped three-UI window with fixed symbol association. Complete openings overlapping the central UI are retained. Entry and exit crossings are linearly refined between adjacent fine-grid points.
4. Complex interpolation removes and restores a measured linear phase delay only when the existing strict phase qualification succeeds, including the upper bracketing source sample for an off-grid cap. The simulation cap and in-band delay diagnostic remain unchanged.
5. Phase-aware interpolation is disabled when the analysis cap includes discrete Nyquist, because that bin is self-conjugate and must remain real.
6. Existing complex-linear interpolation remains the fallback. AC/DC conditioning and shared TDR code are unchanged.

## Qualification

`tests/audit031_02/qualify.py` compares the product probe with an independent high-resolution NumPy Fourier-series reference of the same discrete NRZ model for 8, 16, 32, 64 and 128 Samples/UI, checks grid-aligned and non-grid-aligned pure delays, and verifies nonlinear-phase and Nyquist fallbacks.

The test reports:
- Eye Width absolute error (target <= 0.01 UI).
- Existing sampled Eye Height agreement (target <= 1% TX Vpp).
- RX waveform maximum error.
- Phase interpolation error reduction versus complex-linear interpolation.
- Guarded fallback behavior.

No external oscilloscope correlation, BER, or PHY compliance is claimed.

## Prior exact-head evidence and reference correction

- Focused workflow: https://github.com/july-rust/SParamView-Public/actions/runs/48555355028
- Native three-platform CI: https://github.com/july-rust/SParamView-Public/actions/runs/48555355027
- CodeQL: https://github.com/july-rust/SParamView-Public/actions/runs/48555354945
- File preservation: https://github.com/july-rust/SParamView-Public/actions/runs/48555354966
- Corrected synthetic reference independently recomputed against recorded C++ results: maximum width error 0.0000950512 UI (8 samples/UI), within the unchanged 0.01 UI limit. These are preliminary verification results, not the corrected workflow result.
- Added explicit half-UI, closed and fully open reference self-tests. The measured S4P width reference now uses the independently reconstructed RX waveform instead of the C++ RX output; the separate waveform agreement check remains intact.
- No production source changes in this correction.

## Corrected reference qualification (2026-12-11 KST)
 
Verified exact head: `79eea4b54e1d76cba1fd5c5b1e76caf39019a2f4`.

- Focused numerical qualification, reference unit self-tests, measured S4P and Eye sanitizer: PASS — https://github.com/july-rust/SParamView-Public/actions/runs/48668112614
- Linux core, GUI and sanitizer, Windows x64 and ARM64 (including packaged binary), macOS arm64 and release consistency: PASS — https://github.com/july-rust/SParamView-Public/actions/runs/48668112823
- CodeQL: PASS — https://github.com/july-rust/SParamView-Public/actions/runs/48668112836
- File preservation: PASS — https://github.com/july-rust/SParamView-Public/actions/runs/48668112576

| Samples/UI | Eye Width (UI) | Reference (UI) | Absolute error (UI) |
| ---: | ---: | ---: | ---: |
| 8 | 0.993172510061044 | 0.9932675612322837 | 9.505117123964624e-5 |
| 16 | 0.9988831164945283 | 0.9988854389663608 | 2.3224718325165483e-6 |
| 32 | 0.9998592834735303 | 0.9998596929789985 | 4.0950546820184286e-7 |
| 64 | 0.9998747567949302 | 0.9998746217866085 | 1.3500832174440092e-7 |
| 128 | 0.9998737240073303 | 0.9998737280265029 | 4.019172550329131e-9 |

Maximum synthetic height error 4.21974040154538e-8 V; maximum RX error 3.604995352235463e-8 V. Pure-delay phase-aware peak error 1.8485213360008856e-14 V versus legacy 7.735138343845094e-6 V (250 ps) and 8.374642537861687e-6 V (253.125 ps). For 8192 samples, the RMS reduction is at least 1 - sqrt(8192) * newPeak / oldPeak, exceeding 90% in both cases.

Measured S4P: maximum width error 3.738346356918498e-7 UI, maximum RX error 1.1352030426792226e-14 V, mapping error 3.7192730237993177e-16. Phase-aware interpolation was not used on the measured channel. Runtime 12.61–14.68 ms per calculation; process peak RSS 135404 KiB, versus prior 134868 KiB on a different runner invocation (not an isolated allocation or controlled benchmark). These results establish numerical agreement, not oscilloscope correlation or absolute propagation delay.

## Final guard correction

When the analysis cap falls between source frequencies, the upper interpolation endpoint can be above the cap. Its magnitude and phase must also pass the existing phase gate. Added a targeted 9.99 GHz cap regression with valid, phase-discontinuous and zero-magnitude 10 GHz endpoints. The original in-band delay rejection and fallback semantics are retained; no spectral bin above the cap is simulated.

## Pending evidence

- Exact-head 031_02 workflow.
- Existing three-platform CI.
- Existing CodeQL checks.
- ASan/UBSan regression.
- Final memory/runtime comparison.
- PR review and merge disposition.

The official v1.4.6 tag and assets must remain unchanged. No v1.4.7 tag or release package is created by this task.
