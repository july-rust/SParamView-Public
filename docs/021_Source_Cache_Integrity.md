# 021 — Source & cache integrity candidate

Baseline: aa7d2de3a0443ca6f5ec9caa0e9d29a8988d1e61 (020 merged).
Scope: APP-03, APP-04, NET-01 and CI #695. The official v1.4.3 assets and tag must remain immutable.

## Candidate implementation

- Every explicit cache open hashes the original byte stream with SHA-256. Size, mtime and the sampled fingerprint remain preliminary checks only. Import compares the scanner digest and a subsequent source digest before publishing. Previously opened revisions retain their pinned cache file object.
- SICACH8 retains the 512-byte header and frequency/complex payload order. Each tile appends a 64-bit checksum for its frequency slice and each complex trace slice. FNV-1a checksums bind slices to their absolute file offsets; the header, metadata and entire payload also have independent checksums. This detects accidental corruption, not authenticated or deliberate modification with recalculated checksums.
- Old formats, invalid headers and failed payload checks are rebuilt from a verified original. Staging uses the 020 private directory ownership and cache-specific atomic replacement. Reads use bounded positional buffers instead of exposing a live mapping, so an external truncation fails through ordinary I/O errors. Cache metadata and data are checked on open; requested slices are rechecked before consumption.
- Source changes while hashing cannot be made impossible on an externally writable filesystem. The checks establish the identity of the bytes read and compare source/parser digests; they do not constitute a filesystem snapshot or an adversarial write lock. A validated prior revision is not a claim about the current path.
- Inclusive dB boundary comparisons normalize only a scale-aware floating-point roundoff window (8 * double epsilon * max(1, abs(value), abs(limit))). Raw dB values remain unchanged; the same rule is used by the summary and heat margin. Zero-magnitude dB remains negative infinity.
- Invalid finite-domain trace inputs are rejected before analysis and export; existing advanced analysis validators remain in place.
- #695: already-published release identity is checked through read-only API calls before packaging or publication. Only a new version or draft proceeds to the existing guarded publisher. Missing or inconsistent published tag identity fails closed. All build and runtime gates remain required.

## Verification status

Implementation candidate only. No completion claim until test logs, required checks and platform results have been reviewed. Reproduce with:

```sh
cmake -S . -B build -DSI_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build -R 'source_cache_integrity_021|audit_021_source_cache_independent|release_publication_safety' --output-on-failure
ctest --test-dir build --output-on-failure
```

The Python CLI oracle independently computes source SHA-256 and verifies CSV samples after injected corruption. C++ regression additionally checks old revision isolation, both dB limit directions and malformed input. The native Windows ARM64 packaged-binary gate includes the C++ regression.

CI #696 on candidate 23262fab89219c167679e44cf7b37c322061d89a passed Linux Release 74/74, Linux ASan/UBSan 74/74, Windows x64 94/94, macOS ARM64 89/89 plus native GUI tests, and native Windows ARM64 packaged regression (including 021). CodeQL #51 and audit 019 file preservation #7 passed. The publication job was skipped on PR, so the actual main-push routing remains to be verified.

The next candidate adds paired same-runner baseline measurements (CSV), all quick-metric boundary cases, invalid reference/settings and a live cache mutation test (POSIX; Windows share-mode protection is checked instead). Explicit new GUI analysis attempts retire old results before calculation; advanced analysis error states clear prior outputs and ILD exports require Valid/Warning status. Failed quick-metric rows are not eligible for normal raw export or result reuse.

Outstanding qualification: review results of the new candidate, actual main-push publication routing, performance/resource measurements and interpretation, original 019 targeted evidence replay, full fault-injection matrix and multilingual diagnostics. ADV-01, EYE-01 and NET-02–05 remain out of scope.

## Original 019 evidence recovery

Recovered the supplied evidence ZIP from the user's Library. SHA-256: `8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9`. The original disposable application and network probe C++ source is reproduced from `application/core_probe.cpp` and `network/probe.cpp`. The Python replay is a targeted adaptation of `application/probe.py` and the DB-BOUND loop of `network/verify.py`: exact 28,000-point source, sample index 6500, mtime-preserving modification, 74-byte truncation, finite sample corruption using header tile count, pinned snapshot and original five decimal DB cases. Replays also preserve 020 application CSV assertions. The replay returns a nonzero exit on any failed assertion and emits a CSV. No customer measurement files, paths, or unrelated evidence are included. This is a scoped replay, not a rerun of all 019 phases or the full parser audit (known out-of-scope failures remain).
