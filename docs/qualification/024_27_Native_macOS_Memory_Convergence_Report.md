# 024_27 — Native macOS Memory Convergence & Bounded Retention Qualification

**COMPLETE — SCOPED DIAGNOSTIC QUALIFICATION; CONTINUED_GROWTH_OBSERVED (live range count and reported live bytes); RELEASE BLOCKED.** Not a leak, owner, cache or unbounded-growth proof.

## Provenance and scope
- Candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479. Main 7c67adf4dd8e124ae27b109a91ba4338c111be7f. PR #142 draft/open/unmerged.
- Diagnostic 20827eedb5f1e98ae0ccac69bc5ae7ead6ec42d4, tree 8435714b177604b6176590ce29a2fa0b4ae740f1. Compare against 40a790493f38dce8e2d9ea8aefe960e097c66955: exactly 3 added diagnostic files, no production change. Only the detached test entrypoint was replaced.
- [Native run 47771718040](https://github.com/july-rust/SParamView-Public/actions/runs/47771718040), job 146469486513, SUCCESS; all 11 listed steps successful, one submission, no retry.
- Native macOS 15.8.2 ARM64, Xcode 16.4, Apple Clang 17.0.0, SDK 15.5, Python 3.12.10, Cocoa Qt 6.8.5 (35 patches, eight upstream CTest cases passed per SDK receipt). Same executable, fixture and seven matching Qt runtime hash receipts; actual Qt module binaries absent, so no independent module-byte rehash or independent rebuild claim.
- [Artifact 16044695381](https://github.com/july-rust/SParamView-Public/actions/runs/47771718040/artifacts/16044695381), 1,496,566 bytes. Independently downloaded actual ZIP SHA256 8e7cf2487a0c9e565fb2bcde4ca92c4ffc9977ed2cf93f3580d206bb0753b642 matches API; CRC clean; 193 unique members including manifest, 192/192 member hashes recomputed. ARM64 Mach-O header verified. Executable SHA256 4f27487da7ca8226fb45ec469db3ee61d6d47c740ee81ac7d7c7346c856af79e. Harness.cpp SHA256 415588ad29ba59365e78c6833a49ff75d96e988566b6c92c37cec0bf68a13c25, Git blob 8cd377a6689329dbbee8705b5453852f86fccb1a; harness.py blob a910f6ccc15e1a129f9a1f137fb4b2c6044eff08; both match GitHub source. Fixture SHA256 fe41e603e126f900c78477097e68242e47559da25570a1f79402bc6e4d333394; matching projects SHA256 1fb31f52f8c670ec5864f2d1fd62c9642c4df00e32a5dec22774c923b2154750.

## Workload and independent validation
Two sequential independent processes, Full PID 50315 then Idle PID 96725. Each 8 warm-up +120 measured cycles, 899 phase rows (1798 total), 10 enumeration snapshots per process (80 zone rows, four zones per snapshot, status 0). Exact row/phase sequence, PID, warm-up flag, monotonic clock, log cycle 1–128, source/project and executable hashes, all 30 metric series and every stored scalar independently reconciled using centered-sum OLS and pairwise median slopes. Measured late-reset spans 33.03715/33.065 minutes; initial-to-shutdown 2132345/2133520 ms. Full synthetic S4P 8193 points, RL/IL/NEXT/FEXT/TDR and ILD result/paint, normal event loop and reset. Idle corresponding sampling and waits, no repeated analysis. No focus suppression. 305/18/508 widgets/top-level/children at all 384 reset samples per process, zero results/revisions/workers, session removal receipts and process exit 0. Full reset2 threads 10–12, first/last 11; idle 5 constant; FDs 20/6 constant respectively. Shutdown 1 widget/top-level, zero children. Exact probe termination verified; no separate system-wide surviving descendant/process inventory. No production package or private S36P tested.

## Checkpoints: actual enumeration (bytes, counts)
P-1 is after main-window initialization, before workload. P0 after warm-up, P1–P6 after each 20 measured cycles, P7 after normal window close, P8 after object destruction before process exit. Measurements are non-atomic. Enumerated totals sum zone-reported in-use ranges; not unique allocations across all possible allocators, no address-level generation evidence.

| Point | Full bytes | Idle bytes | Full count | Idle count | Full footprint B | Idle footprint B |
|---|---:|---:|---:|---:|---:|---:|
| P-1 | 23191360 | 23153136 | 72391 | 72173 | 40176192 | 40700480 |
| P0 | 23973872 | 18945840 | 73840 | 71495 | 48794176 | 39045696 |
| P1 | 26238656 | 18945472 | 74759 | 71490 | 50006592 | 39045696 |
| P2 | 24228576 | 18945472 | 75041 | 71490 | 53348928 | 39045696 |
| P3 | 24321552 | 18945472 | 75574 | 71490 | 51055168 | 39045696 |
| P4 | 26578336 | 18945472 | 76758 | 71490 | 51350080 | 39045696 |
| P5 | 24484384 | 18945472 | 76801 | 71490 | 51268160 | 39045696 |
| P6 | 24556400 | 18945472 | 77249 | 71490 | 51382848 | 39045696 |
| P7 | 24571760 | 18983856 | 77225 | 71454 | 51415616 | 39078464 |
| P8 | 19576848 | 14080128 | 58919 | 53500 | 45533760 | 33131008 |

### Visual trend (P0–P6, actual sampled data only)
Shared scale within each pair, decimal MB, no interpolated measurements.

```mermaid
xychart-beta
    title "Enumerated live bytes (MB)"
    x-axis [0,20,40,60,80,100,120]
    y-axis "MB" 18 --> 28
    line [23.973872,26.238656,24.228576,24.321552,26.578336,24.484384,24.556400]
    line [18.945840,18.945472,18.945472,18.945472,18.945472,18.945472,18.945472]
```
First line Full; second Idle. The checkpoint table is authoritative if the renderer does not support the chart.

```mermaid
xychart-beta
    title "Enumerated live range count"
    x-axis [0,20,40,60,80,100,120]
    y-axis "Count" 70000 --> 78000
    line [73840,74759,75041,75574,76758,76801,77249]
    line [71495,71490,71490,71490,71490,71490,71490]
```
First line Full; second Idle.

### Checkpoint deltas and sparse slope
| Metric | Full P-1→P0 | Full P0→P6 | Idle P-1→P0 | Idle P0→P6 | Full minus Idle P0→P6 |
|---|---:|---:|---:|---:|---:|
| RSS B | 16613376 | 6029312 | -65536 | 0 | 6029312 |
| Footprint B | 8617984 | 2588672 | -1654784 | 0 | 2588672 |
| Reported live B | 1364720 | 1576800 | -3463296 | -112 | 1576912 |
| Enumerated B | 782512 | 582528 | -4207296 | -368 | 582896 |
| Enumerated count | 1449 | 3409 | -678 | -5 | 3414 |
| Reported block count | 43502 | 629375 | -412 | 3378 | 625997 |

Full P0→P6 zone changes: DefaultMallocZone +173856 B/+2943 ranges; MallocHelperZone +407872 B/+456 ranges (reported blocks +626423); QuartzCore +800 B/+10 ranges. Idle Default -368 B/-5 ranges, helper unchanged in enumeration despite +3382 reported blocks. Full enumerated bytes OLS over 7 equally spaced checkpoints +1051.429 B/cycle; first/middle/last40 checkpoint slopes +6367.6/+58744.0/-50548.4 B/cycle (3 points each). Enumerated count OLS +28.621 ranges/cycle, segment +30.025/+42.925/+12.275. Idle bytes overall -1.971 B/cycle, final40 zero; count overall -0.027/cycle, final40 zero. Sparse measurements cannot establish continuous trajectories or formal asymptotic convergence. Full count increased at each checkpoint from P0 to P6.
P6→P7 Full enumerated +15360 B/-24 ranges, footprint +32768 B; P7→P8 Full -4994912 B/-18306 ranges and footprint -5881856 B. Idle P6→P7 +38384 B/-36 ranges, P7→P8 -4903728 B/-17954 ranges. Full process exit receipt exists; no heap persists in that exited process, but this does not establish bounded usage during execution.

## Cycle-level analysis: reset2 measured cycles 9–128
OLS slopes in B/cycle for byte metrics. Count slopes use count/cycle. Last40 robust = Theil–Sen median of all pairwise slopes. 120 samples per metric, segments 40 each.

| Mode/metric | First→last | Delta | Overall OLS | First40 | Middle40 | Last40 | Last40 robust | Last40 min–max |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Full RSS | 137297920→139804672 | 2506752 | 29214.758 | 119148.260 | 3270.652 | 1498.537 | 7021.714 | 139493376–142409728 |
| Full footprint | 52316736→51382848 | -933888 | 11754.231 | 47069.418 | -2574.409 | -410.368 | 5461.333 | 51137088–54020672 |
| Full reported malloc live | 24833600→26483136 | 1649536 | 10665.627 | 4721.327 | 11305.351 | 12969.574 | 13056.533 | 25411120–28130096 |
| Full allocated | 47775744→50118656 | 2342912 | 22114.531 | 39034.188 | 1516.980 | 1599.976 | 1585.548 | 50020352–50118656 |
| Full reported blocks | 127738→751685 | 623947 | 5243.836 | 5250.484 | 5241.965 | 5242.060 | 5242.305 | 547224–751685 |
| Idle RSS | 117227520→117227520 | 0 | 0 | 0 | 0 | 0 | 0 | 117227520–117227520 |
| Idle footprint | 39045696→39045696 | 0 | 0 | 0 | 0 | 0 | 0 | 39045696–39045696 |
| Idle reported malloc live | 20028896→20028720 | -176 | 1.070 | -3.868 | 0 | 19.212 | 4.129 | 20028592–20031792 |
| Idle allocated | 45940736→45940736 | 0 | 0 | 0 | 0 | 0 | 0 | 45940736–45940736 |
| Idle reported blocks | 78347→81693 | 3346 | 28.151 | 28.010 | 28.113 | 28.121 | 28.103 | 80597–81693 |

Full first20/last20 medians: RSS 137043968/139755520 B; footprint 49998400/51358272 B; reported live 24965952/26117880 B. Idle footprint/RSS medians unchanged. Distinguish P0 endpoint vs first measured cycle 9 (hence different deltas); don't substitute reported malloc live bytes for enumerated bytes. Summary.json preserves all 30 original series with full statistics; independent reconciliation matched every scalar. Full/Idle time spans differ by 1671 ms over 33 min.

## Comparison with 024_19 and 024_26
[024_19 residual report](https://github.com/july-rust/SParamView-Public/blob/b91d82579eb04cf48fe73dbfca63da1a6859ef93/docs/qualification/024_19_Residual_Final_Qualification.md): old full footprint first→last +3080192 B, final40 OLS -16440.747; new first→last -933888 B, final40 -410.368 but robust +5461.333. Old reported malloc live +3611264 B, last40 +16625.938; new +1649536 B, last40 +12969.574. Old helper enumerated bytes +2524320 B/+530 ranges; new P0→P6 +407872 B/+456 ranges. Old full Default enum +184928 B/+2931 ranges, new +173856 B/+2943 ranges. Old 2 warm-ups and endpoint enumeration vs new 8 warm-ups and 10 enumeration snapshots; one fixed-order pair, different diagnostic app name/instrumentation, no controlled causal comparison. No significance claim. Old Windows ARM64 residual not retested.
[024_26 report](https://github.com/july-rust/SParamView-Public/blob/0cf97341aa0e31b2b18bb22b1baae23ab11d2061/docs/qualification/024_26_Native_macOS_Focus_Retention_Report.md): scoped normal-activation target 13272 B request (13312 B rounded range), plus 40 B request. No stack or address history in 024_27; cannot establish whether that family accounts for the additional ranges or bytes.

## Verdict and disposition
CONTINUED_GROWTH_OBSERVED, scoped to enumerated range count and aggregate reported live bytes in the measured normal workload; actual enumerated byte series fluctuates, last40 sparse slope negative, footprint late slope small/mixed depending on estimator. No proof of leak, indefinite growth, bounded cache, particular retaining owner or absence of a leak. The late live range count still rises (+491 from P4 to P6; +12.275/cycle), unlike Idle. Existing criteria in [#144](https://github.com/july-rust/SParamView-Public/issues/144) and [#145](https://github.com/july-rust/SParamView-Public/issues/145) require no residual per-cycle object growth and adjudication of sustained memory trends/retention, without invented leak SLA. No numeric acceptance threshold established by those records; no new threshold or waiver. Q27-01 through Q27-10 scoped PASS as diagnostic evidence evaluation, not technical memory acceptance; limitations explicitly recorded. Original MEM-05 NOT QUALIFIED; NQ-06 FAIL/non-PASS; v1.4.5 RELEASE BLOCKED, #143/#144/#145 open. No new run, production edit, main merge, tag or publication. Prior releases not redownloaded/rehashed in this narrow task. No automatic 024_28. Independent raw evidence verified; final document readback and repository preservation to be recorded in issue closure.
