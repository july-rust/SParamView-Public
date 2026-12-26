# SParamView Revision History

**Release for this source: [v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)**. [Release notes](Release_1.5.1.md). [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest). (Version link active upon publication.)

The sections below record the state at each historical development stage. Earlier labels such as unreleased, pending and previous release are historical, not the current product status. See the [documentation index](README.md) for the current scope.

## v1.5.1 — Display themes

Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.
Copy a bundled INI template, edit its colors and import it. The app stores a private copy. Edit that copy and select Reload current theme to preview changes.

For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.

[Release notes](Release_1.5.1.md)

## v1.5.0 — Qt 6.12.1

- Qt 6.12.1 shared libraries replace Qt 6.8.5 on all three platforms. The source kit includes the three security patches and offline reconstruction instructions.
- [Release notes](Release_1.5.0.md)

## v1.4.10 — Live graph readouts

- Move the pointer over a graph to read values without clicking. RL, IL, NEXT and FEXT show the nearest visible trace and its margin where a limit applies. TDR shows time and impedance or reflection coefficient. Heatmap, ILD, ICN and Eye panels show values specific to each plot.
- [Release notes](Release_1.4.10.md).

## v1.4.9 — GUI responsiveness and numerical stability

- Improves macOS batch opening and New/Save responsiveness, moves ILD PNG export work off the GUI thread, hardens cache access and avoids overflow during interpolation. COM is archived and excluded from builds and calculations.
- [Release notes](Release_1.4.9.md).

## v1.4.8 — Eye validation, export integrity and responsiveness

- Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves Eye CSV and PNG export responsiveness through background serialization/rendering and protected saving without changing the Width/Height formulas.
- Eye CSV and PNG background export share cancellation, duplicate admission control and protected atomic saving.
- RSS qualification rejects invalid samples, distinguishes independently witnessed same-child terminal races from invalid live samples, and prevents pipe-buffer deadlocks. Both v1.4.8 candidate qualification and publication require the RSS regression matrix. These changes affect test tooling, not the application numerical engines.
- [Release notes](Release_1.4.8.md).

## v1.4.7 — Official Release

