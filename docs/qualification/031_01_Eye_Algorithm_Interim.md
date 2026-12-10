# 031_01 — Interim independent Eye algorithm qualification

Status: PARTIAL / NOT QUALIFIED FOR MERGE. No production modification or release.

Baseline v1.4.6/main: 7947e81808b9ab3729b2f4734bcdd0a2b913c0d6; tree 70333033840587c5fd3ab40487640b85b4cdc9c9. Release published 2026-12-09 08:12:42 UTC. Existing exact-baseline CI run 48249953368, quality job 148117769417: normal and sanitizer CTest each 78/78, including channel_eye_numerics; existing independent Eye CSV counts 140 + 4 + 13 pass. This is historical baseline evidence, not a new candidate run.

## Source observations
- src/channel_analysis/eye.cpp L130-172: complex linear interpolation, hard zero above cap, Hermitian symmetry; L415-424 permits cap <= Nyquist and rejects extrapolation beyond measured band.
- L535-546: rectangular NRZ with no finite TX rise/fall setting.
- L553-595: sampled threshold open interval, maximum separation; width quantization 1/samplesPerUI.
- L450-468 and L516-524: impulse-peak circular alignment, conditional measured linear phase guard.
- Existing AC model and long-step diagnostics must be preserved.

## Executed synthetic screen
Linux Python 3.13.5, NumPy 2.3.5, SciPy 1.17.0. Run python tests/audit031/compare.py and python tests/audit031/alternatives.py. Script writes comparison.csv (240 rows) and convergence.json. The actual local screen used analytical H and centered linear transitions of 0.1/0.3 UI full ramp (10-90 = 0.08/0.24 UI), 256-bit repeated PRBS7 prefix, 5 Gb/s, 0.4 V swing, caps 5/10/20/40 GHz, 128 samples/UI. Reference Fourier series at 1024 and 2048 samples/UI; same finite period, no independent duration convergence yet. Models: ideal, pure delay, lowpass, reflection, highpass, two-pole lossy. Fixed phase alignment for each model; not product delay algorithm. No production execution and no actual measured S4P/S36P. Metrics use discrete sampled envelopes; no continuous crossing, step response, physical pre/post-ringing, ISI or runtime/peak-memory gate yet. Not an instrument correlation.

| Taper | Limited caps <= 4x rate median NRMSE | Max NRMSE increase | Max normalized height-error increase | Max width-error increase UI |
|---|---:|---:|---:|---:|
| 0 | .031341101126085055 | 0 | 0 | 0 |
| .05 | .031376934799691246 | .00006638644774217568 | .00034617080525947697 | .0078125 |
| .10 | .03162594303204024 | .0005159554009562181 | .0023237461615872868 | .0078125 |
| .15 | .032243476717095695 | .0016175064318793078 | .004363193940239707 | .0078125 |
| .20 | .03324014435552862 | .003331627064962872 | .007847438368593918 | .0078125 |

Reference 1024->2048 common-grid max waveform delta / swing .0003674716678383344; max height delta .000012159421858726205 V; width .00048828125 UI. No candidate meets proposed 10% NRMSE reduction. For an exactly known spectrum and full-period L2 norm, retaining all in-band coefficients is the orthogonal projection; tapering cannot improve that norm in the noiseless ideal setting. This does not rule out regularization for noisy data or different metrics.

## Alternative candidate analytic checks
Pure delay 250 ps, frequency interval 0.1/0.25/0.5/1 GHz: midpoint complex interpolation error 0.00308267/0.01921472/0.07612047/0.29289322; known-delay deembedding and reembedding gives <=2.49e-16. Actual unknown delay estimation and general channel behavior remain unqualified. For a constructed linear threshold margin with true width 0.753 UI, sampled width at 8/16/32/64/128 samples/UI = .875/.8125/.78125/.765625/.7578125; linear boundary interpolation = .753 for this example only. Product implementation not tested by these scripts.

## Provisional decision / 031_02 scope
C + investigate D: retain default brick-wall pending full qualification. Prioritize optional finite TX transition model (preserve default rectangular), sub-sample eye-width crossing (preserve legacy contract until qualified), and phase-aware interpolation only with validated delay and safe fallback. Do not introduce unsupported phase unwrap or extrapolation. No claim of product improvement yet. Before merge: complete analytic time-domain checks, actual-channel coverage, source-matched rectangular stimulus / full metric comparison, delay/ISI/ringing/performance and reference duration convergence; rerun required CI. No private files uploaded. Container git clone failed DNS; GitHub connector read works. Existing golden tests remain intact. No PR or main merge while required evidence is missing.

## Supplemental time-domain cross-check (executed locally)
Run python tests/audit031/analytic.py. Independent exact piecewise-linear stimulus, shifted/tapped time responses, first-order analytic recurrence with periodic initial state, and two-pole cascaded response approximation at 2000 samples/UI were compared with Fourier references. Maximum normalized differences for 0.1/0.3 UI ramps respectively: thru 5.06603e-4/1.68869e-4; delay 5.06603e-4/1.68869e-4; lowpass 7.03523e-8/2.33246e-8; reflection 3.90085e-4/1.30029e-4; AC 5.06603e-4/1.68869e-4; lossy 5.05323e-7/1.70154e-7. All 12 satisfy the supplemental 0.002 normalized cross-check threshold. First-order step analytic check passes at 1e-13 absolute tolerance. This supports the synthetic Fourier reference, not production validation. Still missing measured S4P/S36P, product-matched rectangular NRZ comparison and remaining gates. The existing asymmetric.s4p fixture is not evidence of measured hardware.
