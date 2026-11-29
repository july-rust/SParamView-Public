# SParamView v1.4.3 — final official release / 정식 릴리즈 기록

**Status: PUBLISHED — 2026-11-28 22:06:13 KST (13:06:13 UTC).**
[Official release and downloads](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.3) · [PR #137](https://github.com/july-rust/SParamView-Public/pull/137) · [English guide](USER_GUIDE_EN.md) · [한국어 설명서](USER_GUIDE_KO.md).

## Changes / 변경 사항

- 015/016: Auto Analysis/Auto Preview populates actual resolved Manual settings in ILD, ICN and Eye Diagram; untouched numeric settings retain precision. Stable mapped identities, direction and CSV/PNG provenance are retained. PHY Profile is removed; TX incident voltage is a comparison reference.
- 017: Eye overlay selects up to 64 actual two-UI traces across the full periodic frame, including present adjacent-bit classes and the two height-defining traces; the metrics use the entire frame. FFT, Eye Height and Width formulas remain unchanged. Regression covers late transitions, circular boundaries and limiting traces.
- COM remains deferred. Existing DC/AC checks and deterministic periodic NRZ scope remain. No measured BER, PHY compliance or physical channel correlation claim.

## Final qualification / 최종 검증

| Evidence | Result |
| --- | --- |
| [Candidate CI](https://github.com/july-rust/SParamView-Public/actions/runs/46143996007) and [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46143996005) | PASS |
| [Main release workflow](https://github.com/july-rust/SParamView-Public/actions/runs/46145949787) | PASS — all 10 jobs including publication |
| [Main CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46145949874) | PASS |
| Tag and published target | `36494ea64edd60e4541fc7194ca0ec6e46e3ac7e` |
| Release assets | 11 payloads and 11 SHA-256 sidecars; uploaded, digest present |
| Platforms | Windows x64, Windows ARM64 (native packaged gate), macOS Apple Silicon |

The published workflow validates exact-commit provenance, package hashes and uploaded asset digests before publication. Independent redownload of every release asset was not performed during the documentation closeout. Original S36P exact-final recalculation, hardware/monitor testing, and physical BER/PHY compliance are not established.

[Published validation evidence](https://github.com/july-rust/SParamView-Public/releases/download/v1.4.3/SParamView_v1.4.3_Validation_Evidence.zip) · [Final release status JSON](https://github.com/july-rust/SParamView-Public/releases/download/v1.4.3/SParamView_v1.4.3_Release_Status_FINAL.json).

## Documentation provenance / 문서 근거

[Original release text](Release_1.4.3.md) is the frozen candidate-era text used for GitHub publication; its pending statements describe earlier checkpoints, not the final release state. [Image provenance](images/README.md) distinguishes pre-017 v1.4.3 captures and historical v1.4.2 images. They are illustrative synthetic QA data, not final-commit physical measurements. Current main clarifications do not replace published tag contents, binaries, downloaded guides or checksums. For the latest online explanation, use the main branch guides and [documentation index](README.md).

## 2026-11-29 documentation audit / 문서 점검

All 99 pre-closeout Markdown files were fetched from main and checked for inline relative Markdown/image paths against the Git tree and for the previously reported unsupported `operatorname` macro. No missing local target was found. Two occurrences in the historical COM Joint Tail note were corrected to upright math text without changing formulas. This was a structural scan, not requalification of historical scientific results or external links. Current user guides, README files, revision history, documentation index, cache policy and image provenance were reconciled with the actual release. Third-party license texts and historical evidence are preserved. Published binaries, checksums, guide attachments, original release description and tag are unchanged.
