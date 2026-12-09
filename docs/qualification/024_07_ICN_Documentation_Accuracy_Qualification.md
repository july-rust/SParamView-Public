# 024_07 — ICN documentation accuracy qualification

Baseline `32c977d9ce9b403ed6191b83ad27805a7f815d7a`; PR #142, fix/022-audit-remediation. 024_06 5/5 workflows, 23/23 required jobs success: [closure receipt](https://github.com/july-rust/SParamView-Public/pull/142#issuecomment-7404582149). No main or release change.

| ID | Source review | Evidence |
|---|---|---|
| ICN-D01 | PASS | icn.hpp/cpp generic IID NRZ, not compliance/COM/BER |
| ICN-D02 | PASS | common.cpp capture/extract, trace.cpp direction, launchIcn group/mode/path checks |
| ICN-D03 | PASS | oneSidedTxPsd, Vpp/2, baud, factor 2 |
| ICN-D04 | PASS | Gaussian sigma and one-pole RX |
| ICN-D05 | PASS | interpolateTransfer/integrateInterval, complex H before norm |
| ICN-D06 | PASS | integratePanel 4/8, 2e-11, depth 20, budget/shared samples |
| ICN-D07 | PASS | group/path variances, total RSS, zero contribution |
| ICN-D08 | PASS | intersection, clipping or start >0 warning |
| ICN-D09 | PASS | automaticIcnSettings, launchIcn/showIcn, seedSpin, invalidateRequest |
| ICN-D10 | PASS | validateTrace/calculateIcn rejection and limits, GUI consent |
| ICN-D11 | PASS | IcnPlotWidget group/path samples and units |
| ICN-D12 | PASS | saveIcnCsv/saveIcnPng status, headers/units/provenance, protected save |

## Numerical evidence

Independent Python SciPy QUADPACK executed with frequencies scaled to GHz, split at measured knots, epsabs 1e-16 V² and epsrel 1e-13. Independent from production quadrature. [Baseline actual engine CI log](https://github.com/july-rust/SParamView-Public/actions/runs/47263524706/job/144808613606) shows channel_icn_numerics passed in release and sanitizer (78/78 each) and supplemental nine-grid ICN convergence PASS. Existing tests compare continuous Simpson references at rel 1e-12 and ADV-01 golden at rel 1e-10; successful test log does not emit raw engine values.

| Group | Independent reference (V RMS) | Actual engine assertion at baseline |
|---|---|---|
| N01 | H=0, 0–2 GHz, 4 GBd, 0.8 Vpp, edge=0, RX=1000 GHz: 0 V; floor −300 dB source reviewed | exact zero PASS; floor raw value not logged |
| N02 | same with H=0.1: 0.035183955419141495; Vpp doubled: 0.07036791083828299 | Simpson and 2x scaling PASS rel 1e-12 |
| N03 | H=0.1 NEXT, H=0.2 FEXT: total 0.07867371603452249, 20/80%; arithmetic 3/4 mV yields 5 mV, 36/64% | sqrt(5), 20% PASS rel 1e-12 |
| N04 | ADV-01 0–8 GHz, H=0.1, 2 GBd, 0.8 Vpp, 30 ps, RX 5 GHz; 2/3/9/65 bins: 0.038540107673562064, 0.038540107673562064, 0.03854010767356207, 0.03854010767356208. Golden 0.038540107673562055; max abs 2.082e-17 V, rel 5.402e-16 vs 1e-10. Complex knots 0/0.5/1/2 GHz H=(0.1+0.2j,0.3−0.2j,−0.1+0.4j,0.5), requested 0.25–1.6 GHz, 4 GBd, 0.8 Vpp, 80 ps, RX 1 GHz: cumulative 0.03561607635731746 / 0.05147956909717961 / 0.06277362532424653; two equal paths total 0.08877531229287663. | ADV-01 golden and upper bound PASS rel 1e-10; complex clipped Simpson/PSD/cumulative PASS rel 1e-12 |
| N05 | source-based expected warning for no DC; reject invalid Vpp/duplicates/nonfinite/grid/reference/budget/no overlap | actual existing rejection/warning/cancellation assertions PASS |

Auto reference total 0.04188774293126816 V for 0–2 GHz, H=0.1/0.2, 2/1.5 GBd, 0.4 Vpp, 30 ps, RX 2 GHz; existing Auto/manual equality and independent Simpson assertion PASS. Local clone blocked by DNS; no fresh local production C++ execution. Actual raw per-case engine readings and exact errors not emitted: numerical assertion evidence is not a fresh raw-value comparison. Final exact-head CI pending.

## Change control

EN/KO section 24.6 only, ICN historical contract amendment and this report. Existing paired display equations and guide links/images unchanged; no forbidden macro. No source/test/workflow/image modifications, fresh screenshot or private S36P physical validation. DOC-01 overall PARTIAL, other release blockers unchanged, v1.4.5 RELEASE BLOCKED. No main merge/version/tag/publication. Final CI receipt in PR comment.
