# 024_19 — Native Memory Lifecycle Qualification

**Execution and evidence review concluded; technical qualification FAIL / NQ-06 FAIL / release BLOCKED.** Not COMPLETE under the original all-PASS completion rule. No product changes or release operations.

## Evidence

- Exact baseline: `7c67adf4dd8e124ae27b109a91ba4338c111be7f`, tree `0694ce47d1069ce7d907414c33faaf50b1605f9f`.
- Exact candidate: `1364d7e8e7db573b3b737dd6ab4b070078b72ff5`, tree `e5e171e68a2e8993494d6671780286ba6cf92b5d`. PR #142 draft/unmerged; main unchanged. Diagnostic commit `afc17e2b98523fd3560b96642643d4199b117f34`.
- [First run](https://github.com/july-rust/SParamView-Public/actions/runs/47595169951) failed before measurements due to shallow Git parent formatting. One corrected [native run 47600336850](https://github.com/july-rust/SParamView-Public/actions/runs/47600336850) succeeded, all four jobs.
- Artifact IDs and independently recomputed ZIP SHA-256:
  - x64 15968655711: `a24ea0b20245940858594835c32671ce157f315b7a5c0f8cea940f215a11a8ac`
  - ARM64 15967584264: `de26aabd464874fb9c43e46ae9db534d547a0e25f74047decff706e189255b74`
  - macOS 15966809962: `37729628a8f7d1f67afbfe17174890f74ab2b8f89c7dfd4ba69dd2bee0c671e5`
  - reconciliation 15968237007: `1680f297315f908c089fc6beaad74c9ef6d82fcbe1944e0c209a2a44038ac50f`
- All four ZIP CRCs, three per-member SHA manifests, six executable hashes/native PE or Mach-O headers and source/fixture hashes verified. Identical loaded Qt hashes per platform confirmed from receipts (Qt DLL/framework bytes not separately included). Qt 6.8.5, 35 pinned patches, 8 upstream CTest and 8 SVG deep nesting rows per SDK receipt.
- Six native processes, 12 cycles each (2 warm-up, 10 measured): 60 measured + 12 warm-up. S4P 8193 points, SHA-256 `fe41e603e126f900c78477097e68242e47559da25570a1f79402bc6e4d333394`. Restored confirmed mapping, ran RL/IL/NEXT/FEXT/TDR and ILD, closed ILD, triggered New, sampled three reset stages, normal close and Cache Session removal.
- Independently parsed all 516 JSONL rows, compared each field with aggregate CSV, recomputed all 48 metric summaries (median, first/last delta, least-squares slope via pairwise covariance identity). All matched. Raw CSV in reconciliation artifact SHA-256 `fbe4a0a7eabd140ef604dd7bf7dbc4354b3b0e948f7a5e512f25d265e4937516`.

## Measured reset trend

Deltas are from measured cycle 3 to 12, median of three reset observations each; MB = 1,000,000 bytes. Baseline and candidate use same SDK per OS, not as-shipped binaries.

| Platform | Variant | RSS delta bytes | Private bytes / footprint delta bytes | Private/footprint slope bytes/cycle | Widgets | Top-level widgets |
|---|---|---:|---:|---:|---|---|
| Windows x64 | Baseline | 2318336 | 2183168 | 230691.68 | 337→427 | 25→43 |
| Windows x64 | Candidate | 2232320 | 1544192 | 170617.02 | 337→427 | 25→43 |
| Windows ARM64 | Baseline | 1519616 | 1277952 | 108730.18 | 336→426 | 25→43 |
| Windows ARM64 | Candidate | 1490944 | 1490944 | 164013.77 | 336→426 | 25→43 |
| macOS ARM64 | Baseline | 4423680 | 18071616 | 1969068.22 | 335→425 | 24→42 |
| macOS ARM64 | Candidate | 3424256 | 16220160 | 1858938.57 | 335→425 | 24→42 |

Both versions on all platforms retain exactly 10 additional widgets and 2 top-level widgets per cycle after initial warm-up, independent of reset samples. Loaded/basic counts stable within cycle, increase realized by ILD close, no further change after New. Main-window children, reset worker count, threads and handles/FDs stable. All six cache sessions removed; fixture/project bytes preserved. This is evidence of persistent per-cycle GUI object retention, not a proof that all OS memory increase is leaked heap. Shared baseline symptom does not justify acceptance. macOS footprint increases materially and does not plateau within the observed workload.

## Source investigation

Both source revisions allocate `aggressor_ = new QComboBox;` without explicit parent, only insert into form for COM, otherwise hide. Candidate [allocation](https://github.com/july-rust/SParamView-Public/blob/1364d7e8e7db573b3b737dd6ab4b070078b72ff5/src/gui/analysis/analysis_windows.cpp#L939), [conditional ownership](https://github.com/july-rust/SParamView-Public/blob/1364d7e8e7db573b3b737dd6ab4b070078b72ff5/src/gui/analysis/analysis_windows.cpp#L990-L1001). Eye also omits allocated fromGhz_ from form; Eye retention not measured here. Strong source-level ownership suspect; per-object identity and complete footprint attribution not dynamically verified. [Separate remediation issue #144](https://github.com/july-rust/SParamView-Public/issues/144). Do not modify production in this qualification.

## Disposition

| Gate | Result | Basis |
|---|---|---|
| MEM-01 | PASS scoped | exact source trees, native probe architecture, matched Qt module receipt hashes |
| MEM-02 | PASS | 60 measured and 12 warm-up cycles |
| MEM-03 | PASS scoped | analysis QPointer/cache weak pointer released, workspace state cleared; extra widgets handled in MEM-06 |
| MEM-04 | PASS | complete 516 rows, all metrics |
| MEM-05 | FAIL | sustained observed growth, no demonstrated plateau or acceptable attribution |
| MEM-06 | FAIL | +10 widgets/+2 top-level widgets each cycle in both variants, all platforms |
| MEM-07 | PASS scoped | session directory removed after normal exit, fixture/project preserved; not exhaustive unrelated temp paths |
| MEM-08 | PASS | independent 516-row, 48-summary reconciliation |

NQ-06 FAIL. Original #143 release gates remain in force. Scope is one S4P, one advanced ILD workflow, ten measured cycles per native variant, pre-confirmed mappings, no save prompt coverage, common patched runtime and diagnostic entrypoint, not all long-duration workloads or exhaustive memory attribution. No arbitrary SLA or leak-free claim. No new workflow initiated after successful bounded retry. No product modifications, main merge, version bump, tag, publication, or automatic 024_20. Remediation and same-protocol requalification required before technical completion.
