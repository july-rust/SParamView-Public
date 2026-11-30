# 022 — Finite-arithmetic verdict boundary (NET-07)

**Local reproducible defect**, based on 5935e442bcdfbcbce049b8026be5a1470ec92662 production core (Linux GCC Release, UBSan with no recovery). Synthetic extreme values probe the public numerical API; these are not practical channel design targets.

| Case | Analytical expectation | Before | After |
|---|---|---|---|
| RL S11 = 0.5, f=1.25 GHz; linear limit from -1e308 dB at 1 GHz to +1e308 dB at 2 GHz | limit -5e307 dB, NG | limit +Inf, margin +Inf, OK | finite limit -5e307, margin -5e307, NG |
| Ideal 50 ohm TDR, target 1e308 ohm, tolerance 10% | tolerance 1e307 ohm, margin about -9e307 ohm, NG | margin +Inf, OK | finite tolerance and margin, NG |
| TDR target 1e308 ohm, tolerance 1000% | Unrepresentable tolerance | Overflow possible | Error |

Frequency-dependent limit interpolation now uses std::lerp with normalized frequency, collinearity check uses the same stable interpolation, and nonfinite query returns unavailable. Heatmap bin centers use std::lerp. TDR tolerance divides the larger factor by 100 before multiplication and rejects a nonfinite final tolerance. Ordinary metric signs, zero-magnitude convention, limit coverage and original tolerances retained.

Added production-core regression assertions: RL/IL extreme finite limits, redundant collinear knots, nonfinite frequency query, finite heatmap frequencies and TDR extreme/unrepresentable tolerance. Local exact-code GCC Release UBSan: 6/6 CTest suites (core, v121_ranking_tdr_range, algorithm_boundary_regressions, mapping_and_sign, cli_session_cache_cleanup, cli_strict_port_arguments) PASS. Baseline and fixed standalone reproductions agree with the analytical results above. No private source data.

**Status:** scoped local qualification only; latest native and independent 019 replay must pass. The release receipt requires NET-07 as well as all previously recorded defects. No version bump, main merge, tag or publication.