- 031_01 independently qualified the existing Eye model. 031_02 improves simulated NRZ Eye Width with bounded Fourier sub-sample interpolation, refined threshold crossings and guarded phase-aware interpolation with complex-linear fallback; sampled Eye Height and the Brick-wall analysis cap are retained.
- 031_03 aligns Eye diagnostics, FFT/UI and phase-interpolation explanations, GUI display, EN/KR/JP localization and user guides with the implemented behavior.
- 031_04 fixes the hidden TDR reflection checkbox's Qt ownership. One confirmed lifetime defect was corrected; 13 other resource warnings were reviewed as existing Qt ownership chains, and the missing-return alert was confirmed as a false positive.
- [Release notes](Release_1.4.7.md) · [Eye numerical qualification](qualification/031_02_Eye_Accuracy_Qualification.md) · [PR #149](https://github.com/july-rust/SParamView-Public/pull/149) · [PR #151](https://github.com/july-rust/SParamView-Public/pull/151) · [PR #152](https://github.com/july-rust/SParamView-Public/pull/152).
- Three-platform package, provenance and checksum results are recorded in the final release-status JSON and validation evidence attached to the official release.

## v1.4.6 — UI and startup maintenance

- Improves checkbox contrast and moves abandoned-cache cleanup out of interactive window construction. Numerical algorithms, defaults and file formats are unchanged.
- [Release notes](Release_1.4.6.md) · [PR #147](https://github.com/july-rust/SParamView-Public/pull/147).

## v1.4.5 — Official Release

v1.4.5 was published 2026-12-09 10:48:58 KST (01:48:58 UTC); tagged commit `50d21443f5c4b52b04e3662f5761fd7eec6f9afc`. Post-publication documentation correction preserves the tagged release and original assets.

- Protected file/export writes, bounded project/preset reads, cache ownership/integrity and scoped Touchstone/mapping, ICN/Eye remediation.
- Patched Qt 6.8.5; Windows x64/ARM64 and Apple Silicon macOS 15+; COM deferred.
- [Release CI](https://github.com/july-rust/SParamView-Public/actions/runs/48199002037) and [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/48199002053) succeeded. [Final qualification](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7534585221) and [independent review](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7535013045) retain scoped evidence and limitations. [Official release notes](Release_1.4.5.md).

## v1.4.4 — 020 / 021

- CLI original-file protection, atomic CSV staging and prior-output preservation (020).
- Full source SHA-256, SICACH8 cache integrity, inclusive dB roundoff and fail-closed results (021).
- Implementation checkpoint `ad9d71022a783ce746680eda953308d17d0499e8` passed [CI #698](https://github.com/july-rust/SParamView-Public/actions/runs/46356477206), [CodeQL #53](https://github.com/july-rust/SParamView-Public/actions/runs/46356477145), and [audit #9](https://github.com/july-rust/SParamView-Public/actions/runs/46356477158). Final versioned head requires its own gates. [021 record](021_Source_Cache_Integrity.md).
- Known ADV-01, EYE-01 and other 019 follow-ups are not closed. Private S36P correlation and exhaustive runtime fault coverage not certified. COM deferred.

## v1.4.3 — 015 / 016 / 017

- Successful Auto Analysis/Auto Preview fills Manual controls with resolved settings. Unedited frequency and ICN numeric controls retain calculation precision when another field is changed. Review assumptions before applying known conditions. PHY Profile is removed; Eye overlay includes TX incident voltage as a visual reference and uses bounded full-frame trace selection, including present adjacent-bit classes and height-defining traces. COM remains deferred.

- Official publication: 2026-11-28 22:06:13 KST (13:06:13 UTC), [PR #137](https://github.com/july-rust/SParamView-Public/pull/137), tagged commit `36494ea64edd60e4541fc7194ca0ec6e46e3ac7e`. [Main release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46145949787) and [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46145949874) succeeded, including native Windows ARM64 packaged-binary gate and publication of 22 assets. No exact-final S36P hardware correlation is claimed. See the [final release record](Final_Release_1.4.3.md).

## v1.4.2 — 014

- Eye Diagram now offers **All three graphs** alongside the existing individual views: Eye overlay (2 UI), TX / RX waveform and Impulse / Unit pulse. All panels share one accepted numerical result, use independent axes and interaction, and support PNG export of the selected view. The combined layout adapts to logical width; narrow windows can scroll. The existing simulation-only qualification limits remain unchanged.

- Official publication completed on 2026-11-28 10:56:34 KST, with [PR #132](https://github.com/july-rust/SParamView-Public/pull/132), [three-platform release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46093773220), [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46093773213) and 22 published assets. The tagged commit is `8a7467166d9485c1a3f545c3b744deeff2585d81`.

## v1.4.1 maintenance

- **v1.4.1:** File > New closes ILD, ICN and Eye Diagram only after confirmation; Cancel or a failed save preserves the workspace. File > Exit uses the normal save/cleanup path. Window geometry is fitted to the active monitor's logical work area, with scrollable custom dialog bodies and fixed confirmation buttons. Qt file dialogs are used consistently across platforms.

Previous release [v1.4.0](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.0) remains unchanged. [Historical notes](Release_1.4.0.md).

## v1.4.0 development / 012_08 (unreleased — Eye GUI stage COMPLETE)

Added the proposed independent simulated Eye Qt window with SHA-verified complex Touchstone THROUGH extraction, coupled NRZ rate/reference and independent analysis cap, explicit TX/RX voltage and matched termination gates, PRBS7/alternating/custom patterns, 2-UI overlay and time-domain visualizations, sampling/height/width metrics, atomic CSV/PNG and async cancellation/STALE protections. **Not released or PHY certified.** PR #47 full CI #43811255898 succeeded, squash merge `17bcec47` landed on `integration/v1.4.0`, post-merge CI #43812686401 **SUCCESS**, physical 012_12 GUI and 012_14 release gates remain. [Detailed contract](Channel_Analysis_Eye_GUI_012_08.md).


**Historical official release: [v1.3.5](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.5)** — versioned Mapping CSV and fail-closed GUI/cache startup hardening, building on v1.3.3 Touchstone input validation; retains the v1.3.2 cache separation and filename display. This preserves v1.3.1 cross-process cache safety. The [v1.3.0 release](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.0) was published on 2026-10-29 11:43 KST and remains preserved.

**Unreleased v1.4.0 integration work (2026-11-16):** 012_05 generic ILD numerical engine, independent GUI plots, background SHA-qualified source calculation and CSV/PNG export **passed CI and squash-merged** in [PR #40](https://github.com/july-rust/SParamView-Public/pull/40) ([three-platform CI](https://github.com/july-rust/SParamView-Public/actions/runs/43766947020); integration SHA `90a59ada15a9c17aa787ffb317fcafefb4285c75`). This is *not* an official release, IEEE weighted FOM_ILD implementation or lab/PHY certification. [012_05 technical contract](Channel_Analysis_ILD_012_05.md). Existing official v1.3.5 assets remain unchanged.

**Unreleased v1.4.0 integration work (2026-11-16, 012_06):** Generic multi-aggressor NEXT/FEXT ICN engine, independent Qt window and real CSV/PNG export **passed automated CI and squash-merged** in [PR #42](https://github.com/july-rust/SParamView-Public/pull/42), [CI 43775680490](https://github.com/july-rust/SParamView-Public/actions/runs/43775680490), integration SHA `1bcf54008d3031c5b8ef634e4d2bef1479eee96a`. Generic NRZ/explicit uncorrelated RSS only; **not** IEEE/SNIA/MIPI compliance or official v1.4.0 release. Physical GUI release gate remains 012_12. [Technical contract](Channel_Analysis_ICN_012_06.md).

**Integration history:** [Stage 2 Mapping CSV safety (PR #25)](https://github.com/july-rust/SParamView-Public/pull/25) and [Stage 3 GUI/cache startup hardening (PR #27)](https://github.com/july-rust/SParamView-Public/pull/27) are integrated for v1.3.4. These changes are not part of the already-published v1.3.3 assets, which remain intact.

This document records the development sequence from the original SI Analyzer engineering preview through the current SParamView release. The development record predates the GitHub repository itself: the first retained engineering-preview validation is dated **2026-09-08**, while the current GitHub repository was created on **2026-09-25**.

Historical entries before v1.1.5 refer to private development records, not files shipped in this public repository. They are historical context, not current validation evidence. v1.2.2 and v1.2.3 were development releases. v1.2.4 was initially promoted publicly; it was subsequently superseded and its public release/tag retired after successful publication of **v1.2.4a**. The follow-up **v1.2.5** improves temporary-data cleanup without changing numerical analysis algorithms. **v1.3.0** extends Touchstone S-parameter input compatibility and relocates Windows auxiliary executables; the existing tagged release assets remain immutable.

## v1.3.5 — 2026-11-14

Mapping CSV v3 preserves numeric-looking IDs, whitespace and line endings through
spreadsheet saves. Successful mapping import refreshes guidance. New isolated
failure probes exercise production startup guards and native Qt dialog buttons.
See [release notes](Release_1.3.5.md) and [qualification scope](Final_Qualification_1.3.5.md).
The v1.3.4 tag and assets remain pinned to their original commit.

## Development timeline

| Revision | Main purpose / change | Primary record |
| --- | --- | --- |
| **0.1.0-preview.1** | Initial SI Analyzer Engineering Preview. Touchstone import, channel-oriented RL/IL/NEXT/FEXT/Quick TDR, result table/plot, limits, export, mapping and large-data cache architecture were established. | `docs/Validation_Report_v0.1.0.md` |
| **0.1.2** | Review-driven correctness and execution improvements: dB sign/limit direction, Channel Mapping validation, Qt worker-pool behavior, responsiveness and real-file regression validation. | `docs/Review_Validation_v0.1.2.md` |
| **0.1.3** | Quick TDR compatibility improvements for difficult real files, direct nonuniform integration fallback, graph navigation/zoom/pan, light-theme consistency and mixed Differential/SE candidate handling. | `docs/Upgrade_Validation_v0.1.3.md` |
| **0.1.4** | TDR termination comparison: Reference, resistive differential/SE, grounded split, Open, Short, and reflection-coefficient display. | `docs/Termination_Validation_v0.1.4.md` |
| **0.1.5** | Performance and display refinement: TDR/trace caching, responsive plotting, display-only simplification, viewport-detail reconstruction and expanded real-file validation. | `docs/SIAnalyzer_Validation_v0.1.5.md` |
| **1.0.0 RC1** | SParamView naming/release stabilization, comprehensive release review, large-file and GUI workflow verification while preserving the validated C++ numerical engine. | `docs/SIAnalyzer_Release_Review_v1.0.0_RC1.md` |
| **1.0.1** | File-open and compatibility fixes. Automatic mapping failures no longer discard otherwise valid S-parameter data; manual mapping remains available. Added stronger P/N and hardening regression coverage. | `docs/Release_1.0.1.md` |
| **1.0.2** | Graph/result-table maximize modes, workspace restoration, selection synchronization and layout validation across common display sizes/scales. | `docs/Release_1.0.2.md` |
| **1.0.3** | UI spacing/boundary cleanup, toolbar/result-table margins and compact workspace usability improvements. | `docs/Release_1.0.3.md` |
| **1.0.4** | Advanced control relocation, English technical UI terminology, locale-stable technical numeric entry and Windows ARM64 preparation/verification work. | `docs/Release_1.0.4.md` |
| **1.0.5** | TDR display-resolution improvements, SE/Differential view separation, viewport-focused detail reconstruction and Windows x64/ARM64 release validation. | `docs/Release_1.0.5.md` |
| **1.0.6** | Touchstone/SNP compatibility hardening, more tolerant validated `.DiffChannels` parsing, conservative polarity handling, cache generation update and release metadata cleanup. | `docs/Release_1.0.6.md` |
| **1.1.0** | Mapping-confirmation safety policy. Explicit metadata is authoritative; name-only P/N mappings remain candidates. Added manual Differential pairing, Swap P/N and Swap Near/Far. | `docs/Release_1.1.0.md` |
| **1.1.1** | Three-state direction control (Near→Far / Far→Near / Both), both-direction overlays, ΔRL/ΔIL diagnostics and channel-to-plot highlighting. | `docs/Release_1.1.1.md` |
| **1.1.2** | Analysis correctness fixes: individual metric execution, endpoint-aware job creation, invalid aggressor suppression and valid bidirectional-delta gating. | `docs/Release_1.1.2.md` |
| **1.1.3** | Revision-state isolation. Quick Analysis results from one SNP no longer leak into another Revision's individual RL/IL/NEXT/FEXT/TDR display; mapping changes invalidate stale jobs/results. | `docs/Release_1.1.3.md` |
| **1.1.4** | Decision-integrity hardening for incomplete frequency/time coverage, limit interpolation boundaries, N/A/NG precedence and observational manual markers. | `docs/Release_1.1.4.md` |
| **1.1.5** | Added Open Project / Save Project header buttons and established the standard three-platform release set: Windows x64, Windows ARM64 and macOS Apple Silicon arm64. | `docs/Release_1.1.5.md` |
| **1.1.6** | Parser/input validation and fail-safe hardening plus TDR Review Fit / Fit All improvements without changing the established numerical algorithms. | `docs/Release_1.1.6.md` |
| **1.1.7** | Refined initial Quick TDR review window to approximately −0.1 ns…1.5 ns for zero-based results, with pre-roll for nonzero starts and deterministic Reset/Fit All behavior. | `docs/Release_1.1.7.md` |
| **1.2.0** | Maintainability refactor: oversized `core.cpp` and `window.cpp` were partitioned by responsibility while preserving the same translation-unit behavior and C++ Reference Engine. | `docs/Release_1.2.0.md` |
| **1.2.1** | Correctness fixes for deterministic result sorting with missing Margin and Quick TDR suitability restricted to the selected time range. | `docs/Release_1.2.1.md` |
| **1.2.2** | Compact RL/IL/NEXT/FEXT/TDR option grouping without reducing graph area, TDR **Option** label, and correct pre-launch macOS application icon packaging. | `docs/Release_1.2.2.md` |
| **1.2.3** | Differential auto-detection upgrade: exact one-character P↔N recognition anywhere in names, Signal Type Detection/confirmation before Channel Mapping for non-authoritative cases, metadata-priority fail-safe, and signal-type persistence. | `docs/Release_1.2.3.md` |
| **1.2.4** | Exact analysis-job reuse, persistent Single-ended choice, full-hash project restore, complete dirty-state handling, Touchstone 2.1 compatibility, report provenance and immutable three-platform publication. | [Release notes](Release_1.2.4.md) |
| **1.2.4a (historical release)** | C++/Qt compile-warning cleanup, native Windows runtime packaging, Node 24-compatible CI, and preserved v1.2.4 numerical calculations. The 2026-10-13 **post-release CI-only** change removed remaining sanitizer/toolchain and Qt test-platform messages, eliminated the Node artifact-download warning, and strengthened ARM64 mapping tests (10/10). Published tag and package digests remained unchanged. | [Release notes](Release_1.2.4a.md) · [CI](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009) |
| **1.2.5 (historical release)** | Per-instance GUI session caches, cleanup after worker/cache-handle release, guarded abandoned-session recovery, Excel staging cleanup and automatic CLI default-cache removal. Originals, projects, exports and UI settings are preserved. | [Release notes](Release_1.2.5.md) · [Cache policy](Temporary_Cache_Cleanup.md) |
| **1.3.0 (previous official release)** | Touchstone 1.0/1.1/2.0/2.1 S-parameter import validation, scoped vendor port-label comments, strict `.DiffChannels` physical mapping, and schema-v7 cache invalidation. Windows keeps `SParamView.exe` as its only root EXE and moves CLI/tests to subdirectories. | [Release notes](Release_1.3.0.md) · [Release](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.0) · [CI](https://github.com/july-rust/SParamView-Public/actions/runs/40807027224) |
| **1.3.1 (previous official release)** | Multi-process cache ownership hardening, registry-serialized shutdown cleanup, independent simultaneous Touchstone imports, orphan recovery and real-process regression coverage. No Touchstone parser or numerical analysis changes. | [Release notes](Release_1.3.1.md) · [Release](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.1) |
| **1.3.4 (historical revision)** | Version-marked Mapping CSV text escaping/round trips; GUI startup error reporting, safe cache-session construction and native three-platform regression qualification. | [Release notes](Release_1.3.4.md) · [Release](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.4) |
| **1.3.3 (previous official release)** | Strict PowerSI zero-based index checks, complete mixed-mode port parsing, non-recursive linear Touchstone label/comment parsing, and v1.3.3 input-boundary regression coverage. | [Release notes](Release_1.3.3.md) |
| **1.3.2** | Opening a different saved project uses a new workspace cache and removes the previous project's owned caches after worker/handle release; also clears stale analysis, compare table and graph zoom. Opening Touchstone files still adds revisions. The title bar now shows the active original source filename (extension included). Original projects stay schema-1 compatible without ephemeral cache paths. | [Release notes](Release_1.3.2.md) · [Release](https://github.com/july-rust/SParamView-Public/releases/tag/v1.3.2) |

## v1.2.4a post-release maintenance (2026-10-13)

- **Tagged release:** [v1.2.4a](https://github.com/july-rust/SParamView-Public/releases/tag/v1.2.4a) remains pinned to commit `139b05fb112aec3aba4637a32eec48d1cc796672`. The original 18 release assets and SHA-256 values were not replaced.
- **Maintained source:** PR [#7](https://github.com/july-rust/SParamView-Public/pull/7) was merged into `main` as `48d0233be71629a48704fa9d80fd1dbd1d6c9727`, adding CI/test-only corrections while preserving the published application binaries.
- **Validation:** [Official main Actions](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009) completed all seven jobs successfully. Logs showed no compiler, Qt plugin or artifact-download warnings. All 10 Windows ARM64 fallback mapping checks preserved the eight manually entered columns; source data and numerical algorithms did not change.
- **Document provenance:** previous v1.2.4a guides documented that release; embedded screenshots originate from v1.2.1 test captures and retain their historical provenance.

## Stable engineering principles carried forward

- The C++ implementation remains the production **Reference Engine**.
- RL/IL use signed S-parameter log-magnitude dB; graph labels expose the actual S/Sdd parameter.
- NEXT/FEXT direction is derived from explicit Near/Far Channel Mapping.
- Single-ended 50 Ω, differential P–N 100 Ω and P–GND/N–GND 50 Ω are treated as distinct electrical conditions.
- Quick TDR is a band-limited derived estimate and remains a Preview feature for absolute physical accuracy.
- Valid Touchstone numerical data is kept separate from interpretation: a mapping problem must not unnecessarily make a valid file unreadable.
- Release promotion requires automated common-core regression plus Windows x64, Windows ARM64 and macOS Apple Silicon validation.

## Repository milestone

The GitHub repository `july-rust/SParamView` was created on **2026-09-25**. Earlier 0.1.x records are retained in that private development repository as the pre-repository engineering-development history and form the baseline from which the 1.x product evolved.

Copyright © 2026 july <sparamview@gmail.com>
Licensed under the MIT License.

