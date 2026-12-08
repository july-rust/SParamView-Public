# 024_29 — Native macOS Small Allocation Prospective Generation Tracking & Targeted Retention Qualification

**COMPLETE — SCOPED DIAGNOSTIC QUALIFICATION; RELEASE BLOCKED.** The fixed P1 cohort is qualified for the observed histories only. Q28-05/06/07 remain NOT VERIFIED for the original broader scope. No memory acceptance or leak verdict.

## Provenance and independent verification
- Candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3 / tree 76f320f2a7873fda37659ac9839288af401eb479; main 7c67adf4dd8e124ae27b109a91ba4338c111be7f. Main and candidate refs read back unchanged; #142 draft/unmerged at preflight; #143/#144/#145 open.
- Diagnostic c4c23553d84c23ba166f17e84f1f3a67df0cbeff / tree ad665b22d5c03af966c20eb10e33d567b059a6ed, parent 407eadec14f9ce9b0c26c8a52dbd71f2548f24a5. Exactly three added diagnostic files, no product edit. App name intentionally reused from 024_28.
- [Native run 47942233879](https://github.com/july-rust/SParamView-Public/actions/runs/47942233879), job 147058433299: SUCCESS 12/12 steps, one submitted run. [Artifact 16118636937](https://github.com/july-rust/SParamView-Public/actions/runs/47942233879/artifacts/16118636937), 17026424 B, actual downloaded SHA256 b8de1396f6b8ee4739cd38d7ceae0cd471cfd3b6b1849ba26c5af636afd0419b matches API; CRC and 415/415 manifest hashes verified, 416 unique members. Nested control ZIP CRC, digest and 28/28 manifest hashes independently checked.
- macOS 15.8.2 ARM64, Xcode 16.4, SDK 15.5, Apple Clang 17.0.0, Python 3.12.10, Cocoa Qt 6.8.5. Probe ARM64 Mach-O header independently read; SHA256 a039e236d871c91a838b1cbc7d98a399dbcade2aeb4ef1188a20c1e58f31628e; matching executable/dSYM UUID receipt 215AFF26-8388-3C03-9962-027C8A67C5A1. Harness.cpp SHA256 c57bb9fe2ff9d85648a38cd38d488a31984ca911040d9ad4c9f6ad71b5bb8055; actual artifact Git blob 461d2565dcfa7ebef7016a07a75eb4c2100ff0e5 and harness.py blob 86dfd767927560b55b3df104bb122b14387ef8ab match submitted Git files. Seven equal Qt runtime hash receipts; module binaries absent, not independently rehashed.
- Independent Python parser did not import/execute diagnostic. Recomputed 398 phase rows, 56 cycles (16 warmup +40 measured), 12 snapshots, 739314 raw ranges, 120 histogram rows, 68 exact-address history queries and 32488 ALLOC/FREE blocks, 85 transitions (34 intentionally unobserved, 51 prospective), 102 path rows, selection, per-bin intervals, hashes and cleanup receipts. All compared values matched. For 14 history prefixes the only block-format difference was the trailing separator at a prior final event; first-line event and complete stack text agree. Parser initially consumed newline whitespace at the event boundary; corrected line-local whitespace handling before final comparison, not source data. ALLOC/FREE block totals are repeated history records, not unique allocation events.
- Standalone control all 11 receipt checks PASS including finalized 02421-09. Native raw first/final marker histories independently matched same-address same-request-size reuse (65536 B), retained release, released absence; small-bin reuse separately observed in product. Synthetic missing-history/non-prefix/size-change cases included in preflight; control is not a 17–64 B heap census.

## Workload and snapshot results
Full PID 50766, Idle PID 61734, one fixed-order pair with normal focus; same synthetic S4P fixture SHA256 fe41e603e126f900c78477097e68242e47559da25570a1f79402bc6e4d333394 and project receipt 1fb31f52f8c670ec5864f2d1fd62c9642c4df00e32a5dec22774c923b2154750. All 168 reset phase rows widgets/top-level/children 305/18/508, zero workers/results/revisions. Cleanup and source/project hashes match, exits 0. No system-wide descendant scan.

| Point | Full ranges | Full bytes | Idle ranges | Idle bytes |
|---|---:|---:|---:|---:|
| P-1 | 63581 | 4604496 | 63790 | 4621712 |
| P0 | 65611 | 4752016 | 63043 | 4557088 |
| P1 | 65885 | 4770320 | 63038 | 4556720 |
| P2 | 66179 | 4790080 | 63038 | 4556720 |
| P3 | 65899 | 4764192 | 62973 | 4554048 |
| P4 | 49169 | 3477968 | 47108 | 3311664 |

P0→P2 Full +568/+38064 B, Idle -5/-368 B; Full P0→P1 +274/+18304 B, P1→P2 +294/+19760 B. Full small-bin net P0→P1 17–32 B +90/+2880 B, 33–64 B +127/+6368 B; P1→P2 +91/+2912 B and +145/+7632 B. Combined +453/+19792 B, 79.75% of net count. Full measured elapsed 359204 ms, Idle 334328 ms; footprint +229376/0 B respectively. No convergence conclusion. 024_28 40-cycle +911 ranges and 825 small-range net increase are descriptive comparators only: different logging pauses, cycles, process pair and sampling.

## Fixed P1 cohort and prospective results
Full P0→P1 all-size gross positive 2893/186240 B, negative 2619/167936 B; target positive 1827/81104 B (797/25504 B in 17–32, 1030/55600 B in 33–64). Fixed SHA256 rank seed SParamView-02429-v1 selected 8 per bin, 16/688 B, i.e. 0.876% of target count and 0.848% of target bytes. Idle target positive 1/64 B, selected 1. All 68/68 requested histories captured, no address replacement. P-1→P0 and P0→P1 unknown by design, 34 transitions; no retrospective reconstruction.

| Transition | Full P1→P2 | Full P2→P3 | Full P3→P4 | Idle P1→P2 | Idle P2→P3 | Idle P3→P4 |
|---|---:|---:|---:|---:|---:|---:|
| SAME_GENERATION_RETAINED | 3 | 7 | 7 | 0 | 0 | 1 |
| FREED | 9 | 0 | 0 | 1 | 0 | 0 |
| ADDRESS_REUSED | 4 | 0 | 0 | 0 | 0 | 0 |
| NEW_ALLOCATION | 0 | 0 | 0 | 0 | 1 | 0 |
| ABSENT_AT_BOTH | 0 | 9 | 9 | 0 | 0 | 0 |
| GENERATION_UNKNOWN | 0 | 0 | 0 | 0 | 0 | 0 |

All 13 of 16 original Full P1 generations ended by P2 (9 freed and absent, 4 reused); 3 original generations (128 B enumerated) remained through P4: 0x600003955a60 (32 B, request 32, AppKit NSKeyValueDependencyInfo), 0x60000377e550 and 0x60000374bdb0 (48 B each, request 40, QtWidgets QHash/QRenderRule, mixed application/Qt/macOS path). Four reused addresses also live at P4 (224 B); final 7 Full live addresses total 352 B, but only 3 original generations. Final allocation paths of reused addresses include CoreGraphics DisplayListResourceColor (32 B) and libdispatch continuation (three 64 B, SkyLight/CoreFoundation/QuartzCore). Idle original freed by P2, new generation at P3 remains P4 (64 B, request 60, QSettings path). These are logged path hints and range sizes, not retaining ownership. A diagnostic path is present in Idle P1. Free stacks and requested sizes are retained in raw history blocks; no proof that mixed paths belong exclusively to any framework. Reallocation not separately established; absence at both snapshots does not exclude intervening activity.

## Verdict and disposition
Q29-01 through Q29-08 PASS for scoped diagnostic criteria. 51/51 planned prospective adjacent transitions classified with matching log prefixes and endpoint status; 34 unobserved transitions intentionally UNKNOWN. This does not qualify all DefaultMallocZone allocations or establish reachability, cache bound, memory leak or absence of leak. Non-atomic snapshots, address-specific history completeness and stack logging perturbation, small cohort, one fixed-order pair, basic+ILD only. No generalization. No new acceptance threshold. Q28-05/06/07 remain NOT VERIFIED for original broader scope. MEM-05 NOT QUALIFIED; NQ-06 FAIL; release BLOCKED. No product edits, main merge, tag/version/release or second native run; previous release bytes not independently rehashed. Recommendation: targeted ownership/lifetime contrast for the two retained QtWidgets QHash/QRenderRule allocations, without automatic next task or forced cache clearing.
