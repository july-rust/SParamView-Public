SParamView v1.5.1
=================

SParamView v1.5.1 is a reference tool for calculating and visualizing Touchstone S-parameter data. Supported S-parameter file versions: Touchstone 1.0/1.1/2.0/2.1. Y/Z/H/G are not automatically converted to S parameters.

IMPORTANT NOTICE
----------------
The displayed graphs and calculated results may differ from the actual system or measurement results depending on the input data, frequency range, port/channel mapping, interpolation or approximation, and other analysis conditions.

Do not treat SParamView output as 100% accurate or authoritative. Use it as a reference for engineering review, and independently verify important decisions against the original data and trusted measurement or analysis results.

중요 안내
---------
SParamView는 제공된 Touchstone 데이터를 계산하고 시각화하는 참고용 도구입니다. 입력 데이터의 상태, 주파수 범위, 포트/채널 매핑, 보간·근사 및 기타 분석 조건에 따라 표시된 그래프와 계산 결과가 실제 시스템 또는 계측 결과와 다를 수 있습니다.

프로그램의 결과를 100% 정확하거나 절대적인 값으로 간주하지 말고 설계·검토를 위한 참고 자료로 사용해 주십시오. 중요한 판단은 원본 데이터와 신뢰할 수 있는 계측 또는 별도의 분석 결과를 통해 다시 확인하시기 바랍니다.

The title bar shows the currently selected original Touchstone filename (including extension).
Hover over the Revision selector for its full source path. Open Project rotates and clears
the previous project cache/plot/comparison state after successful import; Open Touchstone
continues to append revisions for comparison.

v1.5.1 — Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.
Copy a bundled INI template, edit its colors and import it. The app stores a private copy. Edit that copy and select Reload current theme to preview changes.

For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.

New in v1.4.10: Move the pointer over a graph to read values without clicking. RL, IL, NEXT and FEXT show the nearest visible trace and its margin where a limit applies. TDR shows time and impedance or reflection coefficient. Heatmap, ILD, ICN and Eye panels show values specific to each plot.

New in v1.4.9: On macOS, batch opening and New/Save dialogs respond more quickly. ILD PNG export runs in the background. Cache access checks and interpolation overflow protection have been strengthened. COM is archived and excluded from builds and calculations.

New in v1.4.8: Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves Eye CSV and PNG export responsiveness through background serialization/rendering and protected saving without changing the Width/Height formulas.

New in v1.4.7: Improves simulated NRZ Eye Width with bounded Fourier sub-sample interpolation and guarded phase-aware interpolation; clarifies Eye diagnostics and fixes hidden TDR widget ownership. No measured BER or PHY compliance is claimed.

New in v1.4.6: Improves checkbox contrast and moves abandoned-cache cleanup out of interactive window construction. Numerical algorithms, defaults and file formats are unchanged.

New in v1.4.5: protected file/export writes, bounded project/preset reads, stronger cache ownership and integrity, scoped Touchstone/mapping/ICN/Eye corrections and patched Qt 6.8.5. COM remains deferred.

New in v1.4.4: 020 safe file exports; full source SHA-256 and cache v8 integrity; inclusive dB roundoff correction; fail-closed analysis. Explicit open may take longer. v1.4.3 assets remain unchanged. Known ICN/Eye limitations remain.

New in v1.4.3: Successful Auto Analysis/Auto Preview fills Manual controls with resolved settings. Unedited frequency and ICN numeric controls retain calculation precision when another field is changed. Review assumptions before applying known conditions. PHY Profile is removed; Eye overlay includes TX incident voltage as a visual reference and selects up to 64 actual two-UI traces across the full frame, including present bit-pair classes and the height-defining traces. COM remains deferred.
New in v1.4.2: Eye Diagram All three graphs, independent plot controls and adaptive layout. v1.4.1 workspace and geometry improvements retained.

New in v1.4.0: ILD, Generic ICN, simulated NRZ Eye Diagram; Auto/Manual settings; English/Korean/Japanese runtime language switching; adaptive GUI. COM deferred. Engineering reference only, not compliance or measured BER.

Windows ZIP layout:
- SParamView.exe is the only root-level EXE; required DLLs remain alongside it.
- tools/si_cli.exe contains the optional command-line analyzer.
- Check your download against SHA256SUMS.txt. Windows QA ZIPs and validation reports are retained in GitHub Actions.
- The user ZIP retains the application, optional CLI, runtime, examples, documentation and license.

Packages for v1.5.1: https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1 (Version link active upon publication.)
Latest published release: https://github.com/july-rust/SParamView-Public/releases/latest
User guides: https://github.com/july-rust/SParamView-Public/blob/main/docs/README.md
Release notes: https://github.com/july-rust/SParamView-Public/blob/main/docs/Release_1.5.1.md

Supported release targets:
- Windows x64
- Windows ARM64
- macOS Apple Silicon (arm64)

For v1.5.1, macOS support targets major versions first generally released within the preceding three years at release time (macOS 15 or later on Apple Silicon as of 2026-12-12). Actual tested OS versions are recorded separately in qualification evidence. Previously published v1.4.7 and earlier binaries are unchanged.

Documentation:
- README_EN.md
- README_KO.md
- docs/Release_1.5.1.md
- docs/Release_1.4.5.md
- docs/Release_1.4.4.md
- docs/Final_Release_1.4.3.md

License: MIT
Contact: sparamview@gmail.com
