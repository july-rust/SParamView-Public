# 024_11 — Bilingual user-guide consistency qualification

Baseline: `fd05892f5a6609233416161de1cd3d8b73197feb`, tree `d7fb6012a9bc1d1793d129c6ba69b29d27e839e4`. PR #142, draft; main remains the published v1.4.4 baseline. Fixed scope: two guides and this report. No new executable, private-file, native screenshot, external-link, or spreadsheet qualification. Prior 024_04–10 source reviews and their final issue receipts are inherited; this is a cross-document check, not a second independent numerical audit.

## Evidence and findings

- Read both complete guide strings, compared chapter structure, numerical/unit token differences by section, inline and display mathematics, version statements, active menus/defaults and scoped limitations using the prior source-backed reports. Fresh source reads at baseline: `include/si/core.hpp:95–122`, `src/window_ui.cpp:343–451`, `src/ui_language.hpp:1375–1417`, `src/plot.cpp:15–49`, `src/gui/analysis/analysis_windows.cpp:29–36,583–605,2753–2769`, `src/project_json.hpp:12–37`. Prior qualification reports 024_04–10 under this directory remain unchanged.
- 9 EN and 12 KO exact anchored replacements. Distinguish published v1.4.4 installation/links from candidate behavior; retain historical screenshot/tag identities. Resolve conflicting v1.4.3/v1.4.4 QA package wording by referencing section 2, without changing actual package names. Clarify chapter 24 candidate corrections and historical source links.
- TDR initial viewport uses 1 fs (=0.000001 ns) zero-start tolerance, not an exact zero comparison. Eye TX levels set vertical bounds; they are not extra RX traces. Explicit adjacent-bit classes in English; matching comparable-assumption and SHA-256 guidance; English Language labels in historical Korean paragraph; clarify Kaiser beta and equivalent inline notation. No change to numerical implementation or display equations.
- Programmatic precommit checks: 89/89 headings preserved; all 12 display-equation pairs byte-identical across languages and before/after; ordered link targets unchanged (78/78); internal relative paths resolved to nontruncated baseline tree (534 blobs); 11 matching image references; no forbidden operatorname macro. Inline notation changes are limited to equivalent typesetting and beta definition. No claim that token equality alone proves translation or physics.

| ID | Scope / evidence | Status |
|---|---|---|
| CONS-DOC-01 | Section structure and scope; §§1–25 and Appendix A; headings preserved, version boundaries clarified | scoped review PASS |
| CONS-DOC-02 | Existing technical terminology, §§8–10, 24; 024_04–08; Eye Diagram and OK/NG/N/A retained | scoped review PASS |
| CONS-DOC-03 | §17/menu definitions; Language fixed labels, production Analysis features, File actions | scoped review PASS |
| CONS-DOC-04 | 12 exact display-equation pairs, inline vector/distance and beta; inherited TDR/frequency/ILD/ICN/Eye reports | scoped review PASS |
| CONS-DOC-05 | §§8–10,24,25; signed dB vs positive loss, RMS/peak, Hz/s/V/ohm and GUI units, prior reports | scoped review PASS |
| CONS-DOC-06 | core.hpp defaults, GUI 3 ns distinction in 024_10, Auto/Manual in 024_06–08, 16 MiB project/preset budget | scoped review PASS |
| CONS-DOC-07 | TDR viewport, DC thresholds, same-frame eye, RSS, fail-closed, historical TDR compare discrepancy retained | scoped review PASS |
| CONS-DOC-08 | COM deferred, PHY Profile removed, candidate unpublished, historical release references | scoped review PASS |
| CONS-DOC-09 | Exact link/image targets, tree path resolution, historical caption caveats; final scanner pending | source PASS / CI pending |
| CONS-DOC-10 | Before/after anchored edits and source checks; final tree readback and actual CI required | pending |

## Final gate

Do not mark COMPLETE until exact-head required CI jobs and actual documentation scanner pass, readback confirms only authorized paths and unchanged main/PR draft, and a receipt is recorded in issue #143. This report records precommit evidence only; no fresh native/Excel/private S36P execution or official publication. DOC-01/02 overall remain partial. All unrelated release blockers, including the TDR Compare overlay wording/behavior discrepancy and private 76 IDs, remain open. No main merge or tag.
