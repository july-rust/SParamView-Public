# SParamView v1.4.5 — release candidate (unreleased)

Status: candidate preparation only. The current official release remains [v1.4.4](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.4). Do not treat this document as a release receipt or a publication approval.

## Candidate scope

- File and export preservation on failure; stronger cache ownership, permissions and integrity checks.
- Scoped Touchstone, mapping and analysis correctness remediation, including ICN integration and Eye validation; COM remains deferred.
- User guide and workflow clarification, multilingual interface and native package qualification work.
- Qt 6.8.5 candidate security/runtime qualification; final versioned package evidence remains required.
- Target platforms: Windows x64, Windows ARM64 and Apple Silicon macOS 15 or later under the approved rolling three-year support policy (as of 2026-12-08).

## Limits and qualification

The 024_37 original-input replay reported 76/76 scoped results and the cumulative numerical ledger reported 570/570 scoped IDs (one revised Eye criterion); this is not a new replay of the version-bumped candidate. The 024_40 risk-based review and previous evidence must be reconciled against the final candidate. No certification of IEEE PHY compliance, measured BER, full semantic audit, real GPU/display/DPI/multi-monitor operation, or final release readiness is implied.

The preceding code candidate `fbeee782ef691977376c2c953ff683f52f414111` passed five pull-request workflows and 23 nonpublication jobs, with publication skipped. New versioned package builds, final gate reconciliation, independent Work-mode review and user release approval are still required.

[Candidate CI](https://github.com/july-rust/SParamView-Public/pull/142) · [Qualification tracking](https://github.com/july-rust/SParamView-Public/issues/143) · [User guide](USER_GUIDE_EN.md) · [한국어 설명서](USER_GUIDE_KO.md) · [Cache policy](Temporary_Cache_Cleanup.md).

[Official downloads and checksums (only after verified publication)](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.5).
