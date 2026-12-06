# 024_19-R2 — macOS memory phase isolation

**R2 execution and independent evidence reconciliation completed; NQ-06 remains FAIL / release BLOCKED.**

- Exact candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479.
- [Native run 47608163358](https://github.com/july-rust/SParamView-Public/actions/runs/47608163358) SUCCESS. Artifact 15970713403 independently verified ZIP SHA256 2af58a84fc595f09a9cdf9af312bda97e7ecae57d55be8c7deffe5ee4bfe1dc5, CRC, all 199 member hashes, executable SHA and ARM64 Mach-O header. Qt 6.8.5 pinned 35 patches. Four independent processes, same probe and SDK per runtime receipts. All 426 raw rows and 60 summary metrics independently reconciled using Python statistics.linear_regression. All cleanup/source/project receipts verified; raw CSV SHA256 9ae5a802aad39bf1f76d6d46ab340861de0403108a4bc107ed06f38f275d7ed8.

Reset median delta cycles 3–22, bytes; slope bytes/cycle.

| Mode | Footprint delta | Slope | Malloc live delta | Allocated delta | Block delta | Internal delta | Widget delta |
|---|---:|---:|---:|---:|---:|---:|---:|
| Idle | -98304 | -4730.42 | -2846496 | 0 | -346 | -98304 | 0 |
| Load/reset | -753664 | -55742.56 | -1681136 | 32768 | 24077 | -753664 | 0 |
| Basic | -2162688 | -19931.81 | -1208192 | 0 | 64581 | -2162688 | 0 |
| Full | 34259008 | 1809891.71 | 817664 | 17645568 | 111482 | 4046848 | 0 |

Only full (Basic + ILD open/run/render/close) shows sustained footprint growth. Full RSS +5390336 bytes, malloc live +817664, allocated +17645568. Counters overlap and do not provide disjoint resource attribution; block counts also grow in load/basic despite negative live bytes. No heap leak attribution or plateau claimed. Widget/top-level counts constant; R1 recurring ownership fix confirmed, one first-use anonymous x64 widget remains unidentified. MEM-05 FAIL, MEM-06 scoped PASS for recurring widget retention.

Five exact candidate workflows 47608009840/847/850/852/870 SUCCESS, 23 successful jobs, publisher skipped. Draft #142 unmerged, main unchanged. Existing release gates retained.

R2 diagnostic uses synchronous processEvents polling rather than QApplication::exec(). Material methodological limitation for Cocoa resource lifetime. One bounded R3 control [run 47613685491](https://github.com/july-rust/SParamView-Public/actions/runs/47613685491), [diagnostic commit f5a7644](https://github.com/july-rust/SParamView-Public/commit/f5a7644c6901cb2654fba6357edb42697a255123), same exact candidate, one SDK/probe, two separate full-workload processes: manual pump and timer-driven normal event loop with confirmed normal ILD painting, 20 measured plus 2 warmup cycles each. Diagnostic only; no production changes, no acceptance relaxation. Hypothesis unproven, R3 result pending. No automatic further scope expansion after R3; if normal loop still grows, retain FAIL and track separate bounded ILD resource attribution/remediation. If stable, adjudicate test-method sensitivity, not blanket leak-free claim. R2 investigation complete; original all-PASS rule not met.
