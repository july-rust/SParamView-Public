# 024_36 — CLOSED / RELEASE BLOCKED

2026-12-08 KST. Candidate `1b8432b558713537a2acbeccdf1f4ee78d97a542`, main `7c67adf4dd8e124ae27b109a91ba4338c111be7f`, PR #142 draft/open/unmerged. This is an evidence-only report, not a release authorization. Prior 024_34 master gate IDs are retained; user-directed 024_35 policy removes macOS 12 actual-runtime requirement and defers physical GPU/display/DPI/multimonitor to user validation, not technical PASS.

## New verification

- Exact candidate workflow listing: 48015094091, 48015094058, 48015094069, 48015094276, 48015094102; five SUCCESS, 23 nonpublication jobs SUCCESS, publisher SKIPPED. Three-platform run https://github.com/july-rust/SParamView-Public/actions/runs/48015094102. Tested PR merge commit `55104692baf0a3c018ff586f4704b86d467d1db4`; GitHub merge message binds candidate and main; compare candidate to tested commit returns one ahead/zero behind and zero changed files (connector comparison, not independent full Git tree hash).
- Downloaded five actual evidence ZIP archives via GitHub connector to private analysis container; byte lengths and SHA-256 matched listed metadata, CRC checks passed. No user files included in this report. Entries counted, not full manifest revalidation.

| Scope | Artifact ID | SHA-256 | ZIP entries |
|---|---:|---|---:|
| core | 16147023183 | 11f591f4506c184449ef2c5dacd38499e613956157449d2b421d2ab7e0738bcf | 95 |
| gui | 16146169166 | 23b5b040d686f573b57b7e563a7e7c238ac2c1ec1c77cd9b8c1b16c6ef2691b6 | 63 |
| macos | 16149817775 | 5de24235e79546cb80744a988b5b1523b0069162f53de43dc81e62c00b2fed19 | 254 |
| x64 | 16149704334 | 3abb77f92dd560cc9af133d6d21758bc1e8146b9d6fe9433b54c815c5023ff75 | 378 |
| arm64 | 16150863416 | 3a23b2328eba9056db5dbe736858138d0b428ff9fea1833873f6d17d2f3bfbb9 | 282 |

- Independently parsed nine CSV result groups from core/GUI archives, verified all selected verdicts PASS, recalculated sorted original-ID hashes against pinned verifier/traceability, no duplicate IDs across groups. Core 401 + GUI/CLI 93 = 494 unique scoped original IDs (493 original criteria and 1 deliberate replacement Eye criterion; supplemental warning excluded). Original 76 private IDs not executed. No new product computation or original oracle replay performed locally.
- Native user-package smoke receipts bind tested merge commit, version 1.4.4: Windows x64 and ARM64 exit 0; macOS ZIP and DMG exit 0. macOS extracted and mounted logs each show LC_BUILD_VERSION minos 15.0 (SDK 15.5). This is not actual execution on macOS 15.0 or final v1.4.5 package qualification. Outer validation archives verified; separately distributed package bytes not independently downloaded in this step.
- Source review: selected portions of PR patches for src/touchstone.cpp, mapping.cpp, analysis.cpp, tdr.cpp, channel_analysis/eye.cpp, channel_analysis/icn.cpp, cache.cpp, cli.cpp, project_json.hpp, window_project.cpp, window_export.cpp; selected current source lines for src/channel_analysis/ild.cpp, core.cpp, termination.cpp, gui/analysis/analysis_windows.cpp, window_project.cpp and scripts/publish_release.py. Checked parser grammar cache invalidation, input bounds, reference validity, NaN and finite checks, quadrature limits, delayed cache release, bounded JSON and qualification guard. No newly confirmed critical defect in inspected portions; not complete function-by-function audit. Current inventory CSV has 537 inventory PASS rows (400 unchanged, 81 added, 56 changed vs v1.4.4), all 537 semantic NOT VERIFIED. This is not the original combined 647-row ledger. Existing 024_03/024_34 gaps remain. CodeQL, ASan/UBSan, clang analyzer, original-ID replay, and native package steps succeeded; this does not prove zero bugs.

## Private data blocker

Two Dropbox metadata records resolve, download permission true, expected sizes 93,842,389 and 93,839,580 bytes. Fresh temporary download links issued; actual direct HTTPS GET from private analysis container failed DNS (NameResolutionError) for both download hosts. Prior 024_35 direct shared-link route also failed; not repeated. Project and Library filename searches found no usable original files or pinned 019 ZIP. Dropbox extraction tool maximum 5 MiB, not a raw transfer path for these files. No actual source bytes received, original SHA-256 not verified, no substitute inputs or private information published. No repeated user upload request. Existing tests/audit022/physical/run_local.py requires both exact originals AND the pinned 019 archive; use only an authorized private runtime with actual file access and native build dependencies. No public CI workaround for confidential files.

## Memory and release decision

Existing 024_33 memory record: +3,409 ranges / +582,528 B after 120 cycles, late live bytes +12,969.574 B/cycle, footprint slope -410.368 B/cycle. Prior widget ownership fix retained; no new confirmed app-owned leak. NQ-06 FAIL, MEM-05 NOT QUALIFIED remain. No speculative Qt diagnostic restart or unsafe force-free; no new native memory test. See https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7506148947 and 024_35 https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7510238806.

Original eleven master gate states remain 1 PASS, 1 FAIL, 2 BLOCKED, 4 PARTIAL, 3 NOT VERIFIED. scripts/publish_release.py requires exact all-PASS gates and source fingerprint for v1.4.5. Do not bypass. No product edits, CI reruns, version bump, main merge, tag, publication, or issue closure. No automatic 024_37. Actual release remains blocked. Administrative execution closed with technical gates unresolved.
