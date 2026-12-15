# [032_12] Residual CodeQL Alert Review & Audit Evidence Reconciliation

## Immutable review baseline

- main: `7c6c29a4ee4f5a0c6f8af1fe3632316db8e4e49c`; tree `e468901889b4f5e6fa861c0560878dc07f52264a`.
- PR #159 / 032_07: `7fc32f90b2247e0f97b1faf20211272f784241d7`.
- PR #160 / 032_08: `5ba1305db11784cae433f9529e9babc3cc4869a2`.
- PR #161 / 032_09: `fe39ad2f747fcb2a7403d8b4a71249d9a28df480`.
- PR #162 / 032_10: `297fb3d17b111f00d5a6567a083d0d56b3481b18`.
- PR #163 / 032_11: baseline itself. All five merged.
- [Main CI 49227325600](https://github.com/july-rust/SParamView-Public/actions/runs/49227325600) and [Advanced 49227325594](https://github.com/july-rust/SParamView-Public/actions/runs/49227325594) succeeded at this SHA.
- [Read-only inventory run 49283238127](https://github.com/july-rust/SParamView-Public/actions/runs/49283238127), job 151631178036, artifact 16749472964 (032-12-main-alert-inventory; raw API JSON, SHA-256 05aa205fbebd68197277660a74e174778e8059cf2e5b09ecdb33f6518d9e9dcd). The temporary workflow runs only on a separate audit branch, requests security-events: read, queries refs/heads/main, and changes no alert. All 166 open records identify the immutable baseline SHA.

| Snapshot | Total | Open | Fixed | Dismissed | Open Error | Open Warning | Open Note |
|---|---:|---:|---:|---:|---:|---:|---:|
| 032_04 historical, ddb81fd | 842 | 621 | 221 | 0 | 1 | 23 | 597 |
| 032_06 historical, 1c01665 | 910 | 166 | 744 | 0 | 0 | 59 | 107 |
| 032_12 start, 7c6c29a | 911 | 166 | 745 | 0 | 0 | 59 | 107 |

Open security severity: high 34 (all cpp/path-injection); none specified 132. Compared with the prior 166-open register, #1094 (cpp/complex-block, channel_gui_tests.cpp:199) is fixed and #1125 (same rule, channel_gui_tests.cpp:200) is new; the other 165 open alert numbers persist. The latter is a test-maintainability note on the main GUI test body, not a numerical/export failure. PR #163's version and export regressions remain; do not remove assertions to reduce a complexity note.

## Extraction and historical evidence

- The earlier [Release C++ job 150908118403](https://github.com/july-rust/SParamView-Public/actions/runs/49059669239/job/150908118403) explicitly used build-mode none and reported 192/197 C++ files scanned. The 032_04 historical report is retained as a historical record, not a current conclusion.
- PR #158 (merged as `1c01665a27dab0eb541b0658cb0ba369075ddb28`) changed release analysis to a manual C++20 build with Qt, explicit qualification/fuzz and Windows fault-path extraction, retaining security-and-quality queries. [Main C++ job 151024258863](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151024258863) reports 197/197 scanned files, 210 ExtractedFiles rows, 0 ExtractionWarnings, 0 FailedExtractorInvocations, 147/147 tracked C/C++ source files in the extraction diagnostic.
- [Current release C++ job 151442927190](https://github.com/july-rust/SParamView-Public/actions/runs/49227325600/job/151442927190) repeats 197/197 scanned, 210 ExtractedFiles rows, 0 warnings, 0 failed invocations, and all 147 tracked C/C++ source files extracted. The diagnostic labels these tracked .c/.cc/.cpp/.cxx paths as translation units; unity-included source partitions are not separately compiled translation units. The 147 denominator is not the 197 scanner file-coverage denominator. The historical missing five are not individually identified by the old summary alone; current build-based coverage is independently complete under both recorded criteria.
- [Current Advanced buildless C++ job](https://github.com/july-rust/SParamView-Public/actions/runs/49227325594/job/151442742447) reports 193/197; this separate buildless workflow is not the release manual-build extraction gate.
- Raw Release SARIF C++ 137, Python 29, Actions 0 = 166; GitHub open 166 at this SHA. Counts coincide for this snapshot, not a universal equivalence. 34 C++ path-injection, 24 poorly-documented-function, no Python empty-except. The decline from 621 open follows changed extraction and historical repairs, not 455 independently repaired defects. No query or rule suppression.

## Individual residual path review (33/33)

All rows below are **Open at the baseline**, rule **cpp/path-injection**, severity warning, security severity high. Locations are from the live API at the pinned SHA, not inferred numbering. The verdict describes engineering source review and proposed change; it does not claim a GitHub state transition, a completed CI run, or adversarial-filesystem certification.

| Alert | Baseline source | Function | Test purpose | Disposition | Evidence |
|---|---|---|---|---|---|
| [#1060](https://github.com/july-rust/SParamView-Public/security/code-scanning/1060) | `tests/audit021/application_probe.cpp:23` | main (pin) | Rewrite synthetic network.s1p to verify pinned cache revision | INTENTIONAL | audit021/replay.py owns TemporaryDirectory; intentional mutation of synthetic input; existing source-cache replay |
| [#1061](https://github.com/july-rust/SParamView-Public/security/code-scanning/1061) | `tests/audit022/physical/probe.cpp:12` | main | Export physical trace to caller-provided file | INPUT PROTECTION CHANGE | physical/reference.py owns TemporaryDirectory; private run_local harness checks source hashes; add source/cache identity preflight |
| [#1062](https://github.com/july-rust/SParamView-Public/security/code-scanning/1062) | `tests/channel_analysis/channel_common_tests.cpp:108` | snapshotTests | Create synthetic S2P | SCRATCH ISOLATION CHANGE | channel_common_core; caller parent is not owned |
| [#1063](https://github.com/july-rust/SParamView-Public/security/code-scanning/1063) | `tests/channel_analysis/channel_common_tests.cpp:143` | snapshotTests | Create synthetic ILD S6P | SCRATCH ISOLATION CHANGE | channel_common_core; caller parent is not owned |
| [#1064](https://github.com/july-rust/SParamView-Public/security/code-scanning/1064) | `tests/channel_analysis/channel_common_tests.cpp:176` | snapshotTests | Create synthetic ICN S8P | SCRATCH ISOLATION CHANGE | channel_common_core; caller parent is not owned |
| [#1065](https://github.com/july-rust/SParamView-Public/security/code-scanning/1065) | `tests/channel_analysis/com_causal_channel_tests.cpp:51` | testActualS4pFromSource | Synthetic causal S4P | SCRATCH ISOLATION CHANGE | channel_com_causal_s4p_pipeline |
| [#1066](https://github.com/july-rust/SParamView-Public/security/code-scanning/1066) | `tests/channel_analysis/com_eq_candidate_contract_tests.cpp:78` | main | Synthetic candidate EQ S4P | SCRATCH ISOLATION CHANGE | channel_com_eq_candidate_contract |
| [#1067](https://github.com/july-rust/SParamView-Public/security/code-scanning/1067) | `tests/channel_analysis/com_eq_search_qualification_tests.cpp:20` | main | Synthetic EQ search S4P | SCRATCH ISOLATION CHANGE | channel_com_eq_search_qualification |
| [#1068](https://github.com/july-rust/SParamView-Public/security/code-scanning/1068) | `tests/channel_analysis/com_fixed_crosstalk_012_35_tests.cpp:49` | main / write | Synthetic fixed crosstalk S8P | SCRATCH ISOLATION CHANGE | channel_com_012_35_fixed_crosstalk |
| [#1069](https://github.com/july-rust/SParamView-Public/security/code-scanning/1069) | `tests/channel_analysis/com_fixed_noise_012_36_tests.cpp:41` | main / write | Synthetic fixed noise S8P | SCRATCH ISOLATION CHANGE | channel_com_fixed_eq_noise_jitter |
| [#1070](https://github.com/july-rust/SParamView-Public/security/code-scanning/1070) | `tests/channel_analysis/com_fixed_victim_012_34_tests.cpp:121` | main / writeSyntheticS4p | Synthetic fixed victim S4P | SCRATCH ISOLATION CHANGE | channel_com_012_34_fixed_victim |
| [#1072](https://github.com/july-rust/SParamView-Public/security/code-scanning/1072) | `tests/channel_analysis/com_physical_channel_tests.cpp:63` | sourceSnapshotCircuitTest | Synthetic physical S4P | SCRATCH ISOLATION CHANGE | channel_com_physical_test_cases |
| [#1073](https://github.com/july-rust/SParamView-Public/security/code-scanning/1073) | `tests/channel_analysis/com_physical_contract_012_33_tests.cpp:161` | main / writeSyntheticS4p | Synthetic fixed physical S4P | SCRATCH ISOLATION CHANGE | channel_com_012_33_physical_contract |
| [#1074](https://github.com/july-rust/SParamView-Public/security/code-scanning/1074) | `tests/channel_analysis/com_physical_contract_012_33_tests.cpp:91` | testTwoVictimIdentity | Synthetic two-victim S8P | SCRATCH ISOLATION CHANGE | channel_com_012_33_physical_contract |
| [#1075](https://github.com/july-rust/SParamView-Public/security/code-scanning/1075) | `tests/direction_tests.cpp:25` | main | Synthetic direction S2P | SCRATCH ISOLATION CHANGE | bidirectional_direction_delta |
| [#1076](https://github.com/july-rust/SParamView-Public/security/code-scanning/1076) | `tests/file_loss_019_probe.cpp:25` | main (mapping) | Read back intentionally exported mapping | INTENTIONAL | check_file_loss_019.py owns TemporaryDirectory and explicitly tests replacement and prior-file preservation |
| [#1077](https://github.com/july-rust/SParamView-Public/security/code-scanning/1077) | `tests/golden_tests.cpp:22` | main | Synthetic golden S2P | SCRATCH ISOLATION CHANGE | golden_touchstone_numerics and 022 mutation replay |
| [#1078](https://github.com/july-rust/SParamView-Public/security/code-scanning/1078) | `tests/hardening_tests.cpp:10` | write | Write and intentionally mutate synthetic fixture | SCRATCH ISOLATION CHANGE | hardening_* tests; use exclusively created scratch child |
| [#1079](https://github.com/july-rust/SParamView-Public/security/code-scanning/1079) | `tests/hardening_tests.cpp:26` | main (invalid_cached_frequency lambda) | Intentionally corrupt synthetic cache | SCRATCH ISOLATION CHANGE | hardening_invalid_cached_frequency; use exclusively created scratch child |
| [#1080](https://github.com/july-rust/SParamView-Public/security/code-scanning/1080) | `tests/real_file_probe.cpp:15` | main | Write matrix.bin results | INPUT PROTECTION CHANGE | check_real_files.py and validate_arm64_native.py separate source/output; preflight source/cache aliases |
| [#1081](https://github.com/july-rust/SParamView-Public/security/code-scanning/1081) | `tests/real_file_probe.cpp:28` | main | Write metadata.txt results | INPUT PROTECTION CHANGE | same real-file probe; protect all destinations before writing |
| [#1082](https://github.com/july-rust/SParamView-Public/security/code-scanning/1082) | `tests/spreadsheet_probe.cpp:13` | main (read mode) | Read explicitly selected mapping CSV | INTENTIONAL | read-only in this mode; no directory deletion; generation is a different explicit mode |
| [#1083](https://github.com/july-rust/SParamView-Public/security/code-scanning/1083) | `tests/termination_probe.cpp:6` | main | Read mapping supplied by caller | INTENTIONAL READ / RELATED PROTECTION | validate_arm64_native.py separates source/mapping/output; related output preflight protects both |
| [#1084](https://github.com/july-rust/SParamView-Public/security/code-scanning/1084) | `tests/termination_probe.cpp:10` | main | Write termination index CSV | INPUT PROTECTION CHANGE | validate_arm64_native.py uses dedicated outputs; reject source/mapping/cache aliases |
| [#1085](https://github.com/july-rust/SParamView-Public/security/code-scanning/1085) | `tests/termination_probe.cpp:12` | main | Write individual termination binary results | INPUT PROTECTION CHANGE | same termination probe; preflight all outputs before any write |
| [#1086](https://github.com/july-rust/SParamView-Public/security/code-scanning/1086) | `tests/v133_csv_tests.cpp:67` | main | Read newly generated mapping CSV | SCRATCH ISOLATION CHANGE | v133_csv_roundtrip_security; previous recursive cleanup could delete caller parent |
| [#1087](https://github.com/july-rust/SParamView-Public/security/code-scanning/1087) | `tests/v133_csv_tests.cpp:80` | main / readBytes | Compare generated mapping bytes | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1088](https://github.com/july-rust/SParamView-Public/security/code-scanning/1088) | `tests/v133_csv_tests.cpp:95` | main / writeBytes | Write legacy CSV fixture | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1089](https://github.com/july-rust/SParamView-Public/security/code-scanning/1089) | `tests/v133_csv_tests.cpp:106` | main / writeBytes | Write legacy spacing CSV fixture | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1090](https://github.com/july-rust/SParamView-Public/security/code-scanning/1090) | `tests/v133_csv_tests.cpp:112` | main / writeBytes | Write v2 fixture | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1091](https://github.com/july-rust/SParamView-Public/security/code-scanning/1091) | `tests/v133_csv_tests.cpp:120` | main / writeBytes | Write damaged v3 fixture | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1092](https://github.com/july-rust/SParamView-Public/security/code-scanning/1092) | `tests/v133_csv_tests.cpp:128` | main / writeBytes | Write malformed version CSV | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |
| [#1093](https://github.com/july-rust/SParamView-Public/security/code-scanning/1093) | `tests/v133_csv_tests.cpp:139` | main / writeBytes | Write unclosed-quote CSV | SCRATCH ISOLATION CHANGE | same CSV test; parent preservation |

All 33 are test/qualification paths; no production algorithm change is warranted. The existing test programs write fixed filenames within caller-provided roots, so using an existing parent may clobber unrelated files; v133_csv_tests additionally recursively removes the caller root. Ordinary CI paths are separate build directories, but standalone invocations must not depend on the caller providing an empty folder. The candidate introduces OwnedTestDirectory: atomically creates a new child of the supplied parent, uses only that child for synthetic fixtures and cache mutations, cleans only the created child after cache handles close. Existing cleanup type remains unchanged for unrelated tests. The explicit output probes retain their caller-selected output interface and intentional result replacement within dedicated output directories; new preflight protects source/mapping/cache identities including hard-link aliases before any output write. They do not promise protection against an adversarial parent directory race or preserve an explicitly chosen existing regular result file. Private measured-source harness and audit021 pin mutation contracts are retained.

New CTest audit_032_test_scratch_preservation exercises existing fixture names plus unrelated nested data, repeated CSV invocations, direction and hardening tests, real probe source hard-link alias and termination mapping hard-link alias; requires specific read-only error and no partial output or changed input bytes. Existing numerical, file-preservation and CodeQL extraction gates remain mandatory. Physical input data are not available for a new private measured-channel replay; the probe is compiled by Release CodeQL and its existing private harness remains unchanged. No new product functionality, version, or release.

## Previous dispositions

- #667 Fixed in API. The historical most_recent_instance commit `bdc181d691a4ca2c6cb2c08ff85777e8cf83ffd0` is PR #155 Eye metadata, not the actual RSS fix. Actual implementation `237021ccf307ca2c94edaefed3a074e7264165f2`, exit-race follow-up `25836c132327d74cdf62152b669692a7a5716672`, merge PR #156 `f7428acca8fa18fda525dc681a333e4417eb955d`. Latest scripts retain explicit exception and race handling. Latest Python SARIF has zero py/empty-except.
- #1059 Fixed in API, most_recent_instance `f7428acca8fa18fda525dc681a333e4417eb955d`. Actual fix is PR #157, source commit `d6f37dad8a5ad0ebe9bec2f5772e1076e95a7e0b`, merge `ddb81fd5db1b9ab6f9fa9ae311e2f92aef0c451b`. The merge diff changes `from unittest import mock` to `import unittest.mock as mock` while retaining `import unittest`; it is not a ctypes import change. Current source retains the change. The alert instance SHA is not the fix commit.
- #1071 Open, **INTENTIONAL** within the 032_07 documented local-caller boundary, not dismissed/fixed. The cache, CLI, cache-session, project workspace and output-identity guard blobs are unchanged from 032_07 review baseline; no repeated product change. Adversarial writable directories remain outside that disposition.
- #28 Open, **INTENTIONAL**: maxBins 32769 and operation-budget guard; test constructs 32770-point grid and checks rejection. No limit changes.
- 24 poorly-documented-function warnings remain maintenance findings, not evidence of runtime defects. IDs and actual source positions: #1111 (`tests/qt_tests.cpp:15`), #1110 (`tests/v133_parser_tests.cpp:30`), #1109 (`tests/v116_regression_tests.cpp:27`), #1108 (`tests/mapping_tests.cpp:13`), #1107 (`tests/core_tests.cpp:19`), #1106 (`tests/channel_analysis/com_voltage_scaling_tests.cpp:83`), #1105 (`tests/channel_analysis/com_combined_tail_tests.cpp:259`), #1104 (`tests/channel_analysis/com_aggressor_voltage_tests.cpp:148`), #1103 (`src/plot.cpp:326`), #1102 (`src/gui/analysis/analysis_windows.cpp:2570`), #1101 (`src/gui/analysis/analysis_windows.cpp:2695`), #1100 (`src/cli.cpp:64`), #770 (`src/ui_language.hpp:69`), #748 (`tests/workspace_tests.cpp:1250`), #721 (`src/gui/analysis/analysis_windows.cpp:1988`), #92 (`src/window_mapping.cpp:33`), #90 (`src/window_validation.cpp:57`), #88 (`src/window_export.cpp:111`), #87 (`src/report.cpp:219`), #86 (`src/touchstone.cpp:439`), #85 (`src/gui/analysis/analysis_windows.cpp:921`), #83 (`src/core.cpp:102`), #80 (`src/channel_analysis/com_jitter.cpp:68`), #79 (`src/channel_analysis/com_dfe.cpp:45`). No mass-commenting or suppression. #1125 is a separate complex-block note.
- #30, #1052, #248, #997, #1005, #1008, #1009 are Fixed in live API; #984 remains Open as intentional optional-return reference fixture, unmodified.
- 032_08 (#160): validate RSS positive integer samples across platforms; zero samples cannot report success. 032_09 (#161): tempfile-backed stdout/stderr rather than unconsumed PIPE buffers, bounded exit/cleanup and large-output regression. Both changes remain in baseline source and original main CI was successful; no rerun of identical baseline SHA.

## Historical pre-merge closure requirements

This section preserves the pre-change closure criteria. See the final post-merge verification below for the actual outcome. Candidate code commits `8d2594c89ac6d4819435be7cc5b62b630fbdd0b5` and `74181e59b548e16d5b72fd5aa77784d886e22ad2` implement the test-only changes. Engineering disposition for each row is recorded; GitHub alert states after the candidate must be checked independently. Do not mark remediation complete until regression, required CI and CodeQL pass, merge is verified, and post-merge inventory is reconciled. Do not change the version or publish a release. No suppression, dismissal, rule reduction, or relaxed numerical acceptance.

## Final post-merge verification (2026-12-15 KST)

**032_12: CLOSED — PASS within documented scope.** PR [#164](https://github.com/july-rust/SParamView-Public/pull/164) merged as `ad56771e31b447ed8a73e16f5f0672401142b0e2`, tree `81816ba4d43309389d6e02280fb91f191e35133e`, identical to the qualified PR tree. This is the analyzed **product-code baseline**; this subsequent Markdown-only evidence reconciliation does not claim a new CodeQL scan of a documentation commit.

- Main [three-platform CI 49412943278](https://github.com/july-rust/SParamView-Public/actions/runs/49412943278) and [CodeQL Advanced 49412943261](https://github.com/july-rust/SParamView-Public/actions/runs/49412943261): success. New scratch preservation CTest passed Linux Release and ASan/UBSan 79/79 each, Windows x64 and ARM64 99/99 each, macOS ARM64 94/94. Native Windows ARM64 packaged gate passed; standalone new CTest is not separately evidenced within that packaged gate.
- Main [Release C++ job 152093047990](https://github.com/july-rust/SParamView-Public/actions/runs/49412943278/job/152093047990): 197/197 scanner files, 147/147 tracked C/C++ source paths extracted, 210 diagnostic ExtractedFiles rows, zero extraction warnings and failed invocations. Python 111/111, Actions 15/15. Main raw SARIF C++ 113 (path-injection 10, poorly-documented-function 24), Python 29 (empty-except 0), Actions 0. The PR raw total 132 and path-injection 0 are not the final main inventory.
- Postmerge [inventory run 49413019785](https://github.com/july-rust/SParamView-Public/actions/runs/49413019785), job 152093133564, artifact [16821880277](https://github.com/july-rust/SParamView-Public/actions/runs/49413019785/artifacts/16821880277), SHA-256 `ff49702b343802c90ebaf4f90fde92cc36f491fa1bcd6de4861e17017b849b4a`. All 911 IDs reconciled with baseline; zero new or missing IDs; all 142 open instances identify the exact analyzed commit above. Artifact retention is 14 days; the register below and [final PR receipt](https://github.com/july-rust/SParamView-Public/pull/164#issuecomment-7717947516) preserve the decision evidence independently of artifact availability.
- Temporary inventory workflow removed on separate audit branch in `a6cf74ed5382d80cdf31765936b329fdcff378d8`. No alert mutation, suppression or rule reduction. Latest release v1.4.7 (ID 479136738, 26 assets) retained; publication gate CI-only; 10 predecessor releases/207 assets verified. No new release.
 
| Snapshot | Total | Open | Fixed | Dismissed | Error | Warning | Note | High |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 032_12 start | 911 | 166 | 745 | 0 | 0 | 59 | 107 | 34 |
| 032_12 final analyzed main | 911 | 142 | 769 | 0 | 0 | 35 | 107 | 10 |

### Final individual disposition reconciliation

- **Fixed (24):** #1062–1070, #1072–1075, #1077–1079, #1086–1093. All 24 changed from Open to Fixed in the actual API; all are scratch-isolation cases.
- **Open with input-protection change (5):** #1061, #1080, #1081, #1084, #1085. Explicit caller-selected output paths remain; source/cache/mapping identity preflight guards are implemented. Static path findings are retained, not claimed fixed or dismissed.
- **Open intentional test operations (4):** #1060, #1076, #1082, #1083. #1071 separately remains Open under the 032_07 local-trusted-directory boundary. No adversarial directory certification is implied.
- #667, #1059, #30, #1052, #248, #997, #1005, #1008, #1009 remain Fixed. #28, #984, #1125 and all 24 documentation warnings retain the previous dispositions. No new Alert after 032_12.
- Limitations: private measured-channel replay was not run (private source unavailable); physical probe was compiled by Release CodeQL. Historical names of the five omitted buildless files cannot be reconstructed from the retained old summary alone. Current manual-build extraction completeness is independently verified; neither limitation is represented as a passing unperformed test.

### Durable final Open Alert register (142 IDs)

| Rule | Count | Alert numbers |
|---|---:|---|
| `cpp/complex-block` | 3 | #923, #1095, #1125 |
| `cpp/complex-condition` | 1 | #995 |
| `cpp/constant-comparison` | 1 | #28 |
| `cpp/declaration-hides-variable` | 5 | #649, #1096, #1097, #1098, #1099 |
| `cpp/equality-on-floats` | 44 | #1, #2, #3, #4, #5, #6, #7, #9, #10, #11, #12, #13, #14, #15, #16, #17, #18, #21, #22, #23, #24, #25, #26, #27, #687, #688, #689, #980, #1041, #1042, #1048, #1112, #1113, #1114, #1115, #1116, #1117, #1118, #1119, #1120, #1121, #1122, #1123, #1124 |
| `cpp/include-non-header` | 19 | #32, #33, #34, #35, #36, #37, #38, #39, #40, #41, #42, #43, #44, #45, #46, #47, #48, #49, #50 |
| `cpp/large-parameter` | 5 | #650, #651, #652, #653, #654 |
| `cpp/loop-variable-changed` | 1 | #77 |
| `cpp/path-injection` | 10 | #1060, #1061, #1071, #1076, #1080, #1081, #1082, #1083, #1084, #1085 |
| `cpp/poorly-documented-function` | 24 | #79, #80, #83, #85, #86, #87, #88, #90, #92, #721, #748, #770, #1100, #1101, #1102, #1103, #1104, #1105, #1106, #1107, #1108, #1109, #1110, #1111 |
| `py/import-and-import-from` | 4 | #655, #656, #1004, #1044 |
| `py/mixed-returns` | 1 | #984 |
| `py/polluting-import` | 1 | #987 |
| `py/print-during-import` | 2 | #985, #986 |
| `py/unused-global-variable` | 3 | #668, #669, #989 |
| `py/unused-import` | 17 | #657, #658, #659, #660, #661, #662, #664, #665, #666, #926, #955, #988, #990, #1003, #1006, #1007, #1010 |
| `py/unused-local-variable` | 1 | #670 |

032_13 may proceed from the verified code baseline. This evidence-only update does not alter product behavior, version, tags, test requirements, or CodeQL coverage.
