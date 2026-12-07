# 024_22 — Native macOS live allocation ownership attribution

**EXECUTION CLOSED / DIAGNOSTIC EVIDENCE VERIFIED / OWNERSHIP PARTIAL / MEM-05 NOT QUALIFIED / NQ-06 FAIL RETAINED.**

Candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479; diagnostic head e9b0fd11744f5307f902c27d4adba48254b82938. [Native run 47718199558](https://github.com/july-rust/SParamView-Public/actions/runs/47718199558) SUCCESS, 37m56s, macOS 15.8.2 ARM64, Apple clang 17, SDK 15.5, Qt 6.8.5/35 patches, upstream 8 CTest + 8 SVG rows. Actual downloaded [artifact 16016863947](https://github.com/july-rust/SParamView-Public/actions/runs/47718199558/artifacts/16016863947) 12,284,677 bytes, SHA256 59d6a625303d3ceda9e978bd6a651209837388867b2ff58ee2fe81856e87e216 matches API; ZIP CRC PASS; 291 members, 290/290 manifest hashes, no missing or mismatched files. Executable and dSYM independently parsed as ARM64 Mach-O, UUID B2D1E090-7409-30E9-A525-A3920959B77C. Executable, harness, fixture and project hashes independently matched receipts; distinct PIDs 52862/64966, same seven Qt runtime hash receipts (runtime module bytes not included, not independently hashed), session removed receipts. 396 raw phase rows, 56 total cycles (8 warm-up +20 measured per mode), all reset state empty. Original repeated workload is basic metrics + ILD only; ICN/Eye not exercised. This is an instrumented test entrypoint using candidate product code, not packaged binary.

## Independent snapshot reconciliation
| Mode / metric | P0 | P1 | P2 | P1−P0 |
|---|---:|---:|---:|---:|
| Full enumerated ranges | 73927 | 74566 | 55868 | +639 |
| Full enumerated B | 24003664 | 24157264 | 19832896 | +153600 |
| Idle enumerated ranges | 71480 | 71475 | 53479 | −5 |
| Idle enumerated B | 18955088 | 18954720 | 14067168 | −368 |
| Full physical footprint B | 100633344 | 99732224 | 93309696 | −901120 |
| Idle physical footprint B | 87051008 | 88771328 | 84691712 | +1720320 |
| Full reported malloc blocks | 399490 | 870180 | 853237 | +470690 |
| Idle reported malloc blocks | 277839 | 434747 | 418583 | +156908 |
| Full OS threads | 10 | 11 | 8 | +1 |
| Idle OS threads | 3 | 3 | 5 | 0 |

Six raw address snapshots, four zones each, 400795 total range rows, no duplicate addresses within snapshots; per-zone counts/bytes and totals independently recomputed. Full gross positive address/size difference 1283072 B, gross negative 1129472 B, net +153600 B. Idle 13344/13712 B, net −368 B. Different generations at same address are not inferable from range equality. Full sample positive coverage 555008/1283072 = 43.256%; idle 8192/13344 = 61.391%. Coverage is gross address/size difference, not net retained bytes or ownership coverage. Full widgets/top widgets/children 305/18/508 at both reset checkpoints, P2 1/1/0; same for idle. Non-atomic snapshots and diagnostic allocation effects remain.

## Independent address-history verification

11 distinct addresses (5 full, 6 idle), 24 raw history captures. Independently matched exact ALLOC/FREE address headers, size, alternating sequence, full event-line identity and snapshot presence. 22 checkpoint transitions: 6 confirmed released, 5 same generation, 2 absent at both, 9 NOT VERIFIED (P0 history not collected for retrospective samples). 50 VM_ALLOC headers in raw histories excluded from heap event comparison; no comprehensive thread VM ownership or residency attribution. No exact sampled address matches a recorded QObject object start. All runner ownership fields remain UNATTRIBUTED; allocation paths independently classified separately.

Full largest P1 newcomer 524288 enumerated B (515200 requested B) is PlotWidget::paintEvent (navigation.cpp:254) → QPixmap/QImageData::create; P2 exact generation FREE through QObjectPrivate::deleteChildren → PlotWidget::~PlotWidget (app.hpp:67) → QPixmap/QImageData destructors. This directly establishes destruction-linked release for this sampled allocation, not a general current retaining-reference graph or bounded cache proof. The full P0 524288-B sample also freed by P1, with extensive intervening address reuse. Idle 524288-B plot sample likewise released at P2. Full two new P1 samples of 16384 and 14336 B remain same generation at P2; allocation paths CoreText glyph shaping and CoreFoundation notification registration respectively; ownership unknown. Full/idle 360448-B HarfBuzz/font-table samples remain P1→P2 same generation; P0→P1 generation not verified. Idle 4096-B autorelease pool and two 2048-B diagnostic JSON samples released by P2. Distinguish diagnostic allocations from product allocations. No leak or bounded-cache conclusion. See CSV register.

## Disposition and execution deviations
Two failed submissions (47715211877 Qt macro conflict; 47715240992 diagnostic checkpoint timeout) followed by one successful recovery. Three submissions exceed original one-workflow cap; no further rerun. Recovery only changed diagnostic timeout, original workload and technical gates retained. Actual sample ownership NOT VERIFIED, 120-cycle original gate unchanged; no direct Windows ARM64 requalification. 024_22 bounded experiment and evidence/reporting closed, technical qualification incomplete. MEM-05 NOT QUALIFIED, NQ-06 FAIL, #145 OPEN, #143 OPEN, PR #142 draft/open/unmerged, main 7c67adf4dd8e124ae27b109a91ba4338c111be7f unchanged. No product edits, merge, tag, version change or release.
