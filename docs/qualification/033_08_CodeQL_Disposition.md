# 033_08 | CodeQL disposition for v1.4.8 main

19 December 2026 KST · [Reviewed commit](https://github.com/july-rust/SParamView-Public/commit/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b)

The four GitHub code scanning pages showed 77 unique open IDs, all on main.
The [processed analyses](https://github.com/july-rust/SParamView-Public/actions/runs/50288255606/job/155256899592)
reported C/C++ 77 (2435180898), Python 0 and Actions 0 with CodeQL 2.27.7.
All eight [SARIF rule counts](https://github.com/july-rust/SParamView-Public/actions/runs/50288255606/job/155256897406)
match the ledger below. There were 17 warnings for documentation and 60 notes.
The 32 files contain 55 product findings and 22 test findings.

**Decision.** Keep 50 intentional checks and structural choices. Track 27 low-risk
maintenance items, including all 17 documentation warnings. No additional
functional defect was established in this set. All 77 remain visible. Reassess
changed code, new IDs and severity changes even when totals are stable.

## Identity check

Of the 102 IDs in [033_04](033_04_CPP_CodeQL_Review.md), 25 belong to the
[archived COM scope](https://github.com/july-rust/SParamView-Public/pull/175). Of the other 77, 76 still appear.
[980](https://github.com/july-rust/SParamView-Public/security/code-scanning/980) left the open set and
[1131](https://github.com/july-rust/SParamView-Public/security/code-scanning/1131) entered it.
[PR 176](https://github.com/july-rust/SParamView-Public/pull/176) changed the early return on
`i == 0 || *it == x` into interpolation only on `i != 0 && *it != x`.
The stored sample now passes the common finite check. The exact comparison
remains necessary to preserve signed zero. See [033_06](033_06_Residual_CodeQL.md).

## Focused checks

Linux GCC 14.2, C++20, -O2. A temporary harness used the reviewed source
bodies for interpolate and decodeCsvTextV3 and the CLI validArgs expression.
All checks passed. This exercise covered the predicate only for CLI.

- At frequencies 0, 1, 2 use real components DBL_MAX, -0.0, -DBL_MAX.
  Query the immediate double below 1, exactly 1 and the immediate double above.
  Results were positive, negative zero and negative respectively. Reject a real
  NaN or imaginary infinity at each knot. Opposite complex extremes gave zero at midpoint.
- Decode each of 256 byte values followed by %41 and a literal z. Reject missing prefix,
  truncated escapes and an invalid digit in either position.
- Check argc 0 through 12 for inspect and benchmark (3 or 4), trace (6 or 7),
  channel (9 or 10) and an unknown command (none).

## Decisions by alert number

- **Exact sample or endpoint** (7, 9, 10, 18, 1041, 1042, 1048, 1115, 1131). Keep the exact boundary. A tolerance can snap an adjacent request to another sample or reuse phase delay for an off-grid cap.
- **Zero span** (21, 22). Keep the zero-width branch before bucket division. Small finite spans remain meaningful.
- **View identity** (17, 23, 1112, 1113, 1114, 1116). Keep paired NaN handling for state comparisons and exact cache keys for scale, shift and pixel ratio.
- **Integer fields** (1117, 1118, 1119, 1120). Keep exact round-trip checks for integer JSON fields. Fractional values must fail.
- **Test invariants** (24, 25, 26, 27, 1121, 1122, 1123, 1124, 1126). Keep discrete sample selection, reference impedance, zoom, limits and serialization checks.
- **Source partitions** (50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32). Keep single ownership in core.cpp and window.cpp. Both CMake partition sets use HEADER_FILE_ONLY.
- **Escape decoder** (77). Keep the two-digit advance. The loop supplies the third step after length and hex validation.
- **Function documentation** (1111, 1110, 1109, 1108, 1107, 1103, 1100, 770, 748, 721, 92, 90, 88, 87, 86, 85, 83). Track as maintenance. Document preconditions and failure paths when editing each function. Cover setup and expected errors in test drivers.
- **Shadowing** (649, 1096, 1097, 1098, 1099). Track for local renaming. The inner ICN list entry and test results have separate scopes.
- **Test structure** (923, 1095, 1125). Track fixture extraction while preserving ordering and assertions.
- **CLI dispatch** (995). Retain the per-command argument bounds. Update the arity matrix with any command change.
- **Job copy** (654). Each direction needs its own mutable job. Profile before changing how the base is passed. No timing gain established.

## Source ledger

Locations are pinned to the reviewed commit. The first seven groups above are
intentional. The last five are maintenance items. No alert state or scan setting changed.

|ID|C++ rule|Level|Source|
|---:|---|---|---|
|[654](https://github.com/july-rust/SParamView-Public/security/code-scanning/654)|large-parameter|note|[src/window_analysis.cpp:11](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_analysis.cpp#L11)|
|[1111](https://github.com/july-rust/SParamView-Public/security/code-scanning/1111)|poorly-documented-function|warning|[tests/qt_tests.cpp:15](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/qt_tests.cpp#L15)|
|[1110](https://github.com/july-rust/SParamView-Public/security/code-scanning/1110)|poorly-documented-function|warning|[tests/v133_parser_tests.cpp:30](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/v133_parser_tests.cpp#L30)|
|[1109](https://github.com/july-rust/SParamView-Public/security/code-scanning/1109)|poorly-documented-function|warning|[tests/v116_regression_tests.cpp:27](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/v116_regression_tests.cpp#L27)|
|[1108](https://github.com/july-rust/SParamView-Public/security/code-scanning/1108)|poorly-documented-function|warning|[tests/mapping_tests.cpp:13](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/mapping_tests.cpp#L13)|
|[1107](https://github.com/july-rust/SParamView-Public/security/code-scanning/1107)|poorly-documented-function|warning|[tests/core_tests.cpp:19](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/core_tests.cpp#L19)|
|[1103](https://github.com/july-rust/SParamView-Public/security/code-scanning/1103)|poorly-documented-function|warning|[src/plot.cpp:326](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/plot.cpp#L326)|
|[1100](https://github.com/july-rust/SParamView-Public/security/code-scanning/1100)|poorly-documented-function|warning|[src/cli.cpp:64](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/cli.cpp#L64)|
|[770](https://github.com/july-rust/SParamView-Public/security/code-scanning/770)|poorly-documented-function|warning|[src/ui_language.hpp:69](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/ui_language.hpp#L69)|
|[748](https://github.com/july-rust/SParamView-Public/security/code-scanning/748)|poorly-documented-function|warning|[tests/workspace_tests.cpp:1457](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/workspace_tests.cpp#L1457)|
|[721](https://github.com/july-rust/SParamView-Public/security/code-scanning/721)|poorly-documented-function|warning|[src/gui/analysis/analysis_windows.cpp:2207](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L2207)|
|[92](https://github.com/july-rust/SParamView-Public/security/code-scanning/92)|poorly-documented-function|warning|[src/window_mapping.cpp:36](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_mapping.cpp#L36)|
|[90](https://github.com/july-rust/SParamView-Public/security/code-scanning/90)|poorly-documented-function|warning|[src/window_validation.cpp:57](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_validation.cpp#L57)|
|[88](https://github.com/july-rust/SParamView-Public/security/code-scanning/88)|poorly-documented-function|warning|[src/window_export.cpp:111](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_export.cpp#L111)|
|[87](https://github.com/july-rust/SParamView-Public/security/code-scanning/87)|poorly-documented-function|warning|[src/report.cpp:219](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/report.cpp#L219)|
|[86](https://github.com/july-rust/SParamView-Public/security/code-scanning/86)|poorly-documented-function|warning|[src/touchstone.cpp:439](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/touchstone.cpp#L439)|
|[85](https://github.com/july-rust/SParamView-Public/security/code-scanning/85)|poorly-documented-function|warning|[src/gui/analysis/analysis_windows.cpp:1130](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L1130)|
|[83](https://github.com/july-rust/SParamView-Public/security/code-scanning/83)|poorly-documented-function|warning|[src/core.cpp:103](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L103)|
|[1131](https://github.com/july-rust/SParamView-Public/security/code-scanning/1131)|equality-on-floats|note|[src/trace.cpp:125](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/trace.cpp#L125)|
|[1126](https://github.com/july-rust/SParamView-Public/security/code-scanning/1126)|equality-on-floats|note|[tests/channel_analysis/channel_gui_tests.cpp:2177](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/channel_analysis/channel_gui_tests.cpp#L2177)|
|[1125](https://github.com/july-rust/SParamView-Public/security/code-scanning/1125)|complex-block|note|[tests/channel_analysis/channel_gui_tests.cpp:246](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/channel_analysis/channel_gui_tests.cpp#L246)|
|[1124](https://github.com/july-rust/SParamView-Public/security/code-scanning/1124)|equality-on-floats|note|[tests/workspace_tests.cpp:1656](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/workspace_tests.cpp#L1656)|
|[1123](https://github.com/july-rust/SParamView-Public/security/code-scanning/1123)|equality-on-floats|note|[tests/workspace_tests.cpp:1674](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/workspace_tests.cpp#L1674)|
|[1122](https://github.com/july-rust/SParamView-Public/security/code-scanning/1122)|equality-on-floats|note|[tests/navigation_tests.cpp:115](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L115)|
|[1121](https://github.com/july-rust/SParamView-Public/security/code-scanning/1121)|equality-on-floats|note|[tests/navigation_tests.cpp:115](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L115)|
|[1120](https://github.com/july-rust/SParamView-Public/security/code-scanning/1120)|equality-on-floats|note|[src/window_ui.cpp:72](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_ui.cpp#L72)|
|[1119](https://github.com/july-rust/SParamView-Public/security/code-scanning/1119)|equality-on-floats|note|[src/window_ui.cpp:181](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_ui.cpp#L181)|
|[1118](https://github.com/july-rust/SParamView-Public/security/code-scanning/1118)|equality-on-floats|note|[src/window_ui.cpp:149](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_ui.cpp#L149)|
|[1117](https://github.com/july-rust/SParamView-Public/security/code-scanning/1117)|equality-on-floats|note|[src/window_ui.cpp:143](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_ui.cpp#L143)|
|[1116](https://github.com/july-rust/SParamView-Public/security/code-scanning/1116)|equality-on-floats|note|[src/navigation.cpp:31](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/navigation.cpp#L31)|
|[1115](https://github.com/july-rust/SParamView-Public/security/code-scanning/1115)|equality-on-floats|note|[src/gui/analysis/analysis_windows.cpp:297](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L297)|
|[1114](https://github.com/july-rust/SParamView-Public/security/code-scanning/1114)|equality-on-floats|note|[src/gui/analysis/analysis_windows.cpp:790](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L790)|
|[1113](https://github.com/july-rust/SParamView-Public/security/code-scanning/1113)|equality-on-floats|note|[src/gui/analysis/analysis_windows.cpp:790](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L790)|
|[1112](https://github.com/july-rust/SParamView-Public/security/code-scanning/1112)|equality-on-floats|note|[src/gui/analysis/analysis_windows.cpp:789](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L789)|
|[1099](https://github.com/july-rust/SParamView-Public/security/code-scanning/1099)|declaration-hides-variable|note|[tests/navigation_tests.cpp:206](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L206)|
|[1098](https://github.com/july-rust/SParamView-Public/security/code-scanning/1098)|declaration-hides-variable|note|[tests/navigation_tests.cpp:203](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L203)|
|[1097](https://github.com/july-rust/SParamView-Public/security/code-scanning/1097)|declaration-hides-variable|note|[tests/navigation_tests.cpp:178](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L178)|
|[1096](https://github.com/july-rust/SParamView-Public/security/code-scanning/1096)|declaration-hides-variable|note|[tests/navigation_tests.cpp:161](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L161)|
|[1095](https://github.com/july-rust/SParamView-Public/security/code-scanning/1095)|complex-block|note|[tests/navigation_tests.cpp:84](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/navigation_tests.cpp#L84)|
|[1048](https://github.com/july-rust/SParamView-Public/security/code-scanning/1048)|equality-on-floats|note|[src/channel_analysis/eye.cpp:572](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/channel_analysis/eye.cpp#L572)|
|[1042](https://github.com/july-rust/SParamView-Public/security/code-scanning/1042)|equality-on-floats|note|[src/termination.cpp:51](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/termination.cpp#L51)|
|[1041](https://github.com/july-rust/SParamView-Public/security/code-scanning/1041)|equality-on-floats|note|[src/channel_analysis/icn.cpp:22](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/channel_analysis/icn.cpp#L22)|
|[995](https://github.com/july-rust/SParamView-Public/security/code-scanning/995)|complex-condition|note|[src/cli.cpp:77](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/cli.cpp#L77)|
|[923](https://github.com/july-rust/SParamView-Public/security/code-scanning/923)|complex-block|note|[tests/channel_analysis/eye_tests.cpp:144](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/channel_analysis/eye_tests.cpp#L144)|
|[649](https://github.com/july-rust/SParamView-Public/security/code-scanning/649)|declaration-hides-variable|note|[src/gui/analysis/analysis_windows.cpp:1769](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/gui/analysis/analysis_windows.cpp#L1769)|
|[77](https://github.com/july-rust/SParamView-Public/security/code-scanning/77)|loop-variable-changed|note|[src/mapping.cpp:511](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/mapping.cpp#L511)|
|[50](https://github.com/july-rust/SParamView-Public/security/code-scanning/50)|include-non-header|note|[src/window.cpp:11](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L11)|
|[49](https://github.com/july-rust/SParamView-Public/security/code-scanning/49)|include-non-header|note|[src/window.cpp:12](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L12)|
|[48](https://github.com/july-rust/SParamView-Public/security/code-scanning/48)|include-non-header|note|[src/window.cpp:13](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L13)|
|[47](https://github.com/july-rust/SParamView-Public/security/code-scanning/47)|include-non-header|note|[src/window.cpp:14](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L14)|
|[46](https://github.com/july-rust/SParamView-Public/security/code-scanning/46)|include-non-header|note|[src/window.cpp:15](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L15)|
|[45](https://github.com/july-rust/SParamView-Public/security/code-scanning/45)|include-non-header|note|[src/window.cpp:16](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L16)|
|[44](https://github.com/july-rust/SParamView-Public/security/code-scanning/44)|include-non-header|note|[src/window.cpp:17](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L17)|
|[43](https://github.com/july-rust/SParamView-Public/security/code-scanning/43)|include-non-header|note|[src/window.cpp:18](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L18)|
|[42](https://github.com/july-rust/SParamView-Public/security/code-scanning/42)|include-non-header|note|[src/window.cpp:19](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window.cpp#L19)|
|[41](https://github.com/july-rust/SParamView-Public/security/code-scanning/41)|include-non-header|note|[src/core.cpp:40](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L40)|
|[40](https://github.com/july-rust/SParamView-Public/security/code-scanning/40)|include-non-header|note|[src/core.cpp:94](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L94)|
|[39](https://github.com/july-rust/SParamView-Public/security/code-scanning/39)|include-non-header|note|[src/core.cpp:95](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L95)|
|[38](https://github.com/july-rust/SParamView-Public/security/code-scanning/38)|include-non-header|note|[src/core.cpp:96](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L96)|
|[37](https://github.com/july-rust/SParamView-Public/security/code-scanning/37)|include-non-header|note|[src/core.cpp:97](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L97)|
|[36](https://github.com/july-rust/SParamView-Public/security/code-scanning/36)|include-non-header|note|[src/core.cpp:98](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L98)|
|[35](https://github.com/july-rust/SParamView-Public/security/code-scanning/35)|include-non-header|note|[src/core.cpp:99](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L99)|
|[34](https://github.com/july-rust/SParamView-Public/security/code-scanning/34)|include-non-header|note|[src/core.cpp:100](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L100)|
|[33](https://github.com/july-rust/SParamView-Public/security/code-scanning/33)|include-non-header|note|[src/core.cpp:101](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L101)|
|[32](https://github.com/july-rust/SParamView-Public/security/code-scanning/32)|include-non-header|note|[src/core.cpp:205](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/core.cpp#L205)|
|[27](https://github.com/july-rust/SParamView-Public/security/code-scanning/27)|equality-on-floats|note|[tests/mapping_tests.cpp:105](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/mapping_tests.cpp#L105)|
|[26](https://github.com/july-rust/SParamView-Public/security/code-scanning/26)|equality-on-floats|note|[tests/hardening_tests.cpp:35](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/hardening_tests.cpp#L35)|
|[25](https://github.com/july-rust/SParamView-Public/security/code-scanning/25)|equality-on-floats|note|[tests/core_tests.cpp:352](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/core_tests.cpp#L352)|
|[24](https://github.com/july-rust/SParamView-Public/security/code-scanning/24)|equality-on-floats|note|[tests/core_tests.cpp:160](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/tests/core_tests.cpp#L160)|
|[23](https://github.com/july-rust/SParamView-Public/security/code-scanning/23)|equality-on-floats|note|[src/window_plot_controller.cpp:134](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/window_plot_controller.cpp#L134)|
|[22](https://github.com/july-rust/SParamView-Public/security/code-scanning/22)|equality-on-floats|note|[src/analysis.cpp:30](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/analysis.cpp#L30)|
|[21](https://github.com/july-rust/SParamView-Public/security/code-scanning/21)|equality-on-floats|note|[src/analysis.cpp:24](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/analysis.cpp#L24)|
|[18](https://github.com/july-rust/SParamView-Public/security/code-scanning/18)|equality-on-floats|note|[src/navigation.cpp:147](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/navigation.cpp#L147)|
|[17](https://github.com/july-rust/SParamView-Public/security/code-scanning/17)|equality-on-floats|note|[src/navigation.cpp:30](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/navigation.cpp#L30)|
|[10](https://github.com/july-rust/SParamView-Public/security/code-scanning/10)|equality-on-floats|note|[src/channel_analysis/icn.cpp:175](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/channel_analysis/icn.cpp#L175)|
|[9](https://github.com/july-rust/SParamView-Public/security/code-scanning/9)|equality-on-floats|note|[src/channel_analysis/icn.cpp:175](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/channel_analysis/icn.cpp#L175)|
|[7](https://github.com/july-rust/SParamView-Public/security/code-scanning/7)|equality-on-floats|note|[src/channel_analysis/common.cpp:171](https://github.com/july-rust/SParamView-Public/blob/58495d6c8ccd53813fe60eb1a4a0d8fdc40edb9b/src/channel_analysis/common.cpp#L171)|
