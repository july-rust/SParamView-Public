# 024_10 — Common User Guide & Application Workflow Documentation Accuracy Qualification

Status: source/document review completed; final exact-head CI and offline scanner pending. Release remains blocked. Baseline 0882221a0567cb235ea80351547ea85d3a263cd2. Existing draft PR #142 and tracking issue #143. Main and official v1.4.4 untouched.

## Source-backed matrix

Source ranges below refer to the exact baseline above (production blobs are not changed in this task). PASS here denotes scoped source/prose agreement, not a fresh native runtime result.

| ID | Guide sections | Source evidence | Disposition |
|---|---|---|---|
| GUIDE-DOC-01 | 3, 24.1, 24.9 | src/window_ui.cpp:559–566, 792–805; src/window_mapping.cpp:291–306; src/window_analysis.cpp:1–126 | PASS — checked visible channels, matching across revisions, identical request reuse and fail-closed new request clarified |
| GUIDE-DOC-02 | 4 | src/window_ui.cpp:294–326, 475–555, 578–598, 690–768, 811–860; src/window_plot_controller.cpp:1–96 | PASS — real shortcuts and historical screenshot; Select All only visible, Clear Selection all; active revision and 64-trace display cap |
| GUIDE-DOC-03 | 5, 24.1 | src/touchstone.cpp:453–477, 533–572, 650–810; src/window_mapping.cpp:192–257 | PASS — chooser vs parser, implicit 1.x/explicit 2.x, S only, valid header, sequential mapping, single review-later vs batch skip and cancellation |
| GUIDE-DOC-04 | 6, 24.1 | src/mapping.cpp:1–38, 149–149, 380–380; src/window_mapping.cpp:36–137, 536–551, 580–580, 718–734, 788–788 | PASS — unique names/IDs, exclusive ports, compatible positive reference, TX/RX naming evidence, confirmed mapping invalidation; existing projection equation unchanged |
| GUIDE-DOC-05 | 11 | src/navigation.cpp:75–140, 165–236; src/window_ui.cpp:690–738, 811–880; src/window_plot_controller.cpp:59–96 | PASS — focus, numeric/categorical axes, view vs analysis, double-click marker requests run, TDR zoom |
| GUIDE-DOC-06 | 13 | src/mapping.cpp:636–665; src/window_export.cpp:111–228; src/analysis.cpp:470–521; src/window_plot_controller.cpp:1–96 | PASS — active baseline, match order, common band/reference, delta signs, Both uses forward, comparison enumerates baseline aggressors; TDR overlay promise removed |
| GUIDE-DOC-07 | 16 | include/si/core.hpp:95–122; src/window_ui.cpp:330–342, 548–555, 605–665; src/window_mapping.cpp:351–405; src/window_project.cpp:40–59 | PASS — all five checks disabled, RL/IL/NEXT/FEXT defaults, ±10% (not negative tolerance), core vs GUI 3 ns, Auto fields, rerun and last settings |
| GUIDE-DOC-08 | 17 | src/window_ui.cpp:343–451, 947–947; src/gui/analysis/analysis_windows.cpp:29–36, 2753–2769; src/ui_language.hpp:34–61, 1375–1417; src/window_project.cpp:3–65; src/window_export.cpp:255–285 | PASS — File New/Exit and transition semantics, Analysis release features, Language choices/preferences; COM deferred, PHY Profile not current; EN/KO guides only |
| GUIDE-DOC-09 | 18, 24.9 | src/window_analysis.cpp:1–126; src/window_mapping.cpp:351–390; src/window_ui.cpp:439–449; src/window_project.cpp:3–65; src/window_export.cpp:255–285 | PASS — mapping and selection, fresh failure, source/cache recovery, existing engineering-reference warning preserved |
| GUIDE-DOC-10 | both guides | tests/audit022/check_docs.py; paired prose review and exact original display equation/ordered links comparison | SOURCE PASS / FINAL OFFLINE SCANNER AND CI PENDING |

## Change and scope evidence

15 paired replacements. Only the two user guides and this report are authorized. All 12 display equations per guide and their ordered link/image targets remain identical to the baseline; text outside approved sections is unchanged. The original formulas in 24.1 and the checklist in 24.9 are preserved. Historical screenshot labels are preserved. No new screenshots, source, tests, workflows, fixtures, version or release changes. No local native runtime or Excel execution claimed.

One source discrepancy worth tracking: the TDR Compare error suggests plot overlays (src/window_export.cpp:124–127), but the main plot explicitly filters all traces by active Revision (src/window_plot_controller.cpp:7, 68, 75). Documentation now avoids claiming simultaneous multi-revision TDR overlays; a future scoped UI wording/feature decision may be needed, no new implementation authorized here. No new numerical defect demonstrated. Comparison's manual aggressor and Both behavior is described as implemented, not newly changed.

## Existing evidence and final gate

Prior 024_09 [closure](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7426373999): 5/5 workflows, 23/23 required jobs, publisher skipped; core/sanitizer 78/78 each, offline scanner 131 Markdown, 907 links, 11 images, 12 paired equations. Prior evidence is not fresh execution. Relevant existing tests include tests/header_ui_tests.cpp, tests/navigation_tests.cpp, tests/mapping_tests.cpp, tests/v130_touchstone_tests.cpp, tests/workspace_tests.cpp, src/window_validation.cpp, and tests/check_localization_catalog.py; this review does not independently assert each test's runtime result. Final exact-head five workflow/job listings and offline scanner output required before scope COMPLETE.

DOC-01 and DOC-02 overall remain partial. All private physical 76 IDs, native screenshot, Excel, remaining semantic/native/legal/package and final release gates retained. No main merge, release, tag, asset overwrite or publication.
