# 022 — TDR representable time-grid and numerical boundary (NET-08)

Baseline source ad0b4c17919002873d7ff2348b913d3265a69834 was obtained from the exact source archive of [source audit #4](https://github.com/july-rust/SParamView-Public/actions/runs/46519229528/artifacts/15425884805). Outer SHA-256 0c1615ec797e96eec67932a907fa974bb303e91a0c6f8ab0ac6b25a55ef593e4. Synthetic reproduction only; values outside normal engineering ranges deliberately exercise the public API.

GCC C++20 -O1 -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all:

| Input | Baseline | Corrected |
|---|---|---|
| Eight uniform frequencies 0 to 1e308 Hz, S11=0, 50 ohm | GOOD, sixteen repeated zero time values, OK | UNSUITABLE, empty waveform, N/A |
| Frequencies 0,1,2,3,4,5,6,1e308 Hz, spike S11=.5 at 3 Hz | UBSan: -nan outside representable unsigned long range (tdr.cpp:61) | UNSUITABLE, empty waveform, N/A |
| Normal 0..7 GHz ideal reflection | Reference control | GOOD, strictly positive 0.5/7e9 s spacing, OK |
| Finite subnormal 0..7e-310 Hz | Boundary | UNSUITABLE, N/A |
| Direct API NaN complex input | Error in later interpolation | UNSUITABLE, empty waveform before FFT |

Reject unrepresentable angular frequency, transform sample spacing/window, nonfinite grid indices and interpolation/integration results before use. Bound the direct-transform integer indices before conversion. Preserve normal FFT and quadrature methods, cancellation, singular-impedance NaN convention and all previous physical assumptions. Add float-cast-overflow to the existing sanitizer flags only, not Release binaries.

Actual local corrected six suite executions: core (1140 assertions), algorithm_boundary_regressions (59), v116_core_hardening (33), v121_ranking_tdr_range (52), termination_circuits (15688), and performance cache/cancellation/single-flight (PASS). Source and tests uploaded with matching locally computed Git blob hashes. Exact-head CI and independent replay remain required. Not a final release qualification.
