# SParamView v1.5.1

SParamView is a desktop application for Touchstone-based S-parameter analysis and visualization.

> **Important Notice**
> SParamView calculates and visualizes the provided Touchstone data as a reference tool. Depending on the input data, frequency range, port/channel mapping, interpolation or approximation, and other analysis conditions, displayed graphs and calculated results may differ from the actual system or measurement results. Do not treat the output as 100% accurate or authoritative. Use it as a reference for engineering review, and independently verify important decisions against the original data and trusted measurement or analysis results.

[Documentation index](docs/README.md) · [v1.5.1 packages](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest) · [v1.5.1 release notes](docs/Release_1.5.1.md) (Version link active upon publication.)

## Release targets
- Windows x64
- Windows ARM64
- macOS Apple Silicon (arm64)

For v1.5.1, macOS support targets major versions first generally released within the preceding three years at release time (macOS 15 or later on Apple Silicon as of 2026-12-12). Actual tested OS versions are recorded separately in qualification evidence. Previously published v1.4.7 and earlier binaries are unchanged.

## Main analysis functions
- Return Loss (RL / S11, Sdd11)
- Insertion Loss (IL / S21, Sdd21)
- NEXT
- FEXT
- Quick TDR
- Heatmaps, ILD, ICN and simulated NRZ Eye
- Project load/save (`.siproject`)

Quick TDR is a band-limited estimate affected by frequency span, spacing, extrapolation, windowing, and termination. It should not be interpreted as an instrument-equivalent measurement.

### What's new in v1.5.1

- Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.
- Copy a bundled INI template, edit its colors and import it. The app stores a private copy. Edit that copy and select Reload current theme to preview changes.
- For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.
- [Release notes](docs/Release_1.5.1.md)

### What's new in v1.5.0

- Qt 6.12.1 shared libraries replace Qt 6.8.5 on all three platforms. The source kit includes the three security patches and offline reconstruction instructions.
- [Release notes](docs/Release_1.5.0.md)

### What's new in v1.4.10

- Move the pointer over a graph to read values without clicking. RL, IL, NEXT and FEXT show the nearest visible trace and its margin where a limit applies. TDR shows time and impedance or reflection coefficient. Heatmap, ILD, ICN and Eye panels show values specific to each plot.
- [Release notes](docs/Release_1.4.10.md).

### What's new in v1.4.9

- On macOS, batch opening and New/Save dialogs respond more quickly. ILD PNG export runs in the background. Cache access checks and interpolation overflow protection have been strengthened. COM is archived and excluded from builds and calculations.
- [Release notes](docs/Release_1.4.9.md).

### What's new in v1.4.8

- Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves Eye CSV and PNG export responsiveness through background serialization/rendering and protected saving without changing the Width/Height formulas.
- [Release notes](docs/Release_1.4.8.md).

### What's new in v1.4.7

- Improves simulated NRZ Eye Width with bounded Fourier sub-sample interpolation and threshold-crossing refinement; adds guarded phase-aware interpolation with complex-linear fallback.
- Clarifies Eye diagnostics, actual phase-interpolation use, FFT/UI and Brick-wall simulation limits; corrects English/Korean/Japanese wording.
- Fixes the hidden TDR reflection checkbox's Qt ownership. Existing Eye Height, TDR, ILD and ICN numerical behavior is retained.
- [Release notes](docs/Release_1.4.7.md) · [Independent Eye qualification](docs/qualification/031_02_Eye_Accuracy_Qualification.md).

### What's new in v1.4.6

