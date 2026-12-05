# 022 — Original 019 cache workload replay

CI #741 (0e75ca4925a9f2cc4335138ae0bb4f6717d9fda7) passed all ten nonpublication jobs, exact Qt/source audit #7, independent CodeQL #96 and file preservation #50. Core and expanded sanitizer: 78/78 each, including the new seven private-runner rejection controls. All 494 original nonprivate numerical IDs passed the scoped replay, including the revised EYE-01 acceptance criterion. No private-file pass.

## Recovered performance scope

The original 019 evidence quality/performance.py used five port/point workloads: (2,1001), (2,20001), (8,1001), (36,501), (64,1001), three trials per workload, cold import, warm cache reopen and 1/32/64 trace-read benchmark. The prior 022 paired cache harness used three different sizes, so the original workload coverage was incomplete.

The new tests/audit022/benchmark_original_cache.py retains the exact 019 synthetic Touchstone row definition and frequency grid. It adds same-runner paired Release execution against official v1.4.4, alternating order, separate caches, 90 unique measured rows, source SHA-256, cache reuse and dimensions, per-process wall/CPU/RSS and trace timings. Each of 30 executions also exports S21 and independently checks every frequency and complex sample against 0.8+j0, requiring all 15 baseline/candidate CSV pairs to match byte-for-byte. A table is written only after all cases pass. The existing 021-size paired benchmark and four Eye FFT sizes/three trials remain unchanged. These are synthetic measurements, not real-file or native GUI performance acceptance.

## Actual local harness control

Fresh GCC 14.2 Release si_cli built from the exact source archive of CI #741 (artifact 15437320320, SHA-256 b0a5af68d94c95d29150e4f81bc369a6ac0e41641ed69102579de1d4e1a9c455). The new script was run end-to-end with that same executable in both roles: 90 rows, 30 analytical checks, 15 byte-identical pairs PASS, exit 0. This controls the measurement and verification procedure only; the numbers must not be represented as a version-to-version performance comparison. CI will execute the new workload with two separately built versions, preserving the existing baseline pin. No arbitrary timing threshold is imposed without an agreed acceptance criterion.

## Outstanding

Final native responsiveness, real-data workload, original 76 physical assertions, whole-source semantic audit and final release-specific qualification remain open. The candidate is not released. The original private files were not available in the current local workspace; no synthetic replacement is accepted.

## Actual two-version result (CI #742)

The pinned official v1.4.4 and the 3a4c1d3d candidate were separately built on one runner. All 90 measured rows, 30 analytical S21 checks and 15 byte-identical pairs passed. Median end-to-end process times (ms):

| Ports / points | Cold base / candidate | Warm base / candidate | Trace benchmark base / candidate |
|---|---:|---:|---:|
| 2 / 1001 | 3.410 / 3.347 | 1.818 / 1.836 | 8.236 / 8.246 |
| 2 / 20001 | 29.943 / 29.884 | 6.753 / 6.655 | 132.893 / 132.594 |
| 8 / 1001 | 17.052 / 17.109 | 4.486 / 4.454 | 11.013 / 10.743 |
| 36 / 501 | 139.503 / 141.125 | 24.651 / 24.614 | 28.043 / 28.022 |
| 64 / 1001 | 852.337 / 861.476 | 141.337 / 140.991 | 148.324 / 147.981 |

All ratios from the CI log range from 0.9755 to 1.0116. Descriptive timings, not a user-approved SLA. The new raw CSV was accidentally omitted from the artifact upload list: the log supports the measurements, but per-trial CPU/RSS and trace timings cannot be independently recovered from this run. The upload path has been added; repeat and retain raw evidence. See [Core log](https://github.com/july-rust/SParamView-Public/actions/runs/46561436446/job/142349735319).
