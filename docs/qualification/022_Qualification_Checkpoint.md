# 022 — Qualification checkpoint (NOT A RELEASE)

Baseline v1.4.4: `7c67adf4dd8e124ae27b109a91ba4338c111be7f`.

## Verified checkpoint

CI [#732](https://github.com/july-rust/SParamView-Public/actions/runs/46401181010), PR head `2ed0f1de2df91a3deef6c077b2c38c320593236b`, checkout synthetic merge `0536a1dd387f444bbab6b4389d6a877e2f3a9d9b`, all ten non-publication jobs plus independent CodeQL #87 and Audit #41 passed. Core and ASan/UBSan each 75/75, macOS 89/89, Windows x64 and native ARM64, native Cocoa, actual extracted Windows ZIPs, macOS ZIP/DMG and package-contained demo/resources passed. Original nonprivate 494 of 570 numerical/application IDs verified (401 core, 93 GUI/CLI); EYE-01 explicit reject criterion replaces aliased delay criterion, one new hidden-DC warning test, nine supplemental ICN grids. The other 76 rows require the actual private S36P bytes. This is not a complete 647-item audit.

Paired v1.4.4 baseline at same Linux runner, median process time, maximum observed RSS (KiB):

| Case | Baseline ms | Candidate ms | Time ratio | Baseline max KiB | Candidate max KiB |
|---|---:|---:|---:|---:|---:|
| S36P / 12000-point import | 4670.168 | 4709.773 | 1.008 | 5848 | 5916 |
| S36P reopen | 757.346 | 755.899 | 0.998 | 4568 | 4628 |
| S36P trace benchmark | 843.800 | 842.320 | 0.998 | 16396 | 16464 |
| Eye FFT 65536, 5 runs/process | 144.497 | 147.706 | 1.022 | 11360 | 11368 |
| ICN 1677 points, 8 paths, 5 runs/process | 7.806 | 14.275 | 1.829 | 5016 | 5096 |
| ICN 12000 points, 8 paths, 5 runs/process | 42.197 | 89.202 | 2.114 | 8872 | 10500 |
| ICN 65536 points, 8 paths, 3 runs/process | 140.995 | 295.641 | 2.097 | 30020 | 38288 |

Performance is descriptive (synthetic Linux, not platform-wide SLA). ICN accuracy correction is slower with bounded PSD reuse; the larger measured memory overhead is disclosed. Original continuous-reference and nine-grid regression passed. Native interactive and large-private-file performance remain unqualified.

Exact 481-file inventory; 375 identical to original 019 source bytes, 55 changed existing files, 51 added files relative to 019. Only 36 unchanged files retain 3661 lines of prior partial manual review; inventory is not full semantic review. Existing 8 release identities/155 API asset metadata/digests matched preserved baseline. Native Windows ARM64 screenshots directly inspected: compact EN/KO/JA at 984x688 and advanced 1024x768 images; combined Eye PNG 264x876 unreadably narrow (GUI-02). New export uses bounded independent 1200px canvas preserving view axes and qualification metadata; latest regression and screenshot review pending. Mac Calc installation succeeded in #732 and UNO Basic CSV roundtrip passed on macOS and Windows x64. Interactive dialogs and actual Excel not verified.

New candidate work: original M1/M2 mutation controls, representative TSan, package direct relative guide target staging and runtime dependency inventory, precise Windows Qt/MSVC notice, exact Qt 6.8.2 Linux original environment, full tracked source archive and cppcheck diagnostic evidence. These additions require exact-head CI; no PASS inferred from implementation.

## Fail closed

The publisher refuses v1.4.5 without exact-tree receipt `022_Final_Release_Receipt.json`, all 18 original defects plus new GUI-02 PASS, EYE-02 and EYE-03 LIMITATION_QUALIFIED, all eleven mandatory gates PASS with evidence references. A receipt is not a substitute for evidence. No such receipt is issued. Actual private source bytes remain inaccessible; no data is uploaded. Full semantic source audit, full 647-ledger review, physical replay and final native package, performance acceptance, dependency/source delivery and document/screenshots, actual main CI-only publication path and independent final qualification remain open. No version bump, merge, tag or publication.

Exact original Qt 6.8.2 Workspace geometry passed in [source/Qt audit #1](https://github.com/july-rust/SParamView-Public/actions/runs/46407797319); new readable 1200x1476 Eye PNG captured, but advanced normal-paint test needs explicit real viewport scrolling and rerun. All 142 tracked C++ inputs scanned and 18 diagnostics individually adjudicated; see [static diagnostic adjudication](022_Static_Diagnostic_Triage.md). Full semantic source review is separate.