- Improves checkbox contrast and moves abandoned-cache cleanup out of interactive window construction. Numerical algorithms, defaults and file formats are unchanged.
- [Release notes](docs/Release_1.4.6.md) · [Hotfix PR #147](https://github.com/july-rust/SParamView-Public/pull/147).

### What's new in v1.4.5

- Protected file/export writes, bounded project/preset reads, stronger cache ownership and integrity; scoped Touchstone/mapping, ICN integration and Eye validation corrections.
- Patched Qt 6.8.5 runtime, Windows x64/ARM64 and Apple Silicon macOS 15+ distribution; COM remains deferred.
- [Official release notes](docs/Release_1.4.5.md) · [Final qualification](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7534585221) · [Release CI](https://github.com/july-rust/SParamView-Public/actions/runs/48199002037).

### What's new in v1.4.4 — 020 / 021

- Protect original Touchstone and existing CSV files against unsafe output aliases and failed saves.
- Full source SHA-256 on each explicit open; cache v8 checks header, metadata, payload and read slices, rebuilding damaged or legacy caches.
- Inclusive dB margin roundoff correction and fail-closed analysis/export. Known ICN/Eye audit follow-ups remain open; COM deferred.
- [Release notes](docs/Release_1.4.4.md) · [021 qualification](docs/021_Source_Cache_Integrity.md).

### What's new in v1.4.3

- Successful Auto Analysis/Auto Preview fills Manual controls with resolved settings. Unedited frequency and ICN numeric controls retain calculation precision when another field is changed. Review assumptions before applying known conditions. PHY Profile is removed; Eye overlay includes TX incident voltage as a visual reference. Eye overlay selects up to 64 actual two-UI traces across the full periodic frame, including present adjacent-bit classes and the two height-defining traces; the metrics use the entire frame. COM remains deferred.

### What's new in v1.4.2

- Eye Diagram now offers **All three graphs** alongside the existing individual views: Eye overlay (2 UI), TX / RX waveform and Impulse / Unit pulse. All panels share one accepted numerical result, use independent axes and interaction, and support PNG export of the selected view. The combined layout adapts to logical width; narrow windows can scroll. The existing simulation-only qualification limits remain unchanged.

### What's new in v1.4.1

- **v1.4.1:** File > New closes ILD, ICN and Eye Diagram only after confirmation; Cancel or a failed save preserves the workspace. File > Exit uses the normal save/cleanup path. Window geometry is fitted to the active monitor's logical work area, with scrollable custom dialog bodies and fixed confirmation buttons. Qt file dialogs are used consistently across platforms.

### What's new in v1.4.0

- Independent ILD, Generic ICN and simulated NRZ Eye Diagram analysis windows. Select the mapped victim/path; use Auto Analysis/Auto Preview for initial conditions or Run Manual for known conditions. Review assumptions, warnings, and quality status; export CSV/PNG.
- ILD displays measured/fitted insertion loss and deviation. ICN integrates mapped NEXT/FEXT paths with explicit signal/filter and independent-path RSS assumptions. Eye Diagram is a band-limited simulation, not measured BER. Auto settings are engineering assumptions, not inferred PHY settings.
- Eye Diagram checks DC quality. For missing DC, start frequency up to 10 kHz has no frequency-based confirmation, above 10 kHz and below 100 kHz requires confirmation, and at or above 100 kHz is blocked; other quality checks still apply. Conditional AC-like one-pole extrapolation does not establish physical topology or long-pattern accuracy.
- Runtime English/Korean/Japanese language switching; Language menu stays in English. New resets the workspace after unsaved-change confirmation; multiple Touchstone files are processed sequentially with individual mapping. Last directory and main-window state are remembered. Analysis windows adapt to the display; guidance scrolls independently of plots. Table refresh, overlay and rendering are optimized.
- Default limits: RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, TDR ±10%; checks initially off. These are configurable examples, not standards.
- Windows user ZIP excludes optional test executables and verification launcher; separate QA ZIP supports validation.

**Scope:** engineering-reference calculations only. [COM is archived](archive/com/README.md) and excluded from current builds, tests and analysis. No IEEE/SNIA/MIPI compliance, measured BER or exhaustive physical-platform/HiDPI certification is claimed.

## User guide

- [English User Guide](docs/USER_GUIDE_EN.md)
- [한국어 사용자 설명서](docs/USER_GUIDE_KO.md)
- [Historical development plan (COM archived)](docs/Channel_Analysis_Development_Plan.md)

## Packages for this source — v1.5.1

**[v1.5.1 packages and checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)** · [v1.5.1 release notes](docs/Release_1.5.1.md) · [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest) (Version link active upon publication.)

### Selected earlier changes

- **v1.3.5:** Mapping CSV v3 preserves text through the qualified spreadsheet round trips; successful import refreshes guidance. Adds isolated crash/recovery and native GUI tests. v1.3.4 introduced the retained startup/cache guards.
- **v1.3.3:** Strict integer parsing for PowerSI hints and mixed-mode port descriptors; linear-time Touchstone comment/label parsing without regular-expression recursion. Existing valid labels and differential pairing rules are retained.
- **v1.3.2:** Open Project stages a new workspace cache, then clears the old cache, comparison table and plot/zoom state only after a successful switch. Open Touchstone still appends revisions. The window title shows the full active source filename (including extension), with the original path in the Revision tooltip; existing projects remain compatible.
- **v1.3.1 (previous):** Concurrent SParamView processes use independent leased caches; shutdown removal is serialized with abandoned-session recovery.
- **v1.3.0:** Import Touchstone **1.0/1.1** (implicit version) and **2.0/2.1** (explicit `[Version]`) **S-parameter** files, with RI/MA/DB, standard frequency units, and supported matrix layouts.
- Recognize `! PortN_COMPONENT_PIN::NET` vendor comments as physical port labels; validate `!.DiffChannels` endpoint/NET/P-N mapping against physical ports instead of guessing polarity.
- Re-import with new cache schema so previously missing physical labels are not reused.
- Windows: keep only `SParamView.exe` in the package root, with required Qt/runtime DLLs alongside it. Keep CLI at `tools/si_cli.exe`; v1.4.0 separates test executables and the verification launcher into an optional full QA ZIP.
- Y/Z/H/G Touchstone network matrices are **not** accepted as S-parameter input. Touchstone `1.9` is not a defined official version.

## Earlier release — v1.2.5
- Automatically remove each GUI instance's Touchstone conversion cache and Excel report staging files after graceful exit.
- Reclaim abandoned GUI cache sessions on subsequent launches, with ownership checks and multi-instance leases.
- Remove default CLI command caches, preserving explicitly selected cache directories.
- Preserve original Touchstone files, saved projects, reports and UI settings.

## Previous v1.2.4a changes
- Reuse results only when the exact selected analysis jobs match.
- Preserve Single-ended review choices through mapping and project restoration.
- Verify complete source SHA-256 on each explicit open and project restore and rebuild candidates after changes.
- Track saved settings consistently and protect unsaved projects on switching.
- Support additional option-line handling and symmetric mixed-mode triangular matrices in Touchstone 2.1.
- Export analysis-time signal/mapping/source evidence and publish immutable, verified packages.
- Includes the compact v1.2.2 controls and v1.2.3 signal detection changes.

The previous [v1.2.4a published artifacts](https://github.com/july-rust/SParamView-Public/releases/tag/v1.2.4a) remain unchanged. On 2026-10-13, a separate documentation and CI maintenance pass verified zero warning messages across the six required validation gates, native Windows ARM64 mapping fallback 10/10 passes, and native Cocoa macOS GUI tests. These changes do not replace the tagged binaries. See [Revision History](docs/Revision_History.md) and [CI evidence](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009).

See [Release_1.5.1.md](docs/Release_1.5.1.md) for this version, [Release_1.4.10.md](docs/Release_1.4.10.md), [Release_1.4.9.md](docs/Release_1.4.9.md), [Release_1.4.8.md](docs/Release_1.4.8.md) and [Release_1.4.7.md](docs/Release_1.4.7.md) for its predecessors, [Release_1.4.5.md](docs/Release_1.4.5.md) for its predecessor, [Release_1.4.4.md](docs/Release_1.4.4.md) for its predecessor, [Final_Release_1.4.3.md](docs/Final_Release_1.4.3.md) for the predecessor, and [Release_1.3.0.md](docs/Release_1.3.0.md) for its Touchstone predecessor and [Release_1.2.5.md](docs/Release_1.2.5.md) / [Release_1.2.4a.md](docs/Release_1.2.4a.md) for historical details. Earlier changes: [v1.1.6](docs/Release_1.1.6.md), [v1.1.7](docs/Release_1.1.7.md), [v1.2.0](docs/Release_1.2.0.md).

## Build
SParamView uses C++20, CMake, and Qt 6.12.1 with security backports (Core, Gui, Widgets, Concurrent).

The GitHub Actions workflow performs version consistency checks, GCC Release core regression tests, Clang ASan/UBSan checks, Windows x64/ARM64 builds, a native Windows ARM64 packaged-binary gate (including repeated manual-mapping tests), and Apple Silicon macOS builds with Cocoa GUI tests. Release artifact retrieval uses authenticated GitHub CLI. These tests do not imply hardware measurement acceptance.

## License
SParamView source is distributed under the MIT License. See [LICENSE](LICENSE).
Third-party notices and license texts are stored under `third_party/`.

## Contact
sparamview@gmail.com

### Mapping CSV v3 compatibility

Mapping CSV v3 (`v3-text-percent`) prefixes all four text columns with `text:` and percent-encodes whitespace, controls and `%`. Examples: `00123` → `text:00123`, newline → `%0A`, literal `%` → `%25`. Port columns remain integers. Preserve the prefix and escapes when editing CSV directly; prefer the Channel Mapping editor. Legacy v1/v2 files remain readable, but **v1.3.4 cannot read new v3 files**. See [qualification scope](docs/Final_Qualification_1.3.5.md) for actual Linux Calc GUI evidence and Excel/platform limitations.
