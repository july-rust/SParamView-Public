# 024_18 — Controlled Native Cocoa Cursor Qualification: closeout

**COMPLETE — NQ-05 PASS scoped to investigation of the previously reported macOS cursor aggregate anomaly on the pinned candidate.** The earlier large aggregate slowdown is not consistently reproduced. This is diagnostic qualification, not statistical equivalence or unconditional performance acceptance. Exact causal mechanism of the earlier outlier remains NOT VERIFIED; smaller latency shifts and tail increases cannot be excluded. No arbitrary SLA or production patch.

## Evidence identity

- Baseline `7c67adf4dd8e124ae27b109a91ba4338c111be7f`; candidate `1364d7e8e7db573b3b737dd6ab4b070078b72ff5`; tree `e5e171e68a2e8993494d6671780286ba6cf92b5d`. Isolated diagnostic commit `136d319f1844a329c2a6eb43f9632e2f098a3d24`.
- [Run 47589381474](https://github.com/july-rust/SParamView-Public/actions/runs/47589381474) SUCCESS. [Native artifact 15963043774](https://github.com/july-rust/SParamView-Public/actions/runs/47589381474/artifacts/15963043774), 93,962,256 bytes, SHA256 `32a95c8229bb1ce8d785bca0e19b04563873c983e370c8287b25f0599e96db74`; [smoke artifact 15961957342](https://github.com/july-rust/SParamView-Public/actions/runs/47589381474/artifacts/15961957342), 1,167,608 bytes, SHA256 `4c79e111a4ab8f0b26dae599b582f197c03ba389c3a6d008389c252406b30c87`. Independently rehashed both ZIPs, CRC clean; verified all six trace manifest hashes and 1,479 listed internal file sizes and hashes. Smoke official start notification at 32.455 s, exit 0, 7,971 exported rows and smoke_spin symbol.
- Same native arm64 macOS 15.8.2 / Xcode 16.4 / patched source-built Qt 6.8.5 SDK, receipt 35 patches, upstream CTest 8/8, SVG 8/8. Trace QtCore, QtGui, QtWidgets, Cocoa plugin UUIDs match each across all six. Navigation, plot, window and original navigation harness source blobs identical. Source-path-review.diff records project/preset and compact UI spacing changes; not whole-program binary identity.
- Actual diagnostic executables and DWARF archived and independently SHA256 rehashed; parsed Mach-O ARM64 headers and LC_UUID match corresponding dSYM and trace UUID. Baseline C648761E-EF11-3738-B211-A227FFFAFA02, candidate 7E2F3893-FDAA-30C5-B64E-D11A2B0387CA. Font receipts equal. All six fixture byte hashes match `38ffbc3c39db72e8fc0830ddc092cece48666211e0b6bbd1699a5425a511c574`. Four ports, 8193 points, 32 revisions, 320 results, five overlays. Plot 958x383, graph 651x197 px, DPR 1 in every trial. Actual visible target, PID, notification/arm/input ordering and successful exit checked.

## Native results

Three alternating paired trials; 3,000 received mouse handler entries, 5,989 paint entries, 2,999 last-mouse-start-to-next-paint-start samples, zero graph rebuilds. All 11,988 nanosecond durations independently recomputed (median, nearest-rank P95, maximum). Median of three trial statistics, not pooled:
| Metric | Baseline ms | Candidate ms | Change |
|---|---:|---:|---:|
| Mouse handler median | 0.041083 | 0.043375 | +5.58% |
| Mouse handler P95 | 0.070667 | 0.076375 | +8.08% |
| Mouse handler max | 1.103167 | 0.347583 | -68.49% |
| Paint handler median | 0.120458 | 0.120604 | +0.12% |
| Paint handler P95 | 0.205834 | 0.203625 | -1.07% |
| Paint handler max | 0.833167 | 2.999500 | +260.01% |
| Mouse-to-paint median | 1.337958 | 1.353271 | +1.14% |
| Mouse-to-paint P95 | 2.187875 | 2.276666 | +4.06% |
| Mouse-to-paint max | 11.344125 | 6.680667 | -41.11% |

Mouse-to-paint pair medians 1.245875→1.344459 (+7.91%), 1.340896→1.353271 (+0.92%), 1.337958→1.3690835 (+2.33%). All three increased; median-of-medians difference 0.015313 ms. P95 and maximum directions mixed. Paint maximum increased in two pairs. Do not suppress adverse results or interpret the 260% maximum ratio as sustained frame latency. CGEvent software input is not physical HID-to-display latency; handler-to-paint is not display presentation.

## Independent function attribution

22,777 XML rows, 21,376 cursor-phase rows. Reparsed id/ref, PID, UUID, ASLR address/load-address and weights. Linux LLVM Symbolizer independently matched all 375 named application address records against macOS atos; 18 other records confirmed in actual Mach-O __stubs section (not named product functions). Correct the simplistic runner 393/393 resolution count. Both tools agree on cursor-phase and PlotWidget mouse/paint weighted membership. LLVM inline chain exposes lower_bound (0–2 ms sampled weight per trial). Inclusive weighted main-thread percentages, median of three trials; overlapping categories, not additive and not elapsed wall time:
| Category | Baseline % | Candidate % |
|---|---:|---:|
| Cocoa dispatcher | 93.6548 | 93.5894 |
| Qt event | 64.4979 | 63.3630 |
| Qt paint/backing | 58.4581 | 56.9456 |
| CoreAnimation | 26.0857 | 24.9365 |
| PlotWidget mouse | 0.6223 | 0.6125 |
| PlotWidget paint | 3.4512 | 3.2864 |
| Inline lower_bound | 0.0282 | 0.0282 |
| Cursor callback / QLabel setText | 0.2546 | 0.2762 |
| Tooltip | 0.0846 | 0.0565 |

No isolated product-function sampled hot path explains the prior 39.85% aggregate increase. Coarse 1 ms sampled on-CPU stacks do not exclude waiting effects, rare tails or small shifts.

## Overhead and earlier anomaly

30 alternating 100-move hook OFF/ON calibration pairs in same instrumented binaries. Incremental ON–OFF per move median/range: baseline -4.358 us [-150.292,+258.699], candidate -76.234 us [-437.993,+256.311]. Negative estimates reflect scatter, not negative physical overhead. Cannot isolate a precise positive hook cost; no numerical correction applied. Same hooks and recorder in both variants; full Time Profiler overhead not separately measured. Calibration explicitly documents this limit.

Prior 13 synthetic pairs/26 records, correctness and zero graph rebuilds: total 30 moves -24.98% in 47498416756, +18.43% in 47521633613, -11.85% in 47579546130; #765/#766 +15.75%/+39.85% from 024_02. Compare within each run; do not pool runners or conflate synthetic total with native latency. Prior 47585343113 native comparison -22.74% had 197 vs 211 px graph-height confounder; retained historical evidence, superseded for controlled geometry. Final equal-geometry comparison is small positive median shift with variable tails, not stable reproduction of original large synthetic aggregate anomaly. Layout and timing variability are evidenced confounders, not proof of unique causal partition. No established product defect or Qt-version cause; exact original outlier mechanism unknown.

## Final disposition

NQ-05 matrix requests targeted Cocoa event/paint profiling or paired repeated instrumented test, no arbitrary SLA or unsupported code change. Both completed, with actual resolved stacks, controlled geometry, calibration, raw data, three paired native trials and independently reconciled previous synthetic evidence. Close 024_18 COMPLETE / NQ-05 scoped investigation PASS on the original anomaly's non-consistent-reproduction/variability basis. Not proof of performance equivalence, known unique root cause, or acceptance of all tail behavior. No further repetitive builds required for this scoped investigation. PR #142 remains draft/open with unchanged candidate/main; no merge, tag, version or release. Other gates unchanged. Candidate's historical 024_02 matrix remains untouched; this report and Issue #143 record scoped closure. Detailed trial CSV adjacent, original traces/raw data and symbol maps linked above.
