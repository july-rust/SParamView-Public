# 024_24 — Native macOS CoreFoundation Notification Observer Lifecycle

## Final disposition
Bounded execution CLOSED; technical qualification incomplete (6 PASS, 2 NOT VERIFIED). One native submission, zero reruns. This is not a product memory leak or release-gate verdict.

- [Native run 47740786576](https://github.com/july-rust/SParamView-Public/actions/runs/47740786576): SUCCESS, job 146371247591, all 12 recorded steps successful.
- [Artifact 16027492506](https://github.com/july-rust/SParamView-Public/actions/runs/47740786576/artifacts/16027492506): actual downloaded ZIP 10,596,357 bytes, SHA-256 `83b2ed10ada4fb1d207ab1676933ebe899fe98205217438b456e85c72602d1d0` matches GitHub API; CRC PASS; 321 members, 320/320 manifest hashes independently matched, no missing/extra members.
- Diagnostic head `0fbe39e2933990bf08a2ffb94b81c07cabc69da6`; parent `9b24e930fdcc26734a53ee514ed0d2f8bfc3cb4d`; exactly three diagnostic additions. Exact product candidate `9307906cba0ba2bcd04051711c8738b6f3a6abc3`, tree `76f320f2a7873fda37659ac9839288af401eb479`; official main `7c67adf4dd8e124ae27b109a91ba4338c111be7f` unchanged.
- macOS 15.8.2 build 24H232 ARM64, Xcode 16.4, SDK 15.5, Python 3.12.10, pinned Qt 6.8.5 with 35 patches, 8 upstream ctest count. Executable/dSYM UUID receipt 57448866-33B9-324D-8CA1-D4663FB9F02F; actual executable/generated harness/fixture/project hashes independently matched post receipts. Seven runtime Qt module hash receipts agree between modes; actual module bytes not present for independent rehash.

## Controls and raw evidence
Local notification control callback log passed C01–C05. Independently checked 12 raw trace rows, five complete paired API calls (ADD A, ADD B, REMOVE A, REMOVE_ALL, deliberately retained ADD for second observer), two markers, binary/library hashes. Existing malloc method control passed; independently reviewed six raw generation histories (retained ALLOC then FREE; released ALLOC/FREE; same-address ALLOC/FREE/ALLOC then final FREE). Control establishes observed public API behavior, not comprehensive framework interception.

Both distinct processes completed 8 warm-up +10 measured cycles, Basic Metrics + ILD only. Independent parser checked 256 raw phase rows, exact phase order, monotonic clock, PID identity, warm-up and reset state, input/project hashes, cleanup receipts. Reset2 widget/children/top-widget counts 305/508/18 in both modes. Six address snapshots, 400,977 range rows reconciled by zone and byte totals. Six sampled addresses and 16 raw product history captures re-parsed; 12 transitions independently matched (9 SAME_GENERATION, 1 CONFIRMED_RELEASED, 2 NOT VERIFIED due to missing retrospective P0 histories).

| Metric | Full (PID 49263) | Idle (PID 55554) |
|---|---:|---:|
| Raw observer trace rows | 204 | 202 |
| Phase markers | 128 | 128 |
| ADD calls (complete pairs) | 38 | 37 |
| REMOVE / REMOVE_ALL | 0 / 0 | 0 / 0 |
| ADD before initial marker | 37 | 37 |
| ADD after initial marker, before first loaded marker | 1 | 0 |
| ADD in measured cycles 9–18 | 0 | 0 |
| Recorded sequence loss / overlapping calls | 0 / 0 | 0 / 0 |
| Observed ADD without observed removal | 38 | 37 |
| P0/P1/P2 enumerated live bytes | 26146560/26220528/20476128 | 18962784/18962416/14066160 |
| P0→P1 live bytes delta | +73968 | -368 |
| P1→P2 live bytes delta | -5744400 | -4896256 |
| P0→P1 private footprint delta | +4227072 | +1720320 |

All 75 product calls have matching start/end receipts and distinct observed registration tuples within each process; no captured removal, no observed repeated exact tuple. This is not a census of active observers. Six null-observer ADDs per process and three ADDs sharing one nonnull observer identifier represent distinct registration tuples, not independently verified object generations. The extra Full call is HIToolbox RegisterCallbackInternal for NSSecondaryDisplayVisChanged before first loaded marker, not a measured-cycle repeated registration. Caller modules include OS frameworks, libdispatch and libobjc; no direct application caller observed, but upstream ownership not established.

## Targeted allocation
Full address 0x11ecb6000: absent from P0 live ranges, selected at P1 (no P0 history); P1/P2 actual range 13,312 B, requested 13,272 B. Raw current ALLOC stack contains AnalysisWindowManager::openWindow → QWidget visibility → QCocoaWindow → AppKit first responder → QCocoaInputContext → NSTextInputContext → ViewBridge NSRemoteView maintainAppWideNotifications → NSNotificationCenter _addObserver → _CFXNotificationRegisterObserver → CFXNotificationRegistrarAdd → _CFXNotificationRegistrarAddObserver. Identical history at P1/P2; SAME_GENERATION, not a FREE. This is a private/NSNotificationCenter registration path, not directly associated with a captured public CF API event. It is not proven identical to the prior 14,336 B sample. No retaining owner, actual registration lifetime, direct causal link, leak or bounded-cache verdict. The observed public ADD count cannot exclude private registration churn. Idle 0x1433a1000 (4,096 B at P1) has exact FREE by P2. Four other sampled 13,824 B ranges survive all checkpoints; no verified CF notification current allocation stack in those four.

## Limits and next recommendation
Q24-05 NOT VERIFIED: product deregistration and actual observer lifetime cannot be established from zero observed removals; controls passed but private paths are uncovered. Q24-06 NOT VERIFIED: direct observer-to-allocation link absent despite verified CF notification stack and survival. Sampling by size limited to three addresses per mode, non-atomic snapshots, no independent runtime module byte rehash, no repeat ICN/Eye, no Windows ARM64 qualification or original 120-cycle gate replay. Pre-submission local compile/syntax execution not performed; actual runner preflight, C compilation and controls succeeded. No more reruns in 024_24. Proposed next isolated priority: Objective-C NSNotificationCenter observer registration/removal and ViewBridge remote-view lifecycle correlation control, not started.

MEM-05 NOT QUALIFIED; NQ-06 existing FAIL retained; #143/#145 OPEN; PR #142 draft/open/unmerged. No product edits, main merge, tag, release, version or publisher. Diagnostic branch must not merge.
