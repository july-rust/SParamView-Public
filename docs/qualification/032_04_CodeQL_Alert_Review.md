# [032_04] Complete CodeQL Alert Review and Residual Defect Remediation

## 1. Scope and immutable baseline

- Repository: `july-rust/SParamView-Public`
- Target: `main`
- Inventory baseline commit: `ddb81fd5db1b9ab6f9fa9ae311e2f92aef0c451b`
- Inventory timestamp: 2026-12-13 (KST)
- Existing release tags and published artifacts: unchanged
- New release: not created
- Alert dismissal: none

The complete Code Scanning inventory was obtained through a temporary, narrowly scoped GitHub Actions workflow using `security-events: read`. The temporary workflow was removed after export. The resulting artifact contains the full JSON/CSV records for open, fixed and dismissed alerts:

- Workflow run: https://github.com/july-rust/SParamView-Public/actions/runs/49061205214
- Artifact: `032-04-codeql-alert-inventory-main`

Every open alert in this snapshot has `ref=refs/heads/main`, most-recent commit `ddb81fd5db1b9ab6f9fa9ae311e2f92aef0c451b`, and analysis key `.github/workflows/release-3platform.yml:codeql`.

## 2. Historical Code Scanning inventory (2026-12-13; not current)

| State / severity | Count |
|---|---:|
| Open Error | 1 |
| Open Warning | 23 |
| Open Note | 597 |
| **Open total** | **621** |
| Fixed | 221 |
| Dismissed | 0 |
| **All unique alerts** | **842** |

The previous 2026-12-12 snapshot was Open 647 (Error 1, Warning 23, Note 623), Closed 193, Total 840. The current snapshot is Open 621, Fixed 221, Dismissed 0, Total 842. The 28 alerts fixed since the prior snapshot are:

`#663, #667, #828–#838, #840–#842, #874–#875, #916–#917, #919, #921–#922, #993, #1049–#1051, #1059`.

Two new alert numbers appeared after the prior snapshot: `#1058` is currently open; `#1059` is fixed. Thus Open decreased by 26, Fixed increased by 28, and total unique alerts increased by 2.

## 3. Raw SARIF versus GitHub Alert state

