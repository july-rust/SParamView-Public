# 022 — Cppcheck diagnostic adjudication (scoped)

Source audit #1: [actual artifact](https://github.com/july-rust/SParamView-Public/actions/runs/46407797319/artifacts/15373976328), candidate `70a4bbd224f0e84ddaf9e1454b7f897828f75337`. Downloaded artifact SHA-256 `daa5a8b235f97066f760a0ea516062ee4b0a5dd8a6f78c1b3eb8306827416117`; inner source.zip SHA-256 `28bac3c81a9bf070a41f8ace873a22a11e9eb40506be0360b163af632ebe1ae3`. All 142 tracked C++ inputs scanned, 18 diagnostics. Source locations below directly inspected in the extracted archive. No diagnostic is suppressed and no original oracle is modified.

| # | Diagnostic / location | Adjudication and rationale |
|---:|---|---|
| 1 | useInitializationList, cache.cpp:12 | Performance style advisory, not handle leak: primitive descriptor/HANDLE assigned once from OS open; failure checked immediately; destructor owns successful handle. |
| 2 | passedByValue, com_120f8.cpp:19 | Small discrete-range value read only. Research COM not a production release feature; no demonstrated regression. |
| 3 | passedByValue, core_common.cpp:62 | trim copies string before producing substring. Potential copy overhead; no numerical or safety defect demonstrated. |
| 4 | duplicateAssignExpression, trace.cpp:4 | Intentional initial source/destination same side for reflection; IL and FEXT invert destination; NEXT retains source side. Original asymmetric directional oracle passes. |
| 5 | duplicateAssignExpression, tdr.cpp:180 | Independent fine/coarse quadrature sums begin with identical DC/2; different quadrature nodes subsequently accumulated. Intentional. |
| 6 | CastIntegerToAddressAtReturn, analysis_windows.hpp:210 | False positive: windows_ is std::array<QPointer<AnalysisWindow>,...>; QPointer converts to AnalysisWindow*, not an integer. |
| 7 | passedByValue, ui_language.hpp:1374 | Menu binding vector is intentionally captured by value in the stored lambda; startup-only copy advisory, not dangling-reference defect. |
| 8 | passedByValue, report.cpp:623, name | QString implicitly shared value read only, small copy advisory; no XLSX correctness defect. |
| 9 | passedByValue, report.cpp:623, type | Same rationale; original independently parsed XLSX results pass. |
| 10 | passedByValue, window_ui.cpp:233 | ext is a QString value; path is deliberately mutable. ext copy advisory, not source-path safety defect. |
| 11 | passedByValue, window_analysis.cpp:11 | Job base intentionally copied into separate forward/reverse jobs; avoid assuming a reference lifetime; copy advisory only. |
| 12 | passedByValue, window_plot_controller.cpp:38 | QString family is read-only, implicitly shared; optional copy refinement, no numerical defect. |
| 13 | constStatement, tests/audit022/eye/probe.cpp:43 | False positive from Qt-aware analyzer treating the ordinary Qt-free helper named emit as the Qt keyword. Helper writes actual TX/RX/impulse values. Original byte-identical oracle and 140 assertions pass. |
| 14 | constStatement, tests/audit022/eye/probe.cpp:44 | Same false positive for pulse and phase output; do not alter original independent oracle. |
| 15 | passedByValue, tests/channel_analysis/com_joint_tail_tests.cpp:72 | Test-only vector copy, deferred COM research scope. |
| 16 | iterateByValue, tests/polarity_tests.cpp:17 | Small test Case containing pointer fields and bool; copy advisory, no production impact. |
| 17 | passedByValue, tests/ui_capture.cpp:10, project | Capture-only QString value, implicitly shared. |
| 18 | passedByValue, tests/ui_capture.cpp:10, out | Same capture-only advisory. |

13 performance advisories, two intentional duplicate initializations, three analyzer false positives (one QPointer conversion and two Qt-keyword collisions). No confirmed new safety/numerical defect from these 18 observations. This is **not** a global proof of safety or semantic review of all source lines; further source audit remains mandatory. Original 019 cppcheck version/configuration differed; do not compare 18 vs 95 as proof that all old diagnostics disappeared.

Original documentation scanner replayed locally from the pinned 019 evidence ZIP against this same source archive: 105 Markdown files, 806 links, zero missing relative paths, 11/11 image hash+dimension matches, 0 forbidden macros. 12 display equations in each guide after ICN presentation update; prose/equation equivalence, new exact screenshots, external links and legal/source delivery still require final review.

Exact Qt 6.8.2 [artifact](https://github.com/july-rust/SParamView-Public/actions/runs/46407797319/artifacts/15374095951): Workspace.json passed, 984x688 three languages, divider adjustable. New Eye export image 1200x1476 and physical-delay NOT_QUALIFIED metadata directly opened; three graphs and footer readable. Advanced GUI job failed later at normal paint assertion. Existing test implicitly relied on live grab painting below viewport; new test explicitly scrolls each panel into view and requires real paint, retains independent export and unchanged axes/status/scroll checks. Final rerun required.
