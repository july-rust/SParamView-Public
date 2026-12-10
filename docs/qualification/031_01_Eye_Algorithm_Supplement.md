# 031_01 supplemental sampled NRZ qualification

Status: PARTIAL; no merge authorization. Baseline: 7947e81808b9ab3729b2f4734bcdd0a2b913c0d6. Previous report remains historical.

## Executed locally
Python 3 / NumPy 2.3.5 / SciPy 1.17.0. Run python tests/audit031/rectangular.py --out <temporary-directory>. Six analytic channels, 5 Gb/s, 0.4 V swing, 256-bit PRBS7 prefix, 32 samples/UI, 8192-point FFT, cap 5/10/20/40 GHz, five taper widths. The reference is sampled discrete NRZ with analytical H on the full simulation Nyquist grid; the Nyquist value is projected onto real for that discrete reference only. This is not a claim about a physical above-measurement-band channel. Candidate same-grid cap/window comparison isolates bandwidth error. Ordinary linear convolution of two frames compared to Fourier output: worst difference 3.885780586188048e-16 V. No C++ probe was executed locally.

| Taper | Median NRMSE at caps <=20 GHz | Max NRMSE increase | Max normalized height error increase | Max sampled width error increase UI | Max impulse peak delay error increase UI |
|---|---:|---:|---:|---:|---:|
| 0 | .07795688155286046 | 0 | 0 | 0 | 0 |
| .05 | .07800706242580513 | .000168090746164265 | .00182502763091133 | .03125 | .03125 |
| .10 | .07834469951665729 | .0010267589853917708 | .0028690490136867863 | .03125 | .03125 |
| .15 | .07915721521207214 | .002214167921099519 | .005819212846258637 | .03125 | .03125 |
| .20 | .08042048535830223 | .003162100110992022 | .008470420545457213 | .03125 | .03125 |

120 rows, no candidate achieves primary 10% NRMSE improvement. Maximum ISI error increase 0.02745060325871096 V. Width and delay are quantized to 1/32 UI; do not interpret as continuous physical error. Additional rise and pre/post excursion proxy metrics recorded in generated CSV; not formal causal/physical ringing, fall-time or long-AC accuracy qualification. Python kernel timings and traced Python allocations are exploratory only, not C++ process RSS or acceptance evidence.

Duration sensitivity at cap 4x bit rate: 256->512 UI maximum normalized transition-region difference 7.326350705133544e-6; 512->1024 UI 1.814433379307423e-6. Not proof for all channel time constants.

## C++ comparison
Targeted Linux-only workflow builds unchanged core and runs existing Eye CTest and 24 baseline probe comparisons (six models x four caps). Workflow and probe comparison are new and unverified at commit creation. Existing workflows are not modified or bypassed. The required PR CI may run its existing multi-platform gates. No merge until all mandatory checks and evidence are satisfied.

## Missing measured channel evidence
Previously shared two private S36P links returned NOT_FOUND on Dropbox metadata inspection; filename and library searches returned no matches. No measured S4P was retrieved; existing repository fixture is synthetic. Do not upload private raw files or treat synthetic data as measured. Actual-channel validation remains NOT VERIFIED. Git clone still fails DNS in local environment.

## Algorithm disposition
C (retain hard cap) for default; D candidates (sub-sample width, optional finite TX transitions, guarded delay-aware interpolation) remain proposed independent qualification tasks. No product implementation or release. Existing baseline and goldens unchanged. The new workflow is verification-only, not a release workflow.
