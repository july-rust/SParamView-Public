# 024_23 — Native macOS Font Allocation Reuse & Targeted Retention Qualification

**EXECUTION CLOSED / TARGETED GENERATION EVIDENCE VERIFIED / ACTIVE REUSE AND OWNERSHIP NOT VERIFIED / MEM-05 NOT QUALIFIED / NQ-06 FAIL RETAINED.**

## Provenance and scope

Candidate `9307906cba0ba2bcd04051711c8738b6f3a6abc3`, tree `76f320f2a7873fda37659ac9839288af401eb479`, diagnostic head `d549912897c6762a4cf617198b1f0be87f3bd997`. [Native run 47729943550](https://github.com/july-rust/SParamView-Public/actions/runs/47729943550) SUCCESS, single submission, all steps success. macOS 15.8.2 ARM64, Xcode 16.4, Apple Clang 17, SDK 15.5; pinned Qt 6.8.5/35 patches, eight upstream CTest and eight SVG rows per SDK receipt. Native instrumented product test entrypoint (basic metrics + ILD), not packaged application. Two independent PIDs 50682/60992, each 8 warm-up + 10 + 10 measured cycles. No product source changed.

## Independent evidence reconciliation

Actual [artifact 16022837628](https://github.com/july-rust/SParamView-Public/actions/runs/47729943550/artifacts/16022837628) downloaded and independently verified: 13,495,701 B, SHA-256 `3433d8fe78a246f10f9dd7413d2f76e7e3c58f82988b2b2a730737c06270da47` matches API; CRC PASS; 374 members, 373/373 manifest hashes, no extra/missing/duplicate members. Probe and dSYM independently parsed as ARM64 Mach-O, UUID `0D938143-C55D-3CBE-A2A6-15951E94BED9`; control binary and dSYM UUID `7807C7FC-AEE1-4A4D-B688-66B39288FEDF`. Probe, harness, fixture and both project hashes independently matched. Seven Qt module hash receipts identical between modes, module bytes not included and independent module-byte hashing NOT VERIFIED. Session cleanup receipt and reset-state checks pass; actual runner directory cannot be revisited independently. Generation control: six raw histories independently matched markers including ALLOC/FREE/ALLOC/FREE at one address; first 185 ranges/206064 B, final 183 ranges/9456 B, all three marker addresses absent after free; reuse attempt 1. Nested control receipt 02421-09 PENDING_FINALIZE because separate 024_21 ZIP finalizer not invoked; actual 024_23 outer archive and manifest independently checked, original receipt preserved.

## Independent measured results (bytes)

| Mode / metric | P0 cycle 8 | P1 cycle 18 | P2 cycle 28 | P3 shutdown |
|---|---:|---:|---:|---:|
| Full enumerated ranges | 74213 | 74265 | 74665 | 55833 |
| Full live bytes | 26137024 | 24085296 | 24170816 | 19145216 |
| Idle enumerated ranges | 71530 | 71525 | 71525 | 53500 |
| Idle live bytes | 18963152 | 18962784 | 18962784 | 14069968 |
| Full physical footprint | 98814720 | 100256512 | 101075712 | 94751424 |
| Idle physical footprint | 90344064 | 92064384 | 92064384 | 86215296 |
| Full sampled font live bytes | 737280 | 753664 | 737280 | 737280 |
| Idle sampled font live bytes | 753664 | 753664 | 753664 | 753664 |

Eight snapshots, four zones each, 547056 range rows independently reconciled, no duplicate addresses within snapshots. 396 raw phase rows match expected order, warm-up flags, distinct process identities and monotonic times; reset revisions/results/workers zero. Widgets/top-level/children 305/18/508 at P0–P2 and 1/1/0 at P3 in both modes. Full live byte deltas A/B/shutdown = -2051728/+85520/-5025600; idle -368/0/-4892816. Full measured P2-P0 = -1966208, idle -368. Full footprint P2-P0 +2260992, idle +1720320. Neither a single net reduction nor the smaller second interval proves bounded retention.

## Font generation findings

12 distinct queried addresses, six per process including non-font candidates. 42 product raw history captures independently reconciled with exact address, size, complete ALLOC/FREE header identity, alternating sequence and snapshot membership. 23 VM_ALLOC headers excluded from heap events. 36 transitions: 24 SAME_GENERATION, 4 CONFIRMED_RELEASED, 2 ABSENT_AT_BOTH, 6 NOT_VERIFIED (retrospective unqueried history). No sampled address matches a recorded QObject start, retaining ownership remains UNATTRIBUTED.

Full three baseline font samples (two HarfBuzz/Qt font tables each 360448 B, one CoreText 16384 B) remain exact same generation through P3. Idle four baseline samples (two HarfBuzz tables and two CoreText samples) likewise remain unchanged. Four HarfBuzz samples request 354294 B each; stack includes hb_face_reference_table and _hb_qt_reference_table. CoreText stack includes TFont::InitShapingGlyphs; both workload and idle show AppKit menu/font paths. Full extra CoreText 16384 B live at P1, absent at P0 (history not queried there), confirmed exact FREE by P2 and absent at P3. Its P0-P1 generation transition NOT VERIFIED. Full sampled font live total returns to baseline; no sampled newly observed font allocation survives P2. This is a bounded sample, not a complete font allocation census. Same-generation survival is not active read/reuse evidence and does not prove ownership, leak absence or cache boundedness. No sampled reused address in product run; standalone generation control exercised reuse. Other sampled paths: Objective-C selector cache 16384 B retained, PlotWidget/QImageData 524288 B released by shutdown, two idle autorelease pool samples 4096 B each released. See register.

## Disposition

Q23-01–04, 07–10 PASS within stated scope. Q23-05 PASS for bounded sample selection and captured histories, not full historical coverage. Q23-06 NOT VERIFIED for active reuse and retrospective transitions; generation survival and observed release verified. Matrix 9 PASS / 1 NOT VERIFIED. No product defect or long-term bounded-cache finding established. Non-atomic snapshots, diagnostic effects, size-biased sampling, missing retrospective histories, runtime module bytes, full retaining graph, ICN/Eye and Windows ARM64 remain limitations. 024_23 execution/evidence/reporting closed; technical qualification limited. MEM-05 NOT QUALIFIED; NQ-06 FAIL retained; #143/#145 OPEN; PR #142 draft/open/unmerged; main `7c67adf4dd8e124ae27b109a91ba4338c111be7f` unchanged. No rerun, product changes, merge, tag, version or publication. Next recommended priority only: targeted CoreFoundation notification observer lifetime/registration-deregistration evidence from 024_22, not automatically started.
