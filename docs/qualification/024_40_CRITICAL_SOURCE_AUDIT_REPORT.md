# 024_40 — Risk-Based Tier-1 Critical Source Semantic Audit & Tier-2 Applicability Closure

**Date:** 2026-12-08 KST  
**Result:** COMPLETE WITH EXPLICITLY DEFERRED ITEMS  
**Unresolved Critical / High findings:** 0

## 1. Frozen identity and repository safety

- Repository: `july-rust/SParamView-Public`
- Product candidate: `fbeee782ef691977376c2c953ff683f52f414111`
- PR #142: Draft / Open / Unmerged
- Main: `7c67adf4dd8e124ae27b109a91ba4338c111be7f` (unchanged)
- Evidence branch: `qualification/02440-tier1-source-audit`
- Evidence base: `ebe94ab7208770c6e11c20e6db35ec2031f33ba6`

The 024_39 inventory was compared against the exact candidate tree:

| Item | Result |
|---|---:|
| Candidate blob files | 537 |
| Inventory entries | 537 |
| Tier 1 / Tier 2 / Tier 3 | 99 / 279 / 159 |
| Unchanged inventory blobs | 535 |
| Expected changed blobs | 2 |
| Missing / added / removed paths | 0 / 0 / 0 |

The two changed files are exactly `src/cli.cpp` and `tests/check_cli_temp_cleanup.py`, both changed for the CLI temporary-cache confidentiality fix and its regression test. No numerical-analysis, parser, mapping, project, GUI, or release-publisher source was changed. The historical 024_39 inventory and gate records were not modified.

## 2. Tier 1 disposition — 99/99

All 99 Tier 1 entries have a recorded review disposition and candidate blob identity.

| Disposition | Files | Result |
|---|---:|---|
| Critical function / execution-path review | 84 | PASS |
| CLI security correction | 1 | PASS — fixed and regression-tested |
| Parser low-severity note | 1 | PASS — no behavior defect |
| COM-only build integration | 6 | DEFERRED — build-only, not release-facing |
| Private numerical wrapper support | 5 | PASS by accepted alternate evidence; wrapper NOT RUN |
| Legacy qmake manifest | 1 | Classified outside supported release build |
| Windows QA helper | 1 | QA-only, not product runtime |
| **Total** | **99** | **99/99 dispositioned** |

### Critical source paths reviewed

- Touchstone parser, source fingerprint, bounded matrix/tile allocation and cache integrity
- Port mapping, mixed-mode policy, CSV parsing and file identity
- RL / IL / NEXT / FEXT numerical paths, limit handling and verdict aggregation
- TDR FFT/IFFT, DC handling, frequency interpolation, termination and trace direction
- ILD / ICN / Eye calculation contracts, source snapshot and provenance checks
- GUI analysis-window feature gating, worker ownership, cancellation, generation checks and stale-result rejection
- Workspace, project load/save, Save As, export, temporary files, protected output paths and shutdown
- CLI argument parsing, cache lifetime and output safety
- Build graph, deployment scripts, CodeQL workflows and guarded publisher

The review focused on critical functions and their reachable call paths, not a claim that every line in every file received an independent formal proof. The exact per-file disposition and evidence are in `024_40_TIER1_COVERAGE_MATRIX.csv`.

### COM disposition

COM source is included in the CMake channel-analysis library and its tests are part of the build/test inventory. It is not a release feature:

- `AnalysisWindowManager::isReleaseFeature` exposes only ILD, ICN and Eye.
- COM is rejected by the release-window availability/open path.
- The CLI exposes inspect, benchmark, trace and channel commands; it has no COM command.
- No normative IEEE COM result is exposed or certified.

Six Tier 1 package/S-network/two-port files are therefore recorded as COM build-only/deferred, not silently marked as user-facing PASS. The 119 COM-related Tier 2 entries are likewise classified as deferred.

### Private numerical evidence

The five `tests/audit022/physical/*` support files were reviewed. The automatic wrapper remains **NOT RUN**. This is not converted to a fabricated wrapper PASS. 024_39 accepted the direct original-oracle replay as the alternate numerical method for this exact candidate: **76/76 PASS**. The 570/570 scoped historical numerical evidence is also retained. No numerical source changed in 024_40, and no private S36P file was re-requested.

## 3. Tier 2 applicability — 279/279

| Applicability | Files | Disposition |
|---|---:|---|
| COM source, workflow, research, test and fixture paths | 119 | DEFERRED COM |
| Runtime UI / navigation / theme / language / result presentation | 7 | REQUIRED; covered by GUI source and regression evidence |
| Documentation, examples and third-party license resources | 53 | SUPPORT / FINAL PACKAGE REVIEW |
| Other regression, fixture and qualification support | 100 | REQUIRED OR SUPPORTING EVIDENCE, as mapped per file |
| **Total** | **279** | **279/279 classified** |

Tier 2 was classified by actual product reachability and test purpose. No COM test or research tool is treated as proof of a released COM feature. Tier 3 remains classification and integrity scope only; all 159 paths remain present and match the candidate inventory.

## 4. High-severity finding and correction

