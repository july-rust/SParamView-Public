# 024_37 — Private S36P numerical validation completed
Date: 2026-12-08 KST
Disposition: COMPLETE — NUMERICAL QUALIFICATION PASS (scoped original physical oracle replay); official release remains blocked pending other mandatory gates.
Candidate: `1b8432b558713537a2acbeccdf1f4ee78d97a542`. Previous blocked checkpoint preserved in commit c724ea7e30896d92058675fb9d8824363d718983.

## Identity and provenance
- Both newly supplied private original S36P files matched pinned 019 SHA-256 exactly before and after execution; both 36-port, 1677 points, nine differential channels, RI/50 ohm. No private input hash, filename or trace is published.
- Original reference archive pinned SHA-256 8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9 and CRC verified. Both oracle files byte-identical to original archive.
- [Exact candidate CI source artifact](https://github.com/july-rust/SParamView-Public/actions/runs/48015094069/artifacts/16146913042), outer SHA-256 f01794c6a546b7ee576d79d9205dc34fb4de2a074b597c7003425878382aa737 matches API; outer and inner CRC PASS; inner source SHA-256 1c45f1e8dbac9d69ea67eedde973c03ad7ac40f75c786fcdd88bd360026aa7a7 matches manifest; commit.txt and git archive comment both identify exact candidate.
- Direct git checkout was unavailable due DNS. Fresh CMake Release build from verified candidate source archive (GUI OFF, sanitizer OFF) and unchanged original reference.py invoked directly in private workspace. Equivalent input/archive/oracle/probe identity and ID-set checks executed separately; formal run_local.py clean-checkout wrapper itself NOT RUN. No fabricated wrapper receipt. This is numerical evidence, not final publication qualification.
- Fresh probe SHA-256 476c31cbd17f6f9bd4f5cfde0cb406682ef947a462795ee046e6298631ca530b stable before/after replay.

## Results
- 76/76 PASS, 38/38 each A/B, no failures. Exact unique sorted original ID set SHA-256 9c6488c5cbb30663c737709fa94bf21f65e5806296777f24ea8eb876bebaec4f. Input identity, points and channels matched original summary.
- Two hash, two mapping, 36 frequency and 36 complex Sdd assertions PASS; frequency error zero, Sdd maximum error 4.577566798522237e-16 vs tolerance 2e-12. No new defect, no source changes or criteria changes. Raw numerical values/traces not published; only non-sensitive verdicts and aggregate numerical error retained.
- Historical current-candidate 494 nonprivate scoped IDs plus 76 current private IDs: 570/570 scoped PASS (569 original criteria, one revised Eye criterion). This is not independent physical validation of every analysis type. Restored original ledger remains historical evidence, not full source audit.
- Private source-data access blocker removed for this replay. Formal release receipt and remaining gates not qualified; wrapper procedural distinction remains documented. No main merge, version bump, tag, new CI requested or publication.

## Cleanup
Both newly supplied mounted originals unlinked; private working directory including snapshots, logs, raw numerical CSV, temporary files and build removed. Recursive sandbox check found zero S36P files. No private file transmitted to public GitHub/CI. Attempt to delete the two automatically registered Project Library entries rejected by project_library_mutation_unsupported; user must remove the uploaded attachment records through Project UI if desired. Older copies and Dropbox sources not modified. Reference archive remains as pre-existing qualification material.
