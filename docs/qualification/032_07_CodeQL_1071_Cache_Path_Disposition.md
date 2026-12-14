# 032_07 — CodeQL #1071 cache path security disposition

Review baseline: `1c01665a27dab0eb541b0658cb0ba369075ddb28` (main, 2026-12-14 KST).
Official v1.4.7: `ef9d747c917f9993d0cf32193d48c555a9d55356`.

## Alert and disposition

[CodeQL #1071](https://github.com/july-rust/SParamView-Public/security/code-scanning/1071), cpp/path-injection, src/cache.cpp:16. Owner-supplied GitHub screenshots on 2026-12-14 show **Open** on main, first detected at baseline commit in three-platform CI #884 (manual C++ build). Direct individual-alert API access is unavailable to this review; the screenshots do not include expanded individual flow traces.

The exact [CodeQL query](https://github.com/github/codeql/blob/ddc0325ff08acb437bfaf503904ab96360fb169a/cpp/ql/src/Security/CWE/CWE-022/TaintedPath.ql) declares warning, security severity 7.5, medium precision. It models user-controlled paths to file-open APIs, including Windows CreateFile variants. It does not establish a product-specific authorization boundary or an actual exploit. The cache.cpp Git blob is identical at v1.4.7 and the review baseline (f6945c9438c6467392576aed03519c44ce8a2723); first detection is not evidence of a newly introduced cache defect.

Engineering disposition: **INTENTIONAL for the documented local, caller-controlled cache workflow**, with the explicit trust boundary below. This is not a false-positive assertion about taint flow, an adversarial-filesystem security certification, or a claim that the GitHub alert is fixed. No alert dismissal is requested. No source change is justified solely by the reported read-only sink in this workflow. Exploitability under an adversarial writable directory remains NOT VERIFIED.

## Source review and trust boundary

- [CLI](../../src/cli.cpp): inspect/benchmark accept an explicit cache directory in argv[3], trace in argv[6]. This is an intentionally selected destination, not an untrusted filename restricted to an application-wide root. Default CLI caches are command-owned temporary directories; POSIX creation uses mode 0700, Windows creation relies on the effective directory ACL. Explicit directories are retained, not recursively removed by the CLI.
- [GUI](../../src/cache_session.hpp) and [project workspace](../../src/window_project.cpp): QStandardPaths CacheLocation, private temporary session/workspace directories, ownership marker, registry lock and live lease. Project load creates a new workspace rather than restoring an arbitrary cache path. Cleanup is ownership-scoped. See [cleanup policy](../Temporary_Cache_Cleanup.md).
- [Cache](../../src/cache.cpp): target basename is a hexadecimal hash of the normalized absolute source pathname plus .sicache, not the raw CLI filename. Existing candidate reads are read-only; the POSIX open and Windows CreateFileW pin file handles. Windows excludes FILE_SHARE_WRITE, while POSIX allows external mutation and validates subsequent slices. The per-target mutex is process-local.
- [Output guard](../../src/core_common.cpp): requireSafeOutput rejects final-component links (including dangling links), nonregular existing targets, canonical source aliases and equivalent file identities; Windows includes case-insensitive path comparison. Parent links are resolved for identity, not prohibited. The guard is invoked before candidate access and before atomic publication. It does not establish atomic authorization of the path and handle.
- SICACH8 validates header structure/checksum, source path, size, mtime, fingerprint and full SHA-256, metadata checksum, complete payload checksum, and later slices. Invalid caches rebuild via owned staging and atomic replacement from a verified source. See [021 integrity policy](../021_Source_Cache_Integrity.md): checksums detect accidental corruption, not deliberate modifications with recomputed checksums, and source checks are not an adversarial write lock.
- Operational boundary for this disposition: ordinary desktop/CLI execution under the caller's own account; a dedicated cache directory and parent path controlled by that account, with no unrelated data stored under generated cache names. Do not delegate path selection to untrusted remote callers, use an adversary-writable shared cache, or run elevated on behalf of less-trusted users. This is an engineering usage constraint, not a newly implemented ACL/ownership enforcement feature.
- Residual risks outside this boundary: pathname check/open and check/replace races, parent-directory substitutions, maliciously forged cache data, and replacement of an unrelated regular file occupying a generated cache filename. Neither canonicalization nor noncryptographic checksums eliminate these risks. No adversarial race or malicious-cache test was executed for this review. If such environments become supported, require a separate threat-model review and handle/directory-level hardening and qualification rather than suppressing this alert.

## Reused exact-source qualification

[Main push CI #884](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729), same baseline SHA:
- [Linux Release and ASan/UBSan](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151024258778): 78/78 each.
- [Windows x64](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151026590762): 98/98.
- [macOS ARM64](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151026590803): 93/93.
- [Native Windows ARM64 packaged gate](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151040002364): success; log explicitly reports PASS 020, PASS 021, cancellation and parallel import.

The Linux, Windows x64 and macOS logs explicitly pass audit_019_file_preservation, file_preservation_020_core, source_cache_integrity_021, audit_021_source_cache_independent, cli_session_cache_cleanup and hardening_cancel_reopen. Native GUI suites on Windows x64 and macOS also pass session_cache_lifecycle and multi_process_cache_isolation. Synthetic temporary fixtures cover creation/reuse, caller-managed directory retention, source change detection, header/metadata/payload corruption, bounded read failure and cancellation/cleanup. These tests are not proof against an adversarial directory race.

[Release CodeQL C++ job](https://github.com/july-rust/SParamView-Public/actions/runs/49096362729/job/151024258863) successfully performed build-based extraction and analysis; raw SARIF reports 34 cpp/path-injection results. Successful analysis is not zero alerts. [CodeQL Advanced](https://github.com/july-rust/SParamView-Public/actions/runs/49096362670) also succeeded. No new source scan is claimed for this documentation-only review.

## Change and release constraints

Documentation only; reuse the existing single-platform documentation gate without changing CI or CodeQL coverage. No product/test/format/algorithm modifications, alert suppression or dismissal. Existing v1.4.7 tag and published assets remain untouched; no v1.4.8 publication. PR and post-merge verification must be recorded independently of this source review.
