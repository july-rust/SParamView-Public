# 024_20 — Final native macOS allocation retention attribution

**Execution CLOSED; allocation-path attribution PARTIAL; retained ownership NOT QUALIFIED; MEM-05 NOT QUALIFIED; NQ-06 non-PASS (prior FAIL retained); release BLOCKED.**

## Provenance and independent verification
Exact candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479. Diagnostic commit fe2768b1d424a41b2306dffd2518bf07fe35b792. [Native run 47625600423](https://github.com/july-rust/SParamView-Public/actions/runs/47625600423) SUCCESS on attempt 1, 53m48s (60m cap). macOS 15.8.2 arm64, Qt 6.8.5/35 patches; SDK receipt 8 upstream CTest and 8 SVG rows. Downloaded actual artifact 15979079256 (129401114 bytes), independently verified ZIP SHA256 e8adb566422730d8f5fc08ef41f872f8c1aeb4e952efe7e963a2bf4666dadc53, CRC, 254/254 manifest members, ARM64 Mach-O probe, distinct PIDs, same 7 runtime module hash receipts, fixture/project/harness/executable hashes, cache cleanup and 676 raw phase rows. Actual runtime module bytes not independently hashed (not included). Independently parsed all 12 raw stack reports, matched each count/bytes/group total, and reconciled all 377783 CSV rows against raw stack identities and exact deltas, no missing or duplicate rows. Positive/negative C control: retained_marker one 131072-byte allocation, released_marker absent; retained_marker absent after free. 8 warmup +40 measured cycles per mode, 80 measured cycles total. Diagnostic RelWithDebInfo with MallocStackLogging; not packaged binary nor 120-cycle acceptance.

## Measurements (cycle 8 to 48, after reset)
| Metric | Full first | Full last | Full delta | Idle delta |
|---|---:|---:|---:|---:|
| malloc_history reported bytes | 52269032 | 60180918 | 7911886 | -339 |
| malloc_history reported count | 73804 | 75261 | 1457 | -5 |
| Zone enumerated bytes | 26112160 | 26363040 | 250880 | -368 |
| malloc statistics live bytes | 26351376 | 27689744 | 1338368 | -240 |
| Physical footprint | 99011456 | 99699584 | 688128 | 0 |
| Widget / top widget / children | 305/18/508 | 305/18/508 | 0/0/0 | 0/0/0 |
| OS threads | 10 | 10 | 0 | 0 |

Reported malloc_history totals include allocations outside enumerated malloc-zone ranges; at cycle 48 the gap is 33817878 B, compared to 26156872 B at cycle 8. Non-atomic snapshots; do not subtract totals as if equivalent live-object measures. Full capture 13.26–34.86 s at reset checkpoints; idle 3.74–4.62 s. Instrumentation changes behavior and timing.

## Allocation-path classification (not ownership)
Independently classified exact full-process stack deltas with disjoint precedence: leaf _pthread_create with QThreadPool::start; leaf IOSurfaceClientCreateChild; _hb_qt_reference_table; QImageData::create; SLPerformWithVMAllocation; remainder. Thread allocation-path records increase 7→8→12→16→20 at cycles 8/18/28/38/48, 4014080→11468800 B, +7454720 B/13 records (~94.22% of the net reported stack-byte increase). Five exact stack groups, each increment multiple of 573440 B. Idle thread path remains 3 records/1720320 B. Actual OS thread samples at full reset checkpoints 10/11/10/11/10, not +13 live threads. At cycle 49 after MainWindow destruction but before QApplication destruction, 5 OS threads, 20 QThreadPool/pthread allocation records remain. This identifies the dominant allocation path, not live thread count, physical stack residency, ownership or a confirmed leak. Possible VM/stack history retention or reuse requires separate evidence. SkyLight keyboard-layout VM path +186184 B/+37 records. Other paths net +270982 B/+1407 records, unresolved. IOSurface, QImage and HarfBuzz aggregate net zero despite differing exact stack keys; not a cache acceptance proof. Full positive/negative stack deltas +12534448/-4622562 B; net +7911886 B. All stack rows retain UNATTRIBUTED ownership status. Independent classification in accompanying compact CSV.

## Final disposition
Attribution of reported stack growth to dominant allocation paths is PARTIAL; actual allocation generation, retaining references, bounded cache/reuse and the residual enumerated heap growth remain unresolved. No leak-free claim and no confirmed application leak from this experiment. Windows ARM64 small positive prior private-byte trend not requalified. Preserve 024_19 long-duration evidence and all existing release criteria. MEM-05 NOT QUALIFIED, NQ-06 non-PASS; #145 remains open with #144/#143. Product candidate unchanged; PR #142 draft/unmerged, main 7c67adf4dd8e124ae27b109a91ba4338c111be7f. Single authorized workflow completed; no rerun, no product edit, no merge/tag/version bump/release. This closes the bounded execution and evidence analysis, not the technical release gate.