# 024_06 — ILD documentation accuracy qualification

Baseline: `2fc979a272c2861961451d1241080ca3c0287d37`; PR #142, branch fix/022-audit-remediation. Scoped source/documentation review, no runtime or release change.

| ID | Source review | Evidence |
|---|---|---|
| ILD-DOC-01 | PASS | ild.cpp calculateIld: loss-minus-fit residual, smooth trend only. |
| ILD-DOC-02 | PASS | common.cpp SourceSnapshot::capture/extract; trace.cpp computeTrace; analysis_windows.cpp launchIld: SHA/mapping, logical S21/S12 or Sdd21/Sdd12, no aggressor. |
| ILD-DOC-03 | PASS | ild.cpp magnitude and loss; ild_tests.cpp gain control; negative loss not clipped. |
| ILD-DOC-04 | PASS | ild.cpp basis/ildModelName, ild.hpp: three bases, dimensionless f/F, dB coefficients, root-linear default. |
| ILD-DOC-05 | PASS | ild.cpp normalized bandwidth-cell weights and twice-reorthogonalized QR, inclusive measured bins only. |
| ILD-DOC-06 | PASS | ild.cpp signed residual, dB. |
| ILD-DOC-07 | PASS | ild.cpp strict greater-than absolute peak, first exact tie/zero. |
| ILD-DOC-08 | PASS | ild.cpp exact squared piecewise-linear band integral, not sample RMS. |
| ILD-DOC-09 | PASS | ild.cpp automaticIldSettings; analysis_windows.cpp constructor/launchIld/showIld/invalidateRequest: observed-pole heuristic, requested settings seeded after Auto. |
| ILD-DOC-10 | PASS | analysis_windows.cpp IldPlotWidget/resultSummary/saveIldCsv: plots, GHz/dB, peak, RMS, count, actual range, CSV, detail view. |
| ILD-DOC-11 | PASS | common.cpp validateFrequency/validateTrace; ild.cpp range/sample/magnitude/rank/finite checks; GUI invalidation; no mandatory DC/standard PASS. |
| ILD-DOC-12 | PASS (source scope) | EN/KO only section 24.5; all 12 paired display equations and ordered link/image targets unchanged; no forbidden macro. Historical 012_05 text explicitly qualified by 012_44 amendment. Full tree offline integrity pending CI; fresh visual rendering not performed. |

## Independent arithmetic — 4/4 PASS

Executed JavaScript double-precision arithmetic independent of production C++ QR. Small well-conditioned models only: weighted normal equations with pivoted Gaussian elimination as an oracle, not proposed production implementation. Tolerances from tests/channel_analysis/ild_tests.cpp and tests/audit022/advanced/reference.py: 1e-10 dB sign/linear/ripple/nonuniform, exact model coefficients 1e-8 dB, residual RMS 1e-9 dB.

- NUM-01 magnitude 0.5/2 expected +6.020599913279624/-6.020599913279624 dB, residual against 5.520599913279624 expected +0.5 dB; actual 6.020599913279624, -6.020599913279624, 0.5. PASS.
- NUM-02 17 bins x=i/16, f=x*16 GHz; analytical coefficients, actual coefficients, error and RMS: [{"model":0,"expected":[2,3],"calculated":[2,3],"maxError":0,"rms":5.362886707379033e-16},{"model":1,"expected":[1,2,3],"calculated":[0.999999999999974,2.000000000000108,2.9999999999999094],"maxError":1.0791367799356522e-13,"rms":6.0446647990551874e-15},{"model":2,"expected":[1.5,2,3,0.25],"calculated":[1.500000000000012,2.0000000000000138,2.9999999999999076,0.2500000000000767],"maxError":9.237055564881302e-14,"rms":5.474067556158891e-15}]. Expected RMS zero. PASS.
- NUM-03 same grid, loss 2+3x+0.2*sin(pi*i/2); independent existing golden coefficients 2.0372093023255814, 2.925581395348837, RMS 0.1134222707483529, peak 0.2232558139534886. Actual coefficients 2.0372093023255804, 2.9255813953488388, RMS 0.11342227074835289, peak 0.2232558139534886. PASS.
- NUM-04 x=[0,0.1,0.3,0.7,1], loss=[1,3,2,5,4] dB; weights 0.05, 0.15, 0.3, 0.35, 0.15000000000000002; analytical weighted linear intercept/slope 1.8249999999999995, 3.2500000000000004; actual 1.8249999999999995, 3.2500000000000004; exact integral RMS 0.5157922708481262, independently computed two-point Gauss-Legendre RMS 0.5157922708481263, unweighted sample RMS 0.8954049363276932. PASS.

## Scope and change control

Changed only docs/USER_GUIDE_EN.md, docs/USER_GUIDE_KO.md and this report. Before: generic positive-loss wording, limited mapping/range/Auto/result/error detail, ambiguous historical contract link. After: explicit gain/sign, logical channel labels, measured-bin intersection and weighted fit, peak/RMS, Auto-to-Manual requested settings, export/failure limits, historical clarification. Existing formula source and link/image targets preserved. No new production defect established. Local clone blocked by DNS; no local C++ execution or fresh visual rendering claimed. Existing exact-head CI and offline documentation gate must pass before closure. No private S36P used. DOC-01 overall PARTIAL; unrelated gates unchanged; RELEASE BLOCKED. No main merge, version/tag or publication. Final CI evidence recorded on #143 and #142 without redundant commit.
