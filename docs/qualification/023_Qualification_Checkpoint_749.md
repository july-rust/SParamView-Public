# 023 — CI #749 / exact Qt 6.8.5 conflict review

**RELEASE BLOCKED.** Validated application candidate 384a4426363992a2f35e4df0eef7517e6d86e45e; all ten nonpublication jobs in CI #749 success, publisher skipped; CodeQL #104 and file preservation #58 success. Source/Qt #15: four historical evidence jobs passed, separate SEC-01 diagnostic failed. No changed runtime.

Actual artifact 15464486471 from source/Qt #15, SHA-256 489bf4d0f476785cd8d2cf351aef72276c7a735caf445a2803a19110e78029a1, CRC verified. All eighteen official patch hashes match #748. 6 applied, 6 reverse-context matches requiring review, 6 failed. Official source identity recorded and now pinned: qtbase feb9556bde250306b5a1157aaccb76106844909e / tree dd949afb236e85a6659edd65cfa3af10dd98c7df; qtsvg 8a5de5f011591918891e506244725347aa9c1ab4 / tree c9c5afce6bdf5123b4b0abfc9fad3e167480d9c0.

## Actual review of failed source contexts

- CVE-2025-3512: source has splitFrontMatter, LF/CRLF marker and bounded substring handling corresponding to upstream fix. Source uses correct CRLF escape rather than typo in published patch. Test fixtures differ (yaml-crlf.md absent; existing malformed fixture rows present). Partial source review only; no CVE closure; keep unresolved.
- CVE-2026-19248: 6.8.5 destructor additionally resets first/last to nullptr. Preserve those exact lines as context while applying original iterative destruction hunk. Local git apply --recount --check and apply on the exact conflict file passed. Before SHA 71bb5e2883070ba248cae20998209e0f8d2380725bb007c89971ea4f55b64feb; after c3a8d2ccaa7d1e827f291caec044dc0d287ec8b984e572b990cb062fb5b8797f.
- CVE-2026-82292: preserve existing unique_ptr release in 6.8.5. Adjust only trailing context; all three original null checks retained. Local check and apply on exact conflict file passed. Before 39759e32ad6d65dbc85864f18fa3bef693db90570fc0137918d103e1252fcf4c; after 74555ea784fcea43ea575f04271d4b0083a034b683462345e52d0a1e3baf280e.
- CVE-2026-8168 part 0002: 6.8.5 destructor is an empty body instead of '= default'. Retain existing braces as context, add original body, other upstream hunks unchanged. Local check and apply on exact conflict file passed. Before 5454c504101d18beefdd66efbebfb6663c9d6c75754e09c6592e755e36915027; after ff0b95142ea55e86272d0da909dc125a374de5c34bd25b94a2e6087b97843520.
- Part 0003 depends on part 0002; rerun original exact patch after 0002. No local full-source result.
- Part 0001 requires separate prerequisite analysis: 6.8.5 qsvgstyle_p.h uses raw style pointer where upstream context expects QSvgRefCounter. Do not simply change context and assume lifetime safety. No adjustment performed.

New diagnostic applies only exact reviewed adaptations with pinned source pre/post hashes, preserves all other upstream hunks and test additions, checks whole patch before applying, retains adjusted patch hashes and results. No force, no rejected-hunk skipping. Failure remains failure. Local source file checks are not full Qt build/regression results. No OS policy change or final SEC-01 PASS.

Private S36P raw-byte access remains unavailable, 76 physical assertions not executed. All other incomplete mandatory gates retained. Original 019 evidence recovered previously. No main merge, tag, version bump, or release.

Sources: [CI #749](https://github.com/july-rust/SParamView-Public/actions/runs/46602218140), [SEC-01 trial job](https://github.com/july-rust/SParamView-Public/actions/runs/46602217954/job/142486051271), [trial artifact](https://github.com/july-rust/SParamView-Public/actions/runs/46602217954/artifacts/15464486471), official Qt 6.8.5 LGPL source tag.
