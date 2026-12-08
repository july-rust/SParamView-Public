# 024_37 — Private S36P numerical validation status
Date: 2026-12-08 KST
Disposition: CLOSED — EXTERNAL ACCESS BLOCKED (bounded execution closed; qualification incomplete)
Candidate: `1b8432b558713537a2acbeccdf1f4ee78d97a542`. Main: `7c67adf4dd8e124ae27b109a91ba4338c111be7f`. PR #142 remains draft/open/unmerged at initial check.

## Verified recovery
- Library metadata enumeration identified the original private A/B files and two additional copies of each, with lengths consistent with earlier records. Metadata is not original-byte verification.
- Recovered the separate native Library copy of the original 019 reference ZIP (3,577,378 bytes). Container SHA-256 exactly matches the runner's pinned archive value `8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9`; ZIP CRC check passed; 241 members.
- The recovered ZIP includes the original 647-row combined qualification ledger, 570-row numerical matrix, 430-row source coverage matrix and 20-row issue register. These are historical reference artifacts, not current semantic audit completion.
- Original physical CSV contains 76 unique IDs and 76 historical PASS results. Sorted-ID SHA-256 (newline-terminated) matches pinned `9c6488c5cbb30663c737709fa94bf21f65e5806296777f24ea8eb876bebaec4f`.
- Git blob digests independently computed from the archived probe.cpp and reference.py exactly match the two GitHub candidate files (2/2); unchanged oracle and pinned original expected input identities are available in the private archive.

## Access boundary
1. Native Library raw-byte materialization: six file records (original pair and two additional pairs) all rejected with "This Project file does not have an authorized raw-byte materialization path." The separate native Library reference ZIP did materialize. The current conversation has no mounted input attachments.
2. Targeted connected-mail attachment lookup for the original names / archive returned no matches. No private mail content was published.
Prior Dropbox metadata/download authorization is recorded in 024_35/36; the prior DNS-failing byte-transfer method was not repeated. No original S36P bytes were obtained, so SHA-256, parser/data checks, fresh build and physical replay were not executed. No synthetic substitution or changed criteria.

## Numerical and release disposition
- Current private replay: 0/76 executed; 76 NOT RUN (access BLOCKED); 0 current PASS and 0 observed FAIL. Historical PASS is not current evidence.
- Prior 024_36 current-candidate scoped nonprivate evidence retained: 494/570 (493 original criteria and one revised Eye criterion). The two private-dependent gates remain BLOCKED. Recovery of the original ledger does not close the full source audit.
- No new confirmed product defect, no product source change, no new CI run, no merge/tag/release, no gate waiver. The eleven gate verdicts from 024_36 remain unchanged. No publication receipt issued.
- Remaining prerequisite for private replay: authorized original A/B bytes on a trusted private runtime with access to the exact candidate checkout and recovered reference archive. Then run the unchanged tests/audit022/physical/run_local.py with the exact candidate SHA; keep sensitive data private. No repeated upload request and no automatic next numbered task.
- Public evidence contains only non-sensitive status and anonymized test identifiers. Raw archive, source inputs, private paths, file hashes, and numerical values are not published.