### SEC-CLI-001 — RESOLVED

The default CLI cache directory was created with mode `0755` on POSIX under a potentially shared temporary directory. A live reproduction showed the cache file mode as `0644`. Other local accounts could therefore traverse the directory and read source-derived Touchstone cache data while the CLI process was active.

Correction in `src/cli.cpp`:

- POSIX now uses atomic `mkdir(path, 0700)`.
- No permissive create-then-chmod window is introduced.
- Windows retains its existing user temporary-directory ACL inheritance.
- `tests/check_cli_temp_cleanup.py` now observes a live benchmark cache and verifies group/other access is absent, then verifies cleanup.
- Caller-supplied cache directories remain caller-owned and are not deleted.

The fix was reproduced and verified locally. The exact-candidate Core quality-gate workflow subsequently passed 78/78 tests, including the CLI permission/cleanup test. This was the only newly confirmed High finding; it is resolved.

## 5. Static analysis and low-severity observations

Exact-candidate Cppcheck artifact:

- 143/143 C++ source inputs scanned
- 18 diagnostics, all individually triaged
- 13 performance advisories: 11 pass-by-value, 1 initialization-list suggestion, 1 range-loop copy
- 2 duplicate-assignment/style diagnostics: intentional initialization/override patterns
- 3 false positives: Qt `QPointer` implicit pointer conversion and two ordinary helper calls using comma-separated arguments
- No Cppcheck error/fatal diagnostic

One additional GCC warning remains at `src/touchstone.cpp:930`: `p >= 0` is redundant because the port index is unsigned. It has no behavioral effect and is recorded as LOW, non-blocking.

`SParamView.pro` is a legacy qmake manifest. It is not referenced by the release workflows or user documentation; the supported release build route is CMake. It is recorded as a low-priority legacy item, not treated as a release build path.

## 6. Verification evidence

### Exact-candidate CI

- [SParamView three-platform CI and release — run 48060514659](https://github.com/july-rust/SParamView-Public/actions/runs/48060514659)
  - Core quality gates: **78/78 PASS**
  - Original 019 Linux GUI and export replay: PASS
  - CodeQL C/C++ / Python / Actions: PASS
  - macOS ARM64, Windows x64 and Windows ARM64 jobs were still running at report generation; they are not marked PASS here.
  - Publisher was not run because this is a PR candidate, not a main-branch release.
- [Audit 019 file-preservation comparison — run 48060514713](https://github.com/july-rust/SParamView-Public/actions/runs/48060514713): PASS
- [Audit 022 source and Qt evidence — run 48060514758](https://github.com/july-rust/SParamView-Public/actions/runs/48060514758)
  - Cppcheck/static source artifact: PASS, 143/143 inputs
  - Qt 6.8.2 original Linux offscreen replay: PASS
  - Predecessor release-asset byte verification: PASS
  - Qt 6.8.5 scoped source build: still running at report generation
- [Audit 023 native Qt source qualification — run 48060514694](https://github.com/july-rust/SParamView-Public/actions/runs/48060514694)
  - Twelve-patch diagnostic trial: PASS
  - Native Qt 6.8.5 builds/deployments for macOS ARM64, Windows ARM64 and Windows x64: still running at report generation
- [CodeQL Advanced — run 48060515139](https://github.com/july-rust/SParamView-Public/actions/runs/48060515139): PASS

### Local exact-source checks

- Qt-free CMake configure and `si_cli` build: PASS
- Python `compileall` over scripts and tests: PASS
- `publish_release_tests.py`: PASS
- `qt_release_runtime_tests.py`: PASS
- Adversarial input suite: 410/410 PASS
- CLI temporary-cache permission and cleanup test: PASS
- CLI strict port-argument negative cases: 87/87 PASS

A separate local ASan-only attempt to run the fault-injection file-preservation test encountered the test shim being preloaded before the ASan runtime. The exact-candidate GitHub file-preservation comparison passed; this local loader-order issue is not classified as a product defect.

## 7. Remaining release gates — deliberately not completed here

024_40 closes the risk-based source-audit scope. It does not authorize a release.

Still required before v1.4.5 publication:

1. Complete the native macOS / Windows CI jobs currently in progress and reconcile their exact-candidate results.
2. Complete the final 1.4.5 version, package, runtime, architecture, license and documentation build checks.
3. Freeze the exact release candidate and evidence.
4. Perform the user's separately requested independent Work-mode review.
5. Obtain explicit final release authorization before main merge, tag, publisher or public release.

Actual GPU/OpenGL, display, DPI and multi-monitor validation remains user-environment validation as previously agreed. No result is claimed for those tests.

The official release remains v1.4.4. No v1.4.5 tag, publication or main merge was performed.

## 8. Final disposition

**024_40: COMPLETE WITH BLOCKERS.**

- Tier 1: 99/99 dispositioned.
- Tier 2: 279/279 applicability classified.
- Tier 3: 159/159 inventory/integrity classified.
- Unresolved Critical: 0.
- Unresolved High: 0.
- One High security defect: corrected and regression-tested.
- Native platform / Qt source jobs and all final release/Work gates remain separate and must not be bypassed.
