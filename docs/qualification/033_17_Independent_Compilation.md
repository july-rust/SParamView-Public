# 033_17 — Independent core and MainWindow compilation

[Baseline main scan](https://github.com/july-rust/SParamView-Public/actions/runs/50548432329/job/155971955742)
reported 19 cpp/include-non-header findings. The
[processed alert check](https://github.com/july-rust/SParamView-Public/actions/runs/50548432329/job/155977637017)
also reported 19 open alerts. Historical IDs follow the [033_04 inventory](033_04_CPP_CodeQL_Review.md).
These were intentional textual partitions. Their implicit dependencies made compile order
significant and forced unrelated sources to rebuild together.

| ID | Include at d13ee6fa | Independent source | Target |
|---|---|---|---|
| #41 | core.cpp L41 | core_common.cpp | si_core |
| #40 | core.cpp L95 | touchstone.cpp | si_core |
| #39 | core.cpp L96 | cache.cpp | si_core |
| #38 | core.cpp L97 | mapping.cpp | si_core |
| #37 | core.cpp L98 | termination.cpp | si_core |
| #36 | core.cpp L99 | trace.cpp | si_core |
| #35 | core.cpp L100 | tdr.cpp | si_core |
| #34 | core.cpp L101 | analysis.cpp | si_core |
| #33 | core.cpp L102 | jobs.cpp | si_core |
| #32 | core.cpp L212 | export.cpp | si_core |
| #50 | window.cpp L12 | window_ui.cpp | si_window |
| #49 | window.cpp L13 | window_workspace.cpp | si_window |
| #48 | window.cpp L14 | window_mapping.cpp | si_window |
| #47 | window.cpp L15 | window_analysis.cpp | si_window |
| #46 | window.cpp L16 | window_results.cpp | si_window |
| #45 | window.cpp L17 | window_plot_controller.cpp | si_window |
| #44 | window.cpp L18 | window_project.cpp | si_window |
| #43 | window.cpp L19 | window_export.cpp | si_window |
| #42 | window.cpp L20 | window_validation.cpp | si_window |

Private headers share cache layout, source identity, staged output and helper
declarations. The 512-byte layout assertion remains in cache_format.hpp.
The public include tree is unchanged. The app, failure probe and five GUI
tests reuse the same MainWindow objects. Only main.cpp consumes the probe
macro. The short-write macro remains isolated to qualification builds and
CodeQL compiles mapping.cpp directly for that path.

CMake emits core-sources.txt from si_core for the mutation, TSan and clang-tidy
replays. The qmake source list also includes all 19 files. No CodeQL exclusions
or query changes. CTest independent_translation_units checks direct implementation
includes even inside inactive branches. The old window.cpp failed this check.
Local GCC C++20 passed the existing 45 GUI-off tests and the new guard.
Qt 6.8.2 compiled all ten MainWindow units. No build time claim is inferred.
