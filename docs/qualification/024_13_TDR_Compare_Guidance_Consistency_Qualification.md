# 024_13 — TDR Compare guidance consistency qualification

Status: implementation prepared; runtime and final CI verification pending. This is a preparation checkpoint, not a final qualification receipt.

Base commit `80d091f3bbe11bf89386410e420141f542554a23`, tree `c33161d50cab16ac95471412e11a9be08a0048d5`; [024_10 source discrepancy](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7426677175), [024_12 closure](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7431481043).

## Source review

- src/window_export.cpp:111–126: existing guard first rejects fewer than two revisions and unconfirmed mappings; the TDR branch displays a warning and returns. Previously the warning recommended plot overlays across revisions.
- src/window_plot_controller.cpp:1–96: selected and fallback curve paths filter by active Revision, direction and TDR view. src/window_ui.cpp:811–816 updates the display when the revision selector changes. No new overlay capability.
- src/window_workspace.cpp:210–212: warning uses diagnosticText/current UI language. src/ui_language.hpp:524 contains the EN/KO/JA source catalog entry. Only this diagnostic and its translations change.
- Both user guides, section 13, already explain the active Revision filter and absence of simultaneous multi-revision overlays; no guide change needed.

## Targeted candidate regression

Existing workspace harness gains an isolated, two-file synthetic S2P scenario: 201 frequency points from 0 to 20 GHz, constant matched-load reflection 0.1 vs 0.2 and reciprocal transmission 0.6. Direct cache/mapping setup follows the existing navigation harness. The test verifies the single Revision, missing-second and unconfirmed-mapping warnings, missing B results, A/B/A visible identities and distinct curves, exact EN/KO/JA modal text, no state mutation, same A curve between single and paired analysis. Five actual captures and a JSON receipt with hashes and Qt/platform are emitted to the existing workspace artifact directory. Existing assertions remain unchanged.

TDR-CMP-01: source reproduction verified; baseline executable reproduction and cross-build numeric comparison pending. TDR-CMP-02: source implementation prepared. TDR-CMP-03/04: test and capture code prepared; execution and visual inspection pending. TDR-CMP-05/06: exact candidate CI and final receipt pending. No runtime PASS claimed here.

No algorithm, plot filter, version, packaging, workflow or publisher change. No private data. Existing release blockers retained; DOC-01/02 remain partial. No main merge, tag or publication. Final CI/visual/actual baseline evidence must be recorded in Issue #143 before scoped COMPLETE.
