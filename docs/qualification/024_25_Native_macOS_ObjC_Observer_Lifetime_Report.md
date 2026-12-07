# 024_25 — EXECUTION CLOSED / TECHNICAL QUALIFICATION INCOMPLETE

## Scope and provenance

Product candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479. Main 7c67adf4dd8e124ae27b109a91ba4338c111be7f; PR #142 draft/open/unmerged; issues #143/#145 open, independently re-read at closure. Diagnostic branch only. No product edit, main merge, tag, version change or release.

Three submissions, explicitly disclosed:
- [Run #1]( https://github.com/july-rust/SParamView-Public/actions/runs/47752040006): failure, SEL integer cast rejected with -Werror. [Original failure record]( https://github.com/july-rust/SParamView-Public/commit/cbb0d7ae0f7fe9c01f0fe55d921163cfa59e7774). 
- [Run #2]( https://github.com/july-rust/SParamView-Public/actions/runs/47753898128): selector-name encoding fixed native compile; baseline/instrumented callback and deallocation passed; correspondence parser failed on three nested public removal delegations. Artifact 16030792455 and original failure evidence retained. 
- [Run #3]( https://github.com/july-rust/SParamView-Public/actions/runs/47754099516): SUCCESS, exact diagnostic commit bbcb00b24d0a57b49b85aadb40b0f662d3b1ad55, job 146413416175. Parser counts proven one-to-one same-thread nested REMOVE_ALL→REMOVE delegation only once; raw evidence retained, other overlaps ambiguous. Additional submissions were corrective diagnostic iterations under the renewed execution request, beyond original one-run limit; no acceptance threshold or product workload expansion.

## Independent artifact verification

[Artifact 16031659834](https://github.com/july-rust/SParamView-Public/actions/runs/47754099516/artifacts/16031659834), 11230434 bytes, SHA256 d3006a788e3865e5c71cc52f573d4a004ae5d3dc6962b19414995560abbbc48d matched API; ZIP CRC PASS; exact inventory 321/321 manifest SHA256s, 322 members including manifest. Independently parsed raw CSV pairs, sequence/PID/clock/loss, delegation relationships, observed ledger, raw phase markers, six zone range snapshots (401282 range rows), 16 product malloc_history outputs and sample transitions; receipt/probe/harness/source/project hashes matched where bytes present. Raw generation-control histories and snapshot receipts establish address reuse and release; generation-control check 02421-09 is PENDING_FINALIZE in embedded receipt, not claimed as complete 024_21 qualification. Seven Qt runtime module hash receipts match Full/Idle; module original bytes absent, so independent runtime byte verification NOT VERIFIED.

## Control and workload

Native Objective-C compile, baseline and instrumented observable callback/deallocation controls PASS. Selector text and returned block token verified in controlled events. Control raw 25 rows, 11 complete API pairs, 3 marker rows; 3 proven delegated removals, 8 logical operations (4 adds/4 removals), no remaining controlled registration. No strong observer/token references in diagnostic tracer; control demonstrates tested behavior only, not zero instrumentation effect or complete observer lifetime coverage.

Full and Idle separate processes (PIDs 48319/55064); each 8 warm-up + 10 measured cycles, Basic+ILD only, 128 phase rows each. Source/project hashes, cleanup/session absence receipts and reset state reconciled. No repeated ICN/Eye, actual private S36P or Windows ARM64 qualification.

| metric | Full | Idle |
|---|---:|---:|
| Raw trace rows | 14182 | 914 |
| Complete API pairs | 7027 | 393 |
| ADD selector | 746 | 134 |
| ADD_BLOCK | 1597 | 139 |
| REMOVE named | 3043 | 81 |
| REMOVE_ALL | 1641 | 39 |
| Proven delegated removals (subset of REMOVE) | 1605 | 39 |
| Logical call count after delegation | 5422 | 354 |
| Overlapping calls not resolved by delegation | 72 | 0 |
| Observed unmatched removal events | 1197 | 35 |
| Events classified NOT_VERIFIED | 234 | 0 |
| Remaining observed ledger keys | 410 | 227 |
| Of remaining keys: ambiguous | 15 | 0 |
| Recorded loss | 0 | 0 |

These are observed public API ledger events, not a census of live observer objects. The Full ledger has unresolved overlaps/ambiguities, possible pointer reuse, subclass/private/automatic deregistration coverage gaps; it is not proof of 410 retained observers. No direct ViewBridge immediate caller event under the existing module filter. Q25-05 remains NOT VERIFIED for full product relationship.

## Allocation and lifetime evidence

| checkpoint | Full bytes | Idle bytes |
|---|---:|---:|
| P0 (cycle 8) | 26146368 | 18966368 |
| P1 (cycle 18) | 26207904 | 18966000 |
| P2 (cycle 19 shutdown before process exit) | 20472320 | 14071168 |
| P0→P1 | +61536 | -368 |
| P1→P2 | -5735584 | -4894832 |

Six sampled addresses, 12 transitions independently reconciled: 9 SAME_GENERATION, 1 CONFIRMED_RELEASED, 2 NOT_VERIFIED. Full sample 0x1415fe800 was absent at P0 without prior history, P1/P2 live range 13312 B, requested 13272 B. Same exact ALLOC history at P1 and P2. Stack directly shows AnalysisWindowManager::openWindow (analysis_windows.cpp:2854) → Cocoa focus → QCocoaInputContext::setFocusObject → NSTextInputContext activate → TextInputUIMac TUINSCursorUIController → ViewBridge NSRemoteView initWithFrame / maintainAppWideNotifications → NSNotificationCenter(AppKitAdditions) _addObserver:notificationNamesAndSelectors:object: → _CFXNotificationRegisterObserver → CFXNotificationRegistrarAdd → _CFXNotificationRegistrarAddObserver → malloc. This observed allocating stack identifies a private AppKit additions registration path not included in the four traced public selectors; it does not prove that all such calls bypass public methods, nor the current retaining owner. No exact address match with recorded observer/token or center for any of the six samples. Not the same object as prior 024_24 sample by size alone. Q25-06/07 NOT VERIFIED. No confirmed leak, deregistration, bounded cache or application ownership.

## Disposition

Matrix 4 scoped PASS (Q25-02/03/04/08), 4 NOT VERIFIED (Q25-01/05/06/07). Q25-03 PASS applies to tested callback/deallocation and address-generation controls only, not universal noninterference. Execution/evidence closure is not technical qualification or final release approval. MEM-05 NOT QUALIFIED; NQ-06 existing FAIL; #143/#145 remain open; no further 024_25 submission. Proposed next priority only, not started: reassess whether a separately authorized, bounded private-path attribution study is justified versus available evidence; do not hook private framework methods or change gate criteria without approval. Original 120-cycle and Windows ARM64 residuals and all other release blockers preserved.
