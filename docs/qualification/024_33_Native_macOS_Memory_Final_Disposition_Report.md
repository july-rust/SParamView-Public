# 024_33 — Native macOS memory final technical disposition

Date: 2026-12-08 KST. Scope: final evidence adjudication, no new diagnostic research. **EXECUTION CLOSED on publication/readback of this record; TECHNICAL QUALIFICATION INCOMPLETE; RELEASE BLOCKED.**

## Fixed provenance

Main: 7c67adf4dd8e124ae27b109a91ba4338c111be7f. Product candidate: 9307906cba0ba2bcd04051711c8738b6f3a6abc3 (tree 76f320f2a7873fda37659ac9839288af401eb479), PR #142 draft/open/unmerged. Base evidence: 024_32 c50276ceba4842db150c8def8d63158b4078e51a. Issues #143, #144, #145 remain open. Evidence-only branch, not a product candidate. Existing acceptance criteria unchanged.

## Actual re-verification performed in 024_33

Downloaded 21 actual GitHub Actions ZIP artifacts, all SHA-256 values equal the current API digest; all ZIP CRC tests passed; all archives had unique member names. Independently rehashed 4,716 outer manifest entries and 84 nested manifest entries, zero mismatches. Two reconciliation-only ZIPs have no member manifest; their outer SHA and CRC were checked. Standalone 024_21 ZIP includes two extra outer members outside its manifest (nested ZIP and receipt); nested manifest separately verified. Register lists archive-specific counts and digests. Counts include repeated control files across separate archives, not unique source files. 024_31 reused the 024_29/30 evidence; not an independent additional native run.

Recomputed directly from raw JSONL: 024_19 baseline and candidate 86 rows per process, 6 processes, 516 rows: all six show +90 widgets/+18 top-level at 10 measured reset2 samples. Corrected R3 two processes/312 raw rows: both zero widget/top-level/children delta. Original residual trial four processes/3424 rows, 120 measured reset2 samples each: all zero widget/top-level/children delta. Windows x64/ARM64 and macOS full footprint/private byte deltas +2011136/+933888/+3080192 B; last40 OLS -2791.505/+1682.972/-16440.747 B/cycle respectively, idle 0. R3 manual/normal footprint delta +33079296/+1179648 B. Prior reported normal-loop slope reduction is method-dependent, not a universal product guarantee.

024_27 raw JSONL: 899 rows per process, two processes, 120 measured reset2 samples each; Full and Idle reset widget/top-level/child deltas zero. Checkpoint cycles 8,28,48,68,88,108,128. Full enumerated counts 73840,74759,75041,75574,76758,76801,77249 and bytes 23973872,26238656,24228576,24321552,26578336,24484384,24556400; Idle 71495 then 71490 throughout, bytes 18945840 then 18945472 throughout. Full +3409 ranges/+582528 B; Idle -5/-368 B. Last40 Full sparse count slope +12.275 ranges/cycle; cycle-level reported live bytes slope +12969.574 B/cycle and footprint slope -410.368 B/cycle. Theil-Sen and OLS footprint disagreement recorded in 024_27; no asymptotic convergence claim.

024_28 DefaultMallocZone raw P0->P2 Full +911 ranges/+49088 B vs idle -5/-368; 024_29 +568/+38064 vs idle -5/-368. 024_32 normal CSV 46 events, eight allocation/free pairs including two deterministic fixture pairs; allocation generation map empty after the control, independently replayed matching creation/free identity. Scope is a unique standalone QHash type, not actual QRenderRule.

This is a bounded integration review: final issue records 024_19–32, selected exact reports/matrices, all 21 selected final raw ZIPs and key numerical checks. Earlier task-specific independent parsing is referenced, not claimed as wholly repeated; not every historical failed-run ZIP, report/matrix/register row, raw history, or runtime module binary was reverified in 024_33. Full document-by-document/row-by-row re-audit was not completed (bulk connector call limit); no full evidence-census assertion. No prior release assets redownloaded. No new Native workflow or new CI submission; previous exact-head five PR workflows directly rechecked: 23 successful nonpublication jobs, publisher skipped.

## Consolidated disposition 024_19–024_32

