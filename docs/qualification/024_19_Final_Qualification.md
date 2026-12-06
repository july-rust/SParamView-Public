# 024_19 — Final native workspace lifecycle qualification

**Execution CLOSED; original all-PASS technical acceptance NOT MET. NQ-06 remains non-PASS (prior FAIL gate retained); release BLOCKED.** No R4 or automatic next command. No claim that residual counters prove a product leak.

## Evidence and identity
Exact candidate 9307906cba0ba2bcd04051711c8738b6f3a6abc3, tree 76f320f2a7873fda37659ac9839288af401eb479. PR #142 draft/unmerged; main 7c67adf4dd8e124ae27b109a91ba4338c111be7f unchanged. R1 verified ownership fix and permanent regression test integrated (two-file change); candidate workflows 47608009840/847/850/852/870 all SUCCESS, 23 successful jobs, publisher skipped. No subsequent product change.

R3 [native run 47613685491](https://github.com/july-rust/SParamView-Public/actions/runs/47613685491) SUCCESS, diagnostic commit f5a7644c6901cb2654fba6357edb42697a255123. Artifact 15973501561 actual downloaded ZIP SHA256 d1175a0494663060e8689d9a0152a33e460806cc06f178dae2c5b9a036d35e1f; CRC and 187 manifest member hashes PASS; ARM64 Mach-O probe SHA256 60de91e4228eaf5eac1c2a1a93f559bcc1efc2403c34160702c59904df311636. SDK receipt Qt 6.8.5/35 patches/8 upstream CTest/8 SVG tests. Seven runtime module names match hash receipts (module binaries not included). Two distinct native PIDs, source/project hashes, cleanup receipts, phase coverage, monotonic timestamps/peak, reset state and warmup flags checked. 312 raw rows and 30 metric summaries independently recalculated. CSV SHA256 1214d0c0c2a7ba09fe8578f7341acd889e08161ab83500e2feeaaa15072bf112. Final local evidence ZIP SHA256 0d38747c141998d5f1830a42bbff16a6248814e8d5a0de58e88f26eb24a84e86 (1,400,718 bytes, CRC/readback verified).

## Final R3 measurement
Same candidate, SDK, probe and fixture, separate processes, each 2 warm-up +20 measured cycles. Manual processEvents vs timer-driven QApplication::exec() with verified normal ILD paint. Workload load, RL/IL/NEXT/FEXT/TDR, ILD run, close, New and three reset samples. Scheduling and paint synchronization differ intentionally; exact Cocoa/allocator mechanism not proven. ~43 seconds per process, not hours.

| Metric, cycle 3→22 | Manual | Normal loop |
|---|---:|---:|
| Footprint delta bytes | 33079296 | 1179648 |
| Footprint slope bytes/cycle | 1756180.018 | 7293.546 |
| RSS delta bytes | 5259264 | 2179072 |
| Malloc live delta bytes | 1016816 | -291792 |
| Malloc allocated delta bytes | 10305536 | 1097728 |
| Malloc blocks delta | 111455 | 99056 |
| Malloc blocks slope/cycle | 5859.729 | 5205.983 |
| Widget/top-level delta | 0/0 | 0/0 |
| Thread delta | 0 | 1 |
| FD delta | 0 | 0 |

Normal loop reduces footprint endpoint delta 96.4339% and slope 99.5847%. Previous steep growth not reproduced. Normal loop range 49.465792–53.135872 MB; live bytes decrease, one thread step 12→13 then stable. Cache/input checks pass. Normal malloc block counter still increases 96887→195943 despite lower live bytes; exact counter semantics/attribution unknown. R1 Windows x64/ARM64 manual reset private-byte deltas +1568768/+471040, slopes +114315.64/+56276.56 bytes/cycle. Recurring widgets fixed; one first-use anonymous x64 widget remains unidentified, no repeated accumulation. No unconditional long-duration memory stability or residual leak attribution.

## Disposition
MEM-01/02/03/04/07/08 scoped PASS. MEM-06 scoped PASS recurring widget ownership defect, noted first-use x64 widget and one-time macOS thread. MEM-05 NOT QUALIFIED: dominant macOS footprint trend is strongly test-method-sensitive, remaining block counter and Windows normal-loop/long-duration trend unqualified. Retain prior NQ-06 FAIL gate, not a new confirmed leak finding. Issue #144 remains open for residual resource attribution; validated ownership fix remains integrated. Execution and evidence adjudication CLOSED, technical completion NOT COMPLETE under original all-PASS rule. No additional run, no main merge, tag, version bump or publication. All prior release gates retained. Separate focused residual qualification only if subsequently authorized, not another automatic repeat. See prior R1/R2 reports for full context.
