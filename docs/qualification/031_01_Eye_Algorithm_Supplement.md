# 031_01 — Supplemental sampled NRZ qualification (historical synthetic results)

> **Superseded for final status:** See [031_01_Final_Qualification.md](031_01_Final_Qualification.md) for completed C++ synthetic comparison, measured TE Connectivity S4P qualification, final CI, and disposition.

## Synthetic test design

Python 3, NumPy 2.3.5, SciPy 1.17.0. Six analytic channels, 5 Gb/s, 0.4 V swing, 256-bit PRBS7 prefix, 32 samples/UI, 8192-point FFT, cap 5/10/20/40 GHz, five taper widths. The reference is sampled discrete NRZ with analytical H on the full simulation Nyquist grid; the Nyquist value is projected onto real for that discrete reference only. Ordinary linear convolution of two frames compared to Fourier output: worst difference 3.885780586188048e-16 V.

| Taper | Median NRMSE at caps <=20 GHz | Max NRMSE increase | Max normalized height error increase | Max sampled width error increase UI | Max impulse peak delay error increase UI |
|---|---:|---:|---:|---:|---:|
| 0 | .07795688155286046 | 0 | 0 | 0 | 0 |
| .05 | .07800706242580513 | .000168090746164265 | .00182502763091133 | .03125 | .03125 |
| .10 | .07834469951665729 | .0010267589853917708 | .0028690490136867863 | .03125 | .03125 |
| .15 | .07915721521207214 | .002214167921099519 | .005819212846258637 | .03125 | .03125 |
| .20 | .08042048535830223 | .003162100110992022 | .008470420545457213 | .03125 | .03125 |

120 rows; no candidate achieves the proposed primary 10% NRMSE improvement. Width and delay are quantized to 1/32 UI; do not interpret as continuous physical error. Python timing and traced allocation are exploratory only.

Duration sensitivity at cap 4x bit rate: 256->512 UI maximum normalized transition-region difference 7.326350705133544e-6; 512->1024 UI 1.814433379307423e-6. This is limited to the six tested models and is not proof for all channel time constants.

## Synthetic C++ comparison

The unchanged C++ Eye core was compared with an independent numerical reference for six models and four frequency caps (24 cases). Maximum RX/impulse difference: 2.0761170560490427e-14 V. Existing Core and sanitizer CTest each passed 78/78. Existing independent Eye evidence: 140 + 4 + 13 rows PASS. The exact-head CI evidence and the separate measured S4P result are in the final qualification report.

## Interpretation

The tests support retaining the existing hard frequency cap as the default. They do not establish external oscilloscope correlation, physical BER, all-channel convergence, or product-level Eye accuracy improvement. Sub-sample threshold crossing, phase-aware interpolation, and optional finite TX transition remain follow-up implementation candidates requiring separate qualification.
