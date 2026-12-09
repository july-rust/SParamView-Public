# SParamView v1.4.5 — Official Release

**Status:** Published, latest official release; 2026-12-09 01:48:58 UTC (10:48:58 KST).

- [Official downloads and SHA-256 checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.5)
- [Tagged source](https://github.com/july-rust/SParamView-Public/tree/v1.4.5): `50d21443f5c4b52b04e3662f5761fd7eec6f9afc`
- [Release CI](https://github.com/july-rust/SParamView-Public/actions/runs/48199002037) and [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/48199002053): successful.
- [Release qualification receipt](qualification/022_Final_Release_Receipt.json) · [Independent review and authorization](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7535013045) · [Final candidate qualification](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7534585221).

## Changes

- File and export preservation on failure; protected input/output paths, bounded project and limit-preset JSON reads, stronger cache ownership, permissions and integrity.
- Scoped Touchstone, mapping and analysis correctness remediation, including ICN adaptive integration and Eye delay/alias validation. COM remains deferred; PHY Profile remains removed.
- User guide and workflow clarification, multilingual interface and native package qualification.
- Qt 6.8.5 with security backports; corresponding source and license information are provided with the distribution.

## Platforms and packages

Windows x64 and ARM64 (user ZIP and separate QA ZIP); macOS Apple Silicon ARM64 (DMG and ZIP). The approved rolling three-year macOS policy targets macOS 15 or later at this release date. Support targets are not an exhaustive list of tested OS versions.

Download the matching user package and its SHA-256 file. Compare the checksum before running: on Windows PowerShell use `Get-FileHash -Algorithm SHA256 <file>`; on macOS use `shasum -a 256 <file>` (replace <file> with the downloaded filename). The separate QA ZIP is not needed for normal Windows use.

## Qualification and limits

The published release workflow and CodeQL succeeded; the publisher reported successful predecessor preservation. The 024_41 exact candidate passed 23/23 nonpublication jobs. The independent 025 review reported GO, with no new Critical or High defects within the reviewed scope. The historical 024_37 original-input replay reported 76/76 scoped results and the cumulative numerical ledger reported 570/570 scoped IDs (one revised Eye criterion); inherited evidence is not a fresh replay on the published executable. MEM-05R was accepted through scoped inherited quantitative evidence plus lifecycle/change-impact verification, not a universal leak-free claim. The risk-based source review is not an exhaustive semantic audit.

No certification of IEEE PHY compliance, measured BER, real-product measurement correlation, all spreadsheet applications, universal security, or physical GPU/display/DPI/multi-monitor operation is implied. Physical desktop validation is outside the approved automated gate. SParamView is an engineering reference tool; independently verify important decisions.

## Documentation correction after publication

The original tagged documents and standalone guide/README assets contained stale pre-publication wording. The corrected [English guide](USER_GUIDE_EN.md), [Korean guide](USER_GUIDE_KO.md), [README_FIRST](../README_FIRST.txt), and [documentation index](README.md) on main supersede those texts for current usage. Historical screenshots retain their real capture versions. The original tag, executable packages, asset IDs, checksums and qualification receipt are preserved; this documentation correction is not a new executable release.

[Revision history](Revision_History.md) · [Cache policy](Temporary_Cache_Cleanup.md) · [Third-party notices](../third_party/NOTICE.txt) · [Qualification tracking](https://github.com/july-rust/SParamView-Public/issues/143).
