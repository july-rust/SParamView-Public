# SParamView v1.4.4

Maintenance release for 020 and 021. This is a new release; the original v1.4.3 tag and assets must remain unchanged.

| Audit ID | Fix |
|---|---|
| CLI-01 | Reject source/output alias; preserve Touchstone. |
| APP-01 | Preserve unrelated sibling temporary files during Raw CSV export. |
| APP-02 | Atomic mapping CSV; preserve prior output on failed write. |
| APP-03 | Full source SHA-256 on ordinary import, even when size and mtime match. |
| APP-04 | SICACH8 header/metadata/payload/slice checks; verified rebuild or fail closed. |
| NET-01 | Inclusive finite dB limits: normalize floating-point roundoff, retain actual violations. |
| CI #695 | Separate existing-release CI from new publication; no asset overwrite. |

Invalid analysis inputs and failed requests cannot present old results as successful new results. Existing open revisions remain snapshots. Legacy caches rebuild; project format is preserved.

## Qualification

Implementation checkpoint `ad9d71022a783ce746680eda953308d17d0499e8` passed [CI #698](https://github.com/july-rust/SParamView-Public/actions/runs/46356477206): Linux Release 75/75, ASan/UBSan 75/75, Windows x64 94/94, macOS ARM64 89/89 plus native GUI, and Windows ARM64 native packaged regression. [CodeQL #53](https://github.com/july-rust/SParamView-Public/actions/runs/46356477145) and [020 audit #9](https://github.com/july-rust/SParamView-Public/actions/runs/46356477158) passed. Original 019 targeted APP-F/APP-X and DB-BOUND replay passed on Linux and sanitizer builds. Exact final versioned source and publication require their own CI gates.

## Performance and limitations

Paired synthetic Linux S36P / 12,000-point, 109 MB source: mean import 2.59 → 4.66 s, reopen 3.03 → 751.66 ms, internal 64-trace read 94.11 → 55.20 ms. Cache size +0.78%; peak RSS similar. Integrity checks remain mandatory. [021 technical record](021_Source_Cache_Integrity.md).

ADV-01 (ICN sparse-grid integration), EYE-01 (Eye aliasing), other parser/release/UI audit follow-ups remain open. Private S36P hardware correlation, exhaustive runtime fault/localization and native Excel interaction not certified. ILD/ICN/Eye are engineering references, not compliance or measured BER. Quick TDR remains Preview; COM deferred. macOS ad-hoc signed, not notarized.

[Official downloads and checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.4) after verified publication. [v1.4.3 final record](Final_Release_1.4.3.md).