The latest main-push Release CodeQL run (#869; run ID `49059669239`) uploaded the following raw SARIF results:

| Language | Raw SARIF results |
|---|---:|
| C/C++ | 589 |
| Python | 32 |
| GitHub Actions | 0 |
| **Total** | **621** |

The per-rule raw SARIF counts match the 621 Open GitHub alerts in the API snapshot. This is a verified reconciliation for this analysis, not an assumption that raw SARIF and Alert counts are universally interchangeable.

CodeQL Advanced run #224 also completed successfully. A separate C++ extraction-coverage issue is being investigated: the Release CodeQL log reports **192 of 197 C++ files scanned**. The workflow now decodes the existing CodeQL `ExtractedFiles`, `ExtractionWarnings`, and `FailedExtractorInvocations` diagnostic result sets before database cleanup. Historical limitation: the five individual file names are not recoverable from this retained old summary alone. The later manual-build coverage is complete (see Section 8); do not present the 192/197 snapshot as current or claim the historical identities were recovered. No analysis path, query suite, or language scope has been reduced.

## 4. Targeted alert dispositions

| Alert(s) | Current-main location / issue | Verdict | Evidence and disposition |
|---|---|---|---|
| #31 | `src/app.hpp:17`, `ss(QString)` missing-return report | FALSE POSITIVE | The inline function has an unconditional explicit `return s.toUtf8().toStdString();`. Existing workspace regression checks empty string, UTF-8 and embedded NUL. No source workaround or dismissal. |
| #28 | `src/channel_analysis/com_equalizer_search.cpp:181`, `bins <= 32769` | INTENTIONAL | This is the COM equalizer's explicit 32,769-bin one-sided FFT preflight cap. The generic direct-grid validator permits up to 65,536 points; the tighter algorithm-specific cap is not a duplicate and avoids entering candidate work that cannot be processed downstream. `tests/channel_analysis/com_equalizer_search_tests.cpp` constructs 32,770 points and verifies rejection. |
| #30 | `src/touchstone.cpp:930`, `p >= 0` | FIXED | `p` is an unsigned `uint64_t) map key. Removed the always-true nonnegative comparison and retained the upper-bound check before vector indexing. |
| #911 | `tests/workspace_tests.cpp:854`, `boundedDialogs >= 4` | FALSE POSITIVE | The counter is incremented in a Qt `QTimer::timeout` callback. The test starts the timer, opens the dialogs, and calls `settle(w)`, which processes Qt events before checking the count. Static analysis does not model that callback side effect. |
| #62, #63, #64, #67, #69, #71, #72, #73, #75, #76, #791, #792 | `src/window_ui.cpp`, Qt widgets owned through parent widgets/layouts | FALSE POSITIVE | The widgets are descendants of `MainWindow` through Qt parent/layout ownership. The existing `widgetOwnershipQualification()` test checks all tracked widgets with `QPointer`, verifies MainWindow ancestry, and verifies null pointers after MainWindow destruction. No manual deletes were added. |
| #65 | `terminationSummary`, historical resource alert | FIXED | GitHub state is Fixed. |
| #66 | `tdrReflection`, hidden checkbox | FIXED | Explicit `tdrSegment` parent was added in PR #152. The widget remains hidden; QPointer destruction qualification passed. |
| #1052 | `terminationSummary`, same widget as #65 | FIXED (confirmed by 032_12 final inventory) | Same rule, file, line and message as #65. The API timestamps show #1052 was created at 2026-12-11 05:39:29 UTC, before #65 was fixed at 10:32:52 UTC; it was not created after closure. Added an explicit `tdrSegment` QObject parent. This is safe and does not add manual deletion. |
| #667 | `scripts/stress_test.py`, empty exception handler | FIXED | Historical alert instance `bdc181d691a4ca2c6cb2c08ff85777e8cf83ffd0` is not the RSS source fix. Actual fix `237021ccf307ca2c94edaefed3a074e7264165f2`, follow-up `25836c132327d74cdf62152b669692a7a5716672`, PR #156 merge `f7428acca8fa18fda525dc681a333e4417eb955d`. RSS regression tests passed on Ubuntu, macOS and Windows in run `49059669239`. |
| #1048 | `src/channel_analysis/eye.cpp:572`, floating equality | INTENTIONAL | Exact equality identifies whether the `lower_bound` result is an original frequency node exactly at the requested analysis stop. Epsilon substitution could change node identity and interpolation behavior. |
| #292 | `src/window_ui.cpp:31`, unused static `tdrViewIdentity` helper | FALSE POSITIVE | The helper is called from `src/window_plot_controller.cpp` in the same unity translation unit: `src/window.cpp` includes both implementation partitions. Build evidence confirmed the dependency; the helper is retained. The buildless extractor analyzes the partitions separately and misses the cross-partition reference. |
| #248 | `src/touchstone.cpp`, empty `S` option branch | FIXED (confirmed by 032_12 final inventory) | The `S` token is recognized and intentionally leaves the default network parameter unchanged. Added an explanatory comment; parser behavior is unchanged. |
| #984 | `tests/audit022/eye/reference.py:81`, mixed return | INTENTIONAL | The rejected-input path returns `None`; the valid path returns the generated waveform. This is an intentional optional-result contract in the SHA-256-pinned reference fixture. The original file is preserved unchanged; the audit fixture must not be edited to silence this note. |
| #1005 | `tests/audit022/benchmark_native_navigation.py:137` | FIXED (confirmed by 032_12 final inventory) | A bounded `TimeoutExpired` during polling is normal. The handler now documents that condition and continues polling. |
| #1008, #1009 | `tests/audit022/qt_685_native_build.py` | FIXED (confirmed by 032_12 final inventory) | Optional fallback-capture errors are now written to stderr. The original CTest failure is still re-raised; fallback failure cannot turn a failing test into PASS. |
| #1059 | `tests/test_stress_test.py:6`, mixed unittest import style | FIXED | API Fixed timestamp 2026-12-13 03:05:53 UTC; instance `f7428acca8fa18fda525dc681a333e4417eb955d` is not the fix commit. PR #157 source fix `d6f37dad8a5ad0ebe9bec2f5772e1076e95a7e0b`, merge `ddb81fd5db1b9ab6f9fa9ae311e2f92aef0c451b`: `from unittest import mock` changed to `import unittest.mock as mock`. |

Historical PR #152's ownership qualification was executed successfully: the Linux GUI replay printed `031_04 widget ownership and string return PASS`; the macOS Apple Silicon replay printed the same result. The three-platform CI run `48764125040` completed successfully.

## 5. Complete Open Alert grouping and verdict register

The following register covers every one of the 621 Open alerts in the API snapshot. Ranges are inclusive and contain only the listed alert numbers. Each group shares the same rule pattern and disposition; targeted exceptions are identified individually in Section 4.

| Rule ID | Severity | Count | Alert numbers | Verdict | Basis |
|---|---|---:|---|---|---|
| `cpp/complex-block` | Note | 1 | #923 | TEST QUALITY ISSUE | Large eye-test block; no production-path defect identified. |
| `cpp/complex-condition` | Note | 1 | #995 | MAINTAINABILITY | CLI argument validation combines several explicit command/argument predicates; readability issue only. |
| `cpp/constant-comparison` | Warning | 3 | #28, #30, #911 | Mixed: INTENTIONAL / FIXED / FALSE POSITIVE | Individually adjudicated in Section 4. |
| `cpp/declaration-hides-variable` | Note | 1 | #997 | FIXED | Renamed the inner TDR slope pointer from `values` to `slopeValues`; no behavior change. |
| `cpp/empty-block` | Note | 1 | #248 | FIXED | Recognized no-op Touchstone `S` token; explanatory comment added. |
| `cpp/equality-on-floats` | Note | 28 | #1–#7, #9–#16, #21–#22, #24–#27, #687–#689, #980, #1041–#1042, #1048 | INTENTIONAL | Exact source-frequency-node identity, exact Zref/grid identity, no-progress loop termination, exact sentinel checks and exact regression expectations. No blanket epsilon conversion. #1048 is detailed in Section 4. |
| `cpp/include-non-header` | Note | 19 | #32–#50 | INTENTIONAL | The `.cpp` files are source partitions included by `src/core.cpp` and `src/window.cpp`. CMake marks these partitions `HEADER_FILE_ONLY`, so they are not also compiled as independent translation units. |
| `cpp/large-parameter` | Note | 5 | #650–#653, #937 | INTENTIONAL | `ComPackageCircuit` parameters are passed by value to support move into the input package; the 408-byte Touchstone Header is copied so its checksum field can be normalized without mutating the caller. |
| `cpp/local-variable-hides-global-variable` | Note | 296 | #302–#306, #309–#323, #331–#333, #335–#357, #366–#368, #373–#374, #377–#429, #433–#441, #443–#444, #447–#480, #482, #484–#502, #519–#526, #528–#543, #546–#555, #557–#559, #562–#566, #568–#571, #710, #729, #732–#736, #738–#739, #746, #749–#750, #757–#758, #783, #785–#787, #790, #912, #915, #920, #925, #927–#929, #933, #938–#943, #945–#952, #972–#979, #981–#983, #994, #996, #998–#1002, #1011–#1012, #1021–#1040 | MAINTAINABILITY | Naming/shadowing readability findings. Grouped review found no associated control-flow, bounds, lifetime or numerical defect. No mass renaming. |
| `cpp/loop-variable-changed` | Note | 1 | #77 | INTENTIONAL | Percent-escape parser advances the index over the two hexadecimal digits; this is required parsing behavior. |
| `cpp/missing-return` | Error | 1 | #31 | FALSE POSITIVE | Explicit return and direct regression coverage; see Section 4. |
| `cpp/poorly-documented-function` | Warning | 7 | #79–#80, #83, #86–#87, #748, #770 | MAINTAINABILITY | Documentation-density findings on long functions; no independent correctness defect identified. |
| `cpp/resource-not-released-in-destructor` | Warning | 13 | #62–#64, #67, #69, #71–#73, #75–#76, #791–#792, #1052 | Mixed: FALSE POSITIVE / FIXED | Parent/layout-owned Qt widgets are covered by QPointer destruction qualification; #1052 receives explicit parent in this PR. |
| `cpp/short-global-name` | Note | 196 | #98–#99, #102–#111, #114–#116, #118–#119, #123–#126, #129–#153, #156, #159–#162, #164–#169, #172–#180, #183–#189, #191–#202, #204, #211–#247, #708–#709, #753–#754, #756, #788, #794–#796, #798–#801, #843–#860, #872, #904–#910, #913–#914, #918, #930–#932, #935–#936, #953–#954, #956–#971, #1013–#1020 | MAINTAINABILITY | Short local/parameter names are a readability concern, not a functional defect. No mass renaming. |
| `cpp/trivial-switch` | Note | 1 | #78 | FALSE POSITIVE | The termination metric switch covers the defined enum cases; fallback return is defensive. |
| `cpp/unused-static-variable` | Note | 15 | #249, #251, #254–#255, #272–#273, #277–#278, #292, #300, #747, #797, #861, #934, #1058 | FALSE POSITIVE | All 15 symbols are referenced. #292 is called from `src/window_plot_controller.cpp` through the unity-compiled `src/window.cpp` translation unit; the buildless per-file extractor misses that cross-partition use. Other examples include `cacheOpenMutex`, `uniquePnDifference`, `parsePortComment`, `fft`, `fontRule`, and `liveStatus`. |
| `py/empty-except` | Note | 3 | #1005, #1008–#1009 | FIXED | Normal bounded polling timeout now continues; optional diagnostic failures are logged while the original test failure is preserved. |
| `py/import-and-import-from` | Note | 4 | #655–#656, #1004, #1044 | MAINTAINABILITY | Mixed ctypes import style; no runtime failure or test integrity defect identified. |
| `py/mixed-returns` | Note | 1 | #984 | INTENTIONAL | Explicit None versus waveform return is the reference harness's optional-result contract; the SHA-256-pinned file remains unchanged. |
| `py/polluting-import` | Note | 1 | #987 | TEST QUALITY ISSUE | Star import is confined to the reference test harness; no application runtime path. |
| `py/print-during-import` | Note | 2 | #985–#986 | TEST QUALITY ISSUE | Reference harness emits results at module import because the companion audit script reuses its test definitions; no product runtime path. |
| `py/unused-global-variable` | Note | 3 | #668–#669, #989 | MAINTAINABILITY | Unused test/diagnostic globals; no product behavior impact. |
| `py/unused-import` | Note | 17 | #657–#662, #664–#666, #926, #955, #988, #990, #1003, #1006–#1007, #1010 | MAINTAINABILITY | Unused imports in test, validation and audit scripts; no runtime correctness defect. |
| `py/unused-local-variable` | Note | 1 | #670 | MAINTAINABILITY | Unused local in a reference preflight script; no product behavior impact. |

## 6. Source changes in this PR

- `src/window_ui.cpp`: explicitly parent `terminationSummary` to `tdrSegment`; retain the cross-partition `tdrViewIdentity` helper; no manual delete.
- `src/touchstone.cpp`: remove unsigned `p >= 0) comparison; document the intentional no-op `S` option branch.
- `src/tdr.cpp`: rename the inner shadowing variable `values` to `slopeValues`.
- `tests/audit022/benchmark_native_navigation.py`: document normal polling timeout and continue.
- `tests/audit022/qt_685_native_build.py`: log optional fallback-capture errors without masking the original CTest failure.
- `.github/workflows/codeql-cpp.yml`: print all SARIF rule counts (not only the top 15) and decode C++ extraction diagnostics. Analysis queries and language scope are unchanged.

## 7. Historical pre-merge gate (superseded by Section 8)

This report is an evidence-backed inventory and disposition register. Final completion is conditional on the PR run:

1. The C++ extraction diagnostics identify and explain the five-file coverage difference (192/197 in the prior run).
2. C/C++, Python and Actions CodeQL reanalysis succeeds.
3. The expected alert transitions occur for #30, #1052, #248, #997, #1005, #1008 and #1009; #984 remains open as an intentional reference-fixture return contract. Unrelated alerts do not regress.
4. Existing parser, TDR, GUI/workspace and audit test suites pass.
5. The three-platform CI passes.
6. The PR is merged to main and the post-merge Code Scanning inventory is checked again.

No alert is dismissed, no blanket suppression is introduced, no query scope is reduced, and no existing release/tag is modified.

## 8. Subsequent evidence (032_12; historical sections above retained)

See [032_12 Residual CodeQL Alert Review & Audit Evidence Reconciliation](032_12_Residual_CodeQL_Audit.md) for the later immutable baseline, live inventory, 33 individual test-path dispositions, build-based 197/197 scanner coverage and 147/147 tracked C/C++ source extraction, and corrected #667 implementation/merge provenance. The earlier 192/197 and 621-open figures remain historical snapshots; the earlier #667 instance SHA is not its source-fix commit. The follow-up also records #1059, #1071, #28, 032_08 and 032_09 dispositions. No historical evidence is silently overwritten.

### Final reconciliation (032_12; 2026-12-15 KST)

The original inventory and verdict grouping above are historical, not current Alert state. The previous pending reanalysis/merge gates are superseded by the verified postmerge receipt in [032_12 final post-merge verification](032_12_Residual_CodeQL_Audit.md#final-post-merge-verification-2026-12-15-kst).

- Analyzed main `ad56771e31b447ed8a73e16f5f0672401142b0e2`; PR #164 merged; [main CI 49412943278](https://github.com/july-rust/SParamView-Public/actions/runs/49412943278) and [CodeQL Advanced 49412943261](https://github.com/july-rust/SParamView-Public/actions/runs/49412943261) successful.
- Current verified inventory at that SHA: total 911, Open 142 (Error 0, Warning 35, Note 107; security High 10), Fixed 769, Dismissed 0. [Inventory run 49413019785](https://github.com/july-rust/SParamView-Public/actions/runs/49413019785). 24 fixed versus 032_12 start, no new/missing IDs; full 142-ID register in linked report.
- Manual Release CodeQL C/C++ 197/197 scanned, 147/147 tracked source paths extracted, zero extraction warnings/failures. Old buildless 192/197 file identities remain unknown; coverage issue remedied by PR #158, not by guessing historic missing files.
- All seven expected transitions (#30, #1052, #248, #997, #1005, #1008, #1009) are Fixed, #984 Open intentional; #667 and #1059 corrected provenance above. #1071 remains intentional within 032_07 local boundary, #28 intentional cap. 032_08 zero-byte RSS rejection and 032_09 tempfile-backed output/deadlock prevention are retained; original regressions and main CI passed.
- No release/tag/version change or alert dismissal. See [final PR receipt](https://github.com/july-rust/SParamView-Public/pull/164#issuecomment-7717947516) for cleanup and limitations.

**032_04 subsequent evidence reconciled; 032_12 verified scope PASS.**
