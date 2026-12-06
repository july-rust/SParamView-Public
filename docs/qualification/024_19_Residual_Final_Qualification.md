# 024_19 — Residual native memory qualification, final disposition

**Execution CLOSED; MEM-05 NOT QUALIFIED; NQ-06 non-PASS (prior FAIL release gate retained).** No further run or product edit initiated. Verified recurring widget ownership fix remains in draft candidate.

## Evidence
Candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479. [Run 47616859451](https://github.com/july-rust/SParamView-Public/actions/runs/47616859451) SUCCESS 4/4 jobs, diagnostic commit 40a790493f38dce8e2d9ea8aefe960e097c66955. Native Qt 6.8.5, 35 patches, normal QApplication::exec(), 360 full-workload +120 idle measured cycles, 8 warm-up, four separate processes. Full workload loads S4P, RL/IL/NEXT/FEXT/TDR, ILD paint, close, New, reset; idle control uses corresponding sampling without analysis. 120 measured cycles each. Not packaged binaries or exhaustive workload.

Downloaded actual artifacts: x64 15976176368 SHA256 366ae414566ef68aeedfede74f31112b4e61d72b51ba1fa8eadd8ec1974b9ab5; ARM64 15975463986 b837e150e5ae5bffaa0eb91f58202949771db1890a26756e46ca163738206200; macOS 15977300403 34e1d27a7153b8889d5f0ddf804f8242df801da8c50454c00310b6bd7cf47a4e; reconciliation 15977210602 9f8d1918426b266b4a86f9580fde77446785cdf9e1c7d333468e673c0026b905. Independent ZIP SHA256/CRC 4/4, member hashes 553/553, executable hashes and PE/Mach-O architecture, fixture/project hashes, cleanup receipts, 3424 raw rows field-by-field, 50 metric summaries using independent centered-sum slopes, 14 zone snapshots PASS. Runtime hash receipt consistency checked, actual module bytes absent. CSV SHA256 125447bf04903e25a56a8dd9acf4957f3b939a52c0aa2ab16a4e8c58e72f5af8. Local full evidence ZIP 4090810 bytes, SHA256 9247c563897b86a47bc25170f098fa8f152b5b4418bb1444f5adccd23d0979e9.

## Late reset2 measured cycles 3–122
| Target | Minutes | Private bytes / footprint first→last | Delta bytes | Full slope B/cycle | Last40 slope B/cycle |
|---|---:|---|---:|---:|---:|
| Windows x64 | 32.753683 | 141668352→143679488 | 2011136 | 22086.739 | -2791.505 |
| Windows ARM64 | 32.761400 | 138719232→139653120 | 933888 | 8286.712 | 1682.972 |
| macOS full | 32.945433 | 44960320→48040512 | 3080192 | 6495.722 | -16440.747 |
| macOS idle | 33.082267 | 36489792→36489792 | 0 | 0 | 0 |

All widgets/top-level/children constant x64 307/19/510, ARM64 306/19/510, macOS 305/18/508. Windows GDI constant 17 each, USER delta -1 each, handles -7/-9, threads -7/-4. Mac FD constant 20, threads fluctuate 10–12 endpoint +1. Four cache sessions removed; inputs unchanged; zero reset revisions/results/workers. Windows RSS endpoint decreases do not prove heap release. Late OS memory slopes greatly reduced or negative, but not every heap metric plateaus.

## macOS zone discrepancy
| Mode/zone | Reported blocks first→last | Enumerated ranges first→last | Enumerated bytes first→last |
|---|---|---|---|
| Full DefaultMallocZone | 65289→68220 | 65289→68220 | 4722032→4906960 |
| Full MallocHelperZone | 29670→649506 | 7267→7797 | 19122848→21647168 |
| Full QuartzCore | 1247→1252 | 1244→1249 | 100656→101056 |
| Idle MallocHelperZone | 13652→16441 | 6999→6999 | 14280032→14280032 |

All enumerations success, purgeable zero. Full aggregate reported blocks +622772, helper +619836 vs +530 enumerated ranges; idle helper +2789 reported vs no enumerated change. Non-atomic snapshots and enumerator coverage limitations prevent exact equivalence. This demonstrates a discrepancy, not proof of a counter bug or of leak-free operation. Full helper enumerated bytes +2524320, default +184928. Full aggregate live bytes +3611264, last40 slope +16625.938 B/cycle, first20→last20 median 24972424→26331840. Allocated +1310720, last40 slope +513.345 B/cycle. No stack-level attribution. Actual live range growth and small Windows ARM64 positive private-byte slope not resolved.

## Final disposition
MEM-01/02/03/04/07/08 scoped PASS; MEM-06 scoped PASS (recurring ownership fixed; earlier anonymous first-use x64 widget not identified). MEM-05 NOT QUALIFIED: bounded 30-min native normal-loop evidence established, dominant previous macOS steep slope not reproduced, aggregate counter discrepancy isolated; real allocation retention not attributed. No assertion leak exists, no unconditional leak-free claim. NQ-06 non-PASS / previous FAIL release gate retained. Separate residual blocker [#145](https://github.com/july-rust/SParamView-Public/issues/145) links #144/#143; no wholesale repeat of 024_19. Original matrix historical PARTIAL not silently upgraded. Candidate five workflows/23 jobs previously SUCCESS, publisher skipped. PR #142 remains draft/unmerged, main 7c67adf4dd8e124ae27b109a91ba4338c111be7f unchanged. No new CI, tag, version bump, main merge or publication. Original all-PASS technical acceptance NOT COMPLETE. Execution/evidence adjudication CLOSED; this report supersedes R3 pending-duration disposition without replacing earlier evidence. All original release gates preserved.
