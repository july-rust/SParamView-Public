# 024_18 — Native Cocoa Cursor Profile Qualification: evidence reconciliation

**Native measurements 6/6 executed; NQ-05 PARTIAL / OPEN. Execution cycle closed; full technical qualification not COMPLETE.**

## Evidence
- Baseline 7c67adf4dd8e124ae27b109a91ba4338c111be7f; candidate 1364d7e8e7db573b3b737dd6ab4b070078b72ff5; tree e5e171e68a2e8993494d6671780286ba6cf92b5d. Diagnostic commit 5f293621f0572bf506d11a6a5bb6e14e74164879. PR #142 remains draft/open.
- [Run 47585343113](https://github.com/july-rust/SParamView-Public/actions/runs/47585343113); [smoke artifact 15960940178](https://github.com/july-rust/SParamView-Public/actions/runs/47585343113/artifacts/15960940178), SHA256 6c3c8eb7acd32b1ceac245c224af1cc198803f84aad450d717d0f6c4e031130b; [native artifact 15961352071](https://github.com/july-rust/SParamView-Public/actions/runs/47585343113/artifacts/15961352071), SHA256 893114f7546baf904145dce38bcb09db739184f348afb3fbbff14922e84dcaa6. Both independently rehashed and ZIP CRC checked. All six original trace manifest hashes and 1,470 listed internal file hashes verified.
- Smoke PASS: official recording notification at 95.841 s, exit 0, 7,624 exported sample rows and smoke_spin symbol. Native startup 2.526–3.825 s; all three paired runs recorded, actual target PID and successful exit verified.
- Same native arm64 macOS 15.8.2/Xcode 16.4 runner, patched Qt 6.8.5 SDK, 35 patches, upstream 8/8 and SVG 8/8. QtCore/QtGui/QtWidgets/Cocoa plugin trace UUIDs match across all six. Application UUIDs match respective dSYM receipts; actual binary/dSYM bytes were not archived for independent re-symbolication.
- Six raw fixtures independently match SHA256 38ffbc3c39db72e8fc0830ddc092cece48666211e0b6bbd1699a5425a511c574; 4 ports, 8193 points, 32 revisions, 320 results, 5 overlays. Font hash receipts equal. Actual 3,000 mouse handler entries, 5,982 paint entries, 2,997 last-mouse-to-next-paint samples, zero graph rebuilds.
- Baseline graph 651x197 px, candidate 651x211 px: geometry difference is a confounder. CGEvent software input is not physical HID-to-display latency.
- Prior 13 synthetic pairs (26 records) passed recorded correctness checks. Total cursor timing changes -24.98%, +18.43%, -11.85% in three separate runs; do not pool runners.

## Native results
All 11,979 raw nanosecond durations independently rechecked against median, nearest-rank P95 and maximum. Median of three per-trial statistics (not pooled):
| Metric | Baseline ms | Candidate ms | Change |
|---|---:|---:|---:|
| Mouse handler median | 0.0410625 | 0.033896 | -17.45% |
| Mouse handler P95 | 0.090584 | 0.085667 | -5.43% |
| Mouse handler max | 0.677916 | 0.314625 | -53.59% |
| Paint handler median | 0.122959 | 0.06625 | -46.12% |
| Paint handler P95 | 0.21 | 0.186834 | -11.03% |
| Paint handler max | 0.842041 | 0.629375 | -25.26% |
| Mouse-to-paint median | 1.2776875 | 0.987146 | -22.74% |
| Mouse-to-paint P95 | 2.415959 | 2.079625 | -13.92% |
| Mouse-to-paint max | 12.072875 | 7.060875 | -41.51% |

Pair medians for mouse-to-paint 1.595583→0.7373125, 0.69→1.4555835, 1.2776875→0.987146 ms. Two improve, one worsens. No consistent directional slowdown demonstrated; not proof of regression absence or cause.

## Actual stack analysis
18,277 XML rows parsed with id/ref resolution and PID/UUID validation. Inclusive weighted main-thread stack membership over the whole recording (1 ms sample weights; overlapping categories, not additive wall-clock duration): Cocoa dispatcher 91.85–95.00%; Qt event 60.33–67.49%; Qt paint/backing 41.49–46.92%; CoreAnimation 11.49–12.87%; input mouse 4.29–5.07%. Application hexadecimal unresolved frame membership 99.56–99.88%. Named PlotWidget mouse/paint frames zero despite successful symbolicate command; this is not proof those functions did not execute. Exact function-level attribution and cursor-phase cost decomposition not verified.

## Final disposition
Native recording readiness and three paired executions PASS; trace integrity and raw statistics PASS; scoped Qt/Cocoa stack distribution verified. Exact application function attribution, same graph geometry, instrumentation overhead and causal explanation remain NOT VERIFIED. No product patch justified by mixed measurements. NQ-05 stays OPEN and gating, 024_18 technical status PARTIAL. No further workflow started by this report-only commit. Remaining bounded work requires matching executable/dSYM or independently verified address map, controlled identical geometry and overhead, and cursor-phase attribution. No additional synthetic repetitions. No scope waiver, main merge, version bump, tag, release, or change to other gates.

Detailed per-trial results: [024_18_Cocoa_Cursor_Profile_Results.csv](024_18_Cocoa_Cursor_Profile_Results.csv). Original trace and raw timings remain in the linked artifact.
