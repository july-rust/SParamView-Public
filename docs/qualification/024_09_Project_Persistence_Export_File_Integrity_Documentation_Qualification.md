# 024_09 — Project Persistence, Export & File Integrity Documentation Accuracy Qualification

Baseline: `9f0b3bea741a2425971d67e47bd844207123ed36`, PR #142, issue #143. Documentation-only scope: EN/KO chapters 14, 15 and 25 (not margin equations). Candidate stage: source and prior actual evidence reviewed; final exact-head CI pending. No new runtime execution locally, no release certification.

## Source-to-document review

All source paths/ranges below refer to the baseline commit. PASS means scoped documentation accuracy, not universal runtime or filesystem certification.

| ID | Exact source / range | Finding and correction | Source review |
|---|---|---|---|
| PERSIST-DOC-01 | src/window_project.cpp 67–133 | Schema 1 JSON records metadata, not samples/results/cache. Clarify saved content and original dependency. | PASS |
| PERSIST-DOC-02 | src/window_project.cpp 138–287 | Stage before activation; cancelled relocation, failed import; changed hash or invalid mapping discards mapping and re-detects, legacy missing hash cannot prove historical identity. Unsaved Save may update prior project. | PASS |
| PERSIST-DOC-03 | src/project_json.hpp 12–37; src/window_project.cpp 123–128, 314–343; tests/v124_gui_tests.cpp 22–132 | 16 MiB read/write budget, bounded read, valid object/format required, reject before destination open; previous bytes, absent destination and settings verified in bounded_json. | PASS |
| PERSIST-DOC-04 | src/cache.cpp 119–232, 241–307; src/cache_session.hpp 15–17, 100–155; src/window_project.cpp 1–64; src/window_workspace.cpp 190–208; docs/Temporary_Cache_Cleanup.md | Full-source SHA-256, cache v8 validation and private ownership; delayed cleanup and caller-managed CLI cache; store retained files outside session. | PASS |
| PERSIST-DOC-05 | src/window_export.cpp 78–109; src/export.cpp 1–49 | Exact frequency/TDR/CLI trace headers, units, last completed settings and direction/termination; not display decimation. | PASS |
| PERSIST-DOC-06 | src/export.cpp 1–34; src/touchstone.cpp 92–153 | Unique same-filesystem staging; no fixed sibling .tmp, commit after write/check. APP-01 replay below. | PASS |
| PERSIST-DOC-07 | src/mapping.cpp 479–633; src/touchstone.cpp 92–153 | v3 text prefix/escape, one-based ports, legacy v1/v2 support, no direct truncate; APP-02 replay below. | PASS |
| PERSIST-DOC-08 | src/cli.cpp 105–152; src/core_common.cpp 11–52 | Separate .csv, path/equivalent-file protection, symlink rejection and Windows case comparison; no absolute concurrent filesystem guarantee. CLI-01 replay below. | PASS |
| PERSIST-DOC-09 | src/window_export.cpp 1–76; src/report.cpp 1–30, 226–442; src/gui/analysis/analysis_windows.cpp 1230–1265, 1684–1885 | XLSX options, last completed settings/current plot snapshot, separate advanced CSV/PNG. No claim of final interactive Excel/Calc verification. | PASS |
| PERSIST-DOC-10 | src/window_analysis.cpp 44–125; src/gui/analysis/analysis_windows.cpp 1524–1685; src/protected_save_file.hpp 7–36; src/cli.cpp 152 | Identical completed quick request may reuse; new failure clears results; N/A not PASS; file error distinct; protected save no direct-write fallback. | PASS |
| PERSIST-DOC-11 | src/window_ui.cpp 312–375, 434–435; paired guide edits | Nine paired replacements preserve technical meaning and menu labels. Existing display equations and ordered Markdown link/image targets unchanged. | PASS |
| PERSIST-DOC-12 | Paired guide text comparison, existing CI scanner tests/audit022/check_docs.py | Outside chapters 14/15/25 byte-identical in fetched text; unchanged ordered link targets and display equations; exact final tree readback and full scanner/CI required. | SOURCE CHECK PASS / FINAL CI PENDING |

## Previously executed exact-baseline evidence

[File preservation actual log](https://github.com/july-rust/SParamView-Public/actions/runs/47303223935/job/144939692738): before/after audit and original fixture replay both successful, core 78/78. Baseline failures were reproduced on historical 019 source; candidate results below are from the current baseline, not a new local run.

| Defect / case | Candidate exit | SHA-256 before = after |
|---|---:|---|
| CLI-01 same pathname, hardlink, symlink | 1 each | b79881a51471a6cad36fd2789bab509c2a196174194d5f409840cee7ee883985 |
| CLI-01 separate output | 0 | same source SHA-256 |
| APP-01 sibling .tmp, eight concurrent saves | 0 each | 131213c66be61b6e0a66d647a84bc9c86ef403f65f4fa2868564748c2ac736b9 |
| APP-01 cancellation | 10 | 4ce5a85c59390f3bf6fbca117c1cf8ad1dccdc3747bc1d741d410792146f9889 |
| APP-02 28-byte short write and final rename failure | 10 each | a7a99554db08c3dbd92eb4a50620e41bf578f13a47da0314b28e2d37fa495309 |

Normal CLI, Raw, Mapping and Mapping overwrite controls were byte-identical between original baseline and fixed candidate; original 019 fixture final replacement failure preserved d4a8db9f91c593b0c2df97fb1a600749dc773bfd0620fc5464e5ea8ce044fd31. Native ARM64 packaged actual Windows sharing-failure and test-only short-write controls also preserved SHA-256 ([job](https://github.com/july-rust/SParamView-Public/actions/runs/47303223964/job/144970455380)). Symlink permissions and failure injection scope do not establish every filesystem scenario.

APP-05 actual bounded_json CTest on exact baseline: [Windows x64](https://github.com/july-rust/SParamView-Public/actions/runs/47303223964/job/144943644148) 1.44 s, 98/98 suite; [Windows ARM64](https://github.com/july-rust/SParamView-Public/actions/runs/47303223964/job/144943644211) 1.15 s, 98/98 suite; [macOS arm64](https://github.com/july-rust/SParamView-Public/actions/runs/47303223964/job/144943644165) 1.58 s, 93/93 suite. Actual selected-path operations tested, not native chooser interaction. [Core job](https://github.com/july-rust/SParamView-Public/actions/runs/47303223964/job/144939816462) normal and sanitizer 78/78, offline doc integrity step succeeded on baseline only.

## Scope and limitations

Only EN/KO guide and this report may change. Prior source blobs and test/workflow files must remain unchanged. Final exact-head five-workflow/job and doc scanner readback must be recorded on PR #142 and issue #143; pending results are not PASS. No new production defect established in this scoped review. DOC-01 remains PARTIAL overall, DOC-02 unchanged; private 76 physical rows, other native/semantic/spreadsheet/legal/package and exact-release gates remain open. No new screenshot, local runtime test, final release receipt, main merge, version bump, tag or publication.
