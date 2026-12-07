# 024_28 — Native macOS DefaultMallocZone Live Allocation Size-Class, Generation & Retention Attribution Qualification

**EXECUTION CLOSED — TECHNICAL QUALIFICATION INCOMPLETE; RELEASE BLOCKED.** Native experiment and independent evidence reconciliation completed. Q28: 5 scoped PASS, 3 NOT VERIFIED. No automatic retry or scope expansion.

## Provenance and preservation
- Candidate `9307906cba0ba2bcd04051711c8738b6f3a6abc3`, tree `76f320f2a7873fda37659ac9839288af401eb479`; main `7c67adf4dd8e124ae27b109a91ba4338c111be7f`. PR #142 draft/open/unmerged at readback.
- Diagnostic `407eadec14f9ce9b0c26c8a52dbd71f2548f24a5`, tree `290865336f417085ac0cf24daf3859dfb564fa8c`, parent `20827eedb5f1e98ae0ccac69bc5ae7ead6ec42d4`; compare confirms five added diagnostic files only, including two reused 024_21 control blobs. Detached candidate test entrypoint only replaced. No product edit.
- [Native run 47802614872](https://github.com/july-rust/SParamView-Public/actions/runs/47802614872), job 146572300922: success, all 12 listed steps successful, one submission.
- macOS 15.8.2 ARM64, Xcode 16.4, Apple Clang 17.0.0, SDK 15.5, Python 3.12.10. Cocoa Qt 6.8.5 pinned SDK, receipt 35 patches and eight upstream CTest cases. Seven matching runtime hash receipts; actual module binaries absent, no independent Qt module-byte rehash or production package qualification.
- [Artifact 16055088614](https://github.com/july-rust/SParamView-Public/actions/runs/47802614872/artifacts/16055088614), 12,773,804 B, independently downloaded SHA256 `25526dd25c702939dfea76649f67868e2ab08ada5e1da326505ca74bdd07d974` matches API; CRC clean, 379 unique ZIP members including manifest, 378/378 member hashes recomputed.
- Probe SHA256 `9fac74506090c39ddb0c984c33eb45983a57984262a551c228855563138f9a01`, ARM64 Mach-O header independently verified; matching executable/dSYM UUID receipt 6306DCD2-344D-3558-B0F2-4A92B92905AD. Harness.cpp SHA256 `cf102cdb5b6ebee4d2fa838f2d0c69b3eac1b045134c967e271ef5b136f35058`, Git blob `6e6bbb34d72291d9d2912cc3356376f9dcb0d5e7`; harness.py blob `eeaa228979b4428c9f78c8401165c1159785ec9e`, both independently recomputed and matched submitted Git blobs.
- Same synthetic S4P 8193-point fixture SHA256 `fe41e603e126f900c78477097e68242e47559da25570a1f79402bc6e4d333394`; matching project hashes `1fb31f52f8c670ec5864f2d1fd62c9642c4df00e32a5dec22774c923b2154750`. No private S36P.

## Independent validation
Separate parser (no import or execution of submitted diagnostic) independently read actual ZIP bytes, recomputed SHA256/CRC, phase ordering, PID/warmup, monotonic timestamps, cleanup and source/probe/project hashes, ARM64 header, each Default zone header/address/size and duplicate checks, raw zone totals, exact-size histogram and ten bins, CSV rows, gross positive/negative address-size delta identities, sample coverage, raw history block correspondence, 60 sample transitions and 72 path-hint rows. 678 phase rows, 96 cycles (16 warm-up +80 measured), 12 snapshots, 742305 Default zone rows, 120 size-class CSV rows, 51 raw stdout history files (46 CAPTURED, 5 NOT_VERIFIED), 9279 parsed ALLOC/FREE blocks in captured product histories. Zero discrepancies against published summaries for these checks. Independent standalone method control replay confirmed ALLOC/FREE/ALLOC/FREE on same reused address, retained marker freed, released marker absent. Method control status CONTROL_QUALIFIED, but original validation.json has 02421-09 PENDING_FINALIZE; do not claim every control receipt field PASS. Product allocation history is not a complete heap event ledger.

Full PID 49862 then Idle PID 67444; 48 cycles each, normal focus, repeated RL/IL/NEXT/FEXT/TDR and ILD only; ICN/Eye not repeated. At all 144 reset phase samples per process widgets/top-level/children 305/18/508, workers/results/revisions zero. Cleanup receipts and process exit 0 checked. P0→P2 elapsed Full 693076 ms, Idle 669603 ms; history capture pauses and MallocStackLoggingNoCompact instrumentation perturb timing/memory. Non-atomic snapshots. No independent system-wide descendant scan.

## DefaultMallocZone snapshots
| Point | Full count | Full bytes | Idle count | Idle bytes |
|---|---:|---:|---:|---:|
| P-1 initial | 63618 | 4606608 | 63896 | 4628048 |
| P0 cycle 8 | 65607 | 4751984 | 63246 | 4569600 |
| P1 cycle 28 | 66054 | 4771936 | 63241 | 4569232 |
| P2 cycle 48 | 66518 | 4801072 | 63241 | 4569232 |
| P3 cycle 49 postclose | 66567 | 4807072 | 63174 | 4566368 |
| P4 cycle 49 shutdown | 49834 | 3520880 | 47309 | 3323984 |

P0→P2 Full +911 ranges/+49088 B; Idle -5/-368 B; difference +916/+49456 B. Full P0→P1 +447/+19952 B, P1→P2 +464/+29136 B. P2→P3 Full +49/+6000 B; Idle -67/-2864 B. P3→P4 Full -16733/-1286192 B; Idle -15865/-1242384 B. Net deltas are not individual generation release counts. Full footprint P0→P2 -65536 B; Idle unchanged. Footprint and enumerated ranges are distinct metrics.

| Analysis size bin | Full count delta | Full byte delta | Idle count delta | Idle byte delta |
|---|---:|---:|---:|---:|
| 1–16 B | -11 | -176 | 0 | 0 |
| 17–32 B | 402 | 12864 | -1 | -32 |
| 33–64 B | 423 | 20432 | -3 | -144 |
| 65–128 B | -55 | -5296 | 0 | 0 |
| 129–256 B | 152 | 21264 | -1 | -192 |
| 257–512 B | 0 | 0 | 0 | 0 |
| 513–1024 B | 0 | 0 | 0 | 0 |
| 1025–4096 B | 0 | 0 | 0 | 0 |
| 4097–16384 B | 0 | 0 | 0 | 0 |
| 16385+ B | 0 | 0 | 0 | 0 |

17–64 B contributes 825/911 = 90.56% of net count growth, not 90.56% of live allocations or gross allocations. Top positive count bins: 33–64, 17–32, 129–256; top positive bytes: 129–256, 33–64, 17–32. These bins are analytical, not official Apple size-class definitions. Exact histograms retained in summary.json and recomputed from ranges. Requested size is not enumerated range size.

## Address/generation and allocation paths
Full P0→P2 address-size snapshot additions/changes 3709 ranges/244256 B; removals/changes 2798/195168 B; net +911/+49088. Idle 3/144 vs 8/512; net -5/-368. These are endpoint address-size differences, not event counts. Same-address same-size reuse can be hidden. Full selected 9 addresses, Idle 3, at most 12 per process. Only 3 of 3709 Full positive address-size differences (352/244256 B) sampled: 0.0809% by count, 0.1441% by bytes. Remaining 3706/243904 B unqueried; Idle 3/144 all unqueried. Do not extrapolate the sample or claim census. At P2 the three sampled changed/new addresses were not live at P0; missing retrospective baseline histories leave generation of P0→P2 NOT VERIFIED.
Across 60 adjacent-checkpoint transitions: 25 SAME_GENERATION_RETAINED, 5 FREED, 1 NEW_ALLOCATION, 4 ABSENT_AT_BOTH, 25 GENERATION_UNKNOWN. No observed product ADDRESS_REUSED transition under the specific classifier; standalone control demonstrates same-address reuse, not proof of its absence in product. Reallocation not separately established. Five Idle history attempts at one 32 B address NOT_VERIFIED. Prefix matching uses event header/first-line stack; non-atomic snapshots and completeness limits remain.
- Full 0x600001e17080 (64 B range, final logged request 56 B) P2/P3/P4 same generation; allocation stack includes CoreFoundation __CFBasicHashAddValue / __CFBasicHashRehash.
- Full 0x600000b00380 (32 B, request 32 B) P2/P3/P4 same generation; AppKit NSKeyValueDependencyInfo addDependencyInContext:onValueForKey.
- Full 0x600003749600 (256 B, request 256 B) P2/P3/P4 same generation; QtGui HarfBuzz GPOS lookup accelerator allocation path.
- Full preselected 0x600000b00000 (32 B) and 0x600002000000 (112 B) freed P3→P4; raw FREE stack through MainWindow destructor / Qt QObject children and QComboBox disconnect or QBrush destruction. Evidence of sampled release, not general owner census.
- Full 0x600003748600 (256 B) freed P1→P2, then new generation P2→P3, persists P4 via HarfBuzz; distinct from same-generation accumulation. Full 0x600001e02800 and 0x600000b07700 also freed P1→P2.
- All 72 path classifications are UNATTRIBUTED as exclusive category (mixed paths or no valid history); mixed path tags preserved in raw register. Raw frames support specific allocating call paths but not retaining owner, actual object reachability, or attribution of the other 3706 changes. No diagnostic-path exclusion guarantee.

## Verdict and disposition
SMALL_RANGE_GROWTH_OBSERVED; TARGET_GENERATION_AND_STACK_EVIDENCE_PARTIAL. Counts rise in both 20-cycle intervals; idle stabilizes. Similar small-range trend to 024_27 and 024_19 descriptively, not equivalent controlled comparisons: different cycle counts, logging, app name, pauses and single fixed-order pair. 40 cycles cannot establish long-term convergence, unbounded growth, bounded cache, definite product leak or absence of leak. No new numerical acceptance threshold.
Q28-01/02/03/04/08 PASS for defined diagnostic/provenance/evidence scope only. Q28-05/06/07 NOT VERIFIED for full requested generation/release/path attribution because sampling coverage is tiny and retrospective histories unavailable; standalone method and partial transitions established. No actual retaining owner established. Existing MEM-05 NOT QUALIFIED, NQ-06 FAIL, #143/#144/#145 open, v1.4.5 RELEASE BLOCKED. No further native submission, product change, main merge, version/tag/publication, or automatic 024_29. Previous release bytes not independently rehashed in this task.