| Stage | Evidence-based finding | Limitation |
|---|---|---|
| 19 | Recurring widget ownership defect confirmed previously and corrected; zero recurring object growth after correction; earlier steep footprint trend sensitive to event loop. | MEM-05 not qualified, Windows ARM64 positive late private bytes slope and actual heap retention unresolved. |
| 20 | QThreadPool/pthread path +7454720 B /13 reported records (~94.22% of net stack-byte increase); actual threads 10->10. | Allocation path not live thread/retaining owner proof. |
| 21 | Standalone address/generation controls 10/10 scoped PASS. | Method only; no product verdict. |
| 22 | Prior raw replay: 524288 B QImage allocation freed at MainWindow destruction; CoreText/CF retained samples. | Other owners unknown; original one-run cap exceeded, earlier failed runs preserved. |
| 23 | Seven sampled font generations survive shutdown; one additional CoreText 16384 B sample freed. | Survival not reuse or cache bound. |
| 24 | Public CF observer trace; 13312 B sampled retained range on Cocoa/ViewBridge/CF path. | No exact observer reference link or full deregistration census. |
| 25 | Public ObjC observer tracing and private additions path distinguished; same-generation 13312 B sampled. | Unresolved overlaps/private calls, not observer live count; three submissions due to diagnostic defects, no ownership proof. |
| 26 | Scoped activation-policy contrast: target path in normal, not suppressed group. | Combined intervention, single pair, no production focus change justified. |
| 27 | Actual range counts increase in full workload while idle stable; bytes fluctuate and late footprint mixed. | Continued growth observed, neither indefinite growth nor boundedness established. |
| 28 | Default-zone small allocation counts dominate; sampled histories, three retained sampled changed addresses. | Most changes unqueried; no complete ownership/reuse census. |
| 29 | Three sampled original generations retained (128 B), four same-address replacements, nine original generations freed/absent. Two original 40 B requests/48 B ranges with QtWidgets QHash/QRenderRule allocation paths. | Allocation stack and generation survival not retaining reference. |
| 30 | Static Qt stylesheet cache lifecycle documented; aggregate teardown/control difference; zero current live target matches in bounded sample. | Q30-03 NOT REPRODUCED; Q30-04/05/06/07 NOT VERIFIED, OWNER_UNKNOWN. |
| 31 | Offline deterministic capture classifier qualified within scope; two 024_29 live targets, 206 historical 024_30 events, zero current targets. | No native actual owner verification. |
| 32 | Native QtCore typed standalone control feasible; TC32-01..08 PASS. | Q32-06 NOT VERIFIED; no real QRenderRule owner, paired uninstrumented comparison or explicit process lifetime field. |

## Final classification

Historical PRODUCT_DEFECT_CONFIRMED (Widget Ownership) = corrected and scoped regression verified in existing exact candidate. Current residual classification = INSUFFICIENT_EVIDENCE; continued retention/growth observed, root cause/retaining owner not fully attributed. BOUNDED_RETENTION_VERIFIED not established. FRAMEWORK_RETENTION_CONFIRMED as an exclusive causal/ownership verdict not established; allocation paths and scoped contrasts are evidence, not proof of ownership or cache boundedness. No additional directly established product-code defect suitable for a targeted edit. No product modifications in 024_33. Do not change focus, style or cache speculatively. No additional Native trial: existing two 120-cycle protocols already expose acceptance gap and actual owner instrumentation requires excluded new QtWidgets investigation. A further short existing-harness replay would not resolve it.

MEM-01/02/03/04/06/07/08 previous scoped PASS retained with original limits. MEM-05 NOT QUALIFIED; NQ-06 previous FAIL/non-PASS retained. Original all-PASS acceptance not met; no waiver, threshold change, receipt, tag, merge or release. Q33-05 FAIL means acceptance not met, not proof of a numeric SLA violation or a confirmed leak. Q33-04 NOT VERIFIED for complete resource lifecycle, despite recurring widget closure. Q33-06 NOT APPLICABLE (no newly confirmed defect), not a retroactive PASS. Q33-01 PASS limited to selected baseline/evidence integrity; Q33-03 and Q33-07 PASS are disposition completeness, not technical acceptance.

## Handoff to 024_34 / 024_35

Keep #143/#144/#145 open. Preserve all original mandatory gates, not merely the memory gate. 024_34 must reconcile exact candidate and prior scoped statuses against #143: SEC-01 patched runtime/source/reachability on three platforms; original private numerical 76/76 and pinned original ZIP/hash; 647-row ledger/570 numerical rows/master register/11 gates and remaining semantic coverage; REL-05 native direct route; DOC-01/DOC-02, screenshots and multilingual accuracy; dependency/legal/source redistribution and exact final packages; actual native/package/performance and final exact-head CI; predecessor read-only preservation and final receipt requirements. Later stages may already contain scoped evidence for parts of these: do not regress those results or assume all remain untested. Read current records individually. Private sharing permission previously confirmed but actual byte transfer and pinned original 019 ZIP not acquired; private SHA and 76-ID replay remain BLOCKED. No private filenames, URLs, tokens or contents published. No synthetic substitution. Do not rerun the memory research series in 024_34; report unresolved MEM-05/NQ-06 as blockers without waiver. 024_35 final decision: official release only if all mandatory gates PASS, otherwise final release-blocked administrative closure. No automatic next stage, no 024_36.

Sources: #143/#144/#145, PR #142, exact previous final evidence records and Actions links listed in the register. Prior scope is preserved.
