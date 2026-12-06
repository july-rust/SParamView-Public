# 024_21 — Native macOS address-indexed live allocation generation control

<badge>EXECUTION CLOSED / CONTROL QUALIFIED</badge>

**Final method-control verdict: PASS.** The native standalone allocation-generation control executed and its raw evidence was independently reconciled. This is not an SParamView memory-retention verdict and does not close MEM-05 or NQ-06.

## 1. Provenance and execution

- Repository: \`july-rust/SParamView-Public\`
- Isolated branch: \`qualification/02421-address-indexed-allocation\`
- Tested commit: \`5cc56b42983e6ded4c260e54b287e11c268cfa5c\`
- Parent/base: \`9c8bd52e5120593bdc64d14ed97664c8f2c2ff5b\`
- Exact changed-file scope: five 024_21 files only
- Native workflow: [run 47641788986](https://github.com/july-rust/SParamView-Public/actions/runs/47641788986)
- Workflow result: SUCCESS, one native ARM64 job
- Artifact: [024_21 evidence artifact 15984367261](https://github.com/july-rust/SParamView-Public/actions/runs/47641788986/artifacts/15984367261)

The first bootstrap attempt, [run 47641540541](https://github.com/july-rust/SParamView-Public/actions/runs/47641540541), stopped before compilation because the default shallow checkout did not contain \`HEAD^\`. No C control or allocation test ran in that attempt. The workflow was corrected to fetch two commits, and the successful run above verified the exact parent and five-file diff before executing the test. The initial bootstrap failure is not counted as a control-test failure.

## 2. Native toolchain

| Item | Verified value |
|---|---|
| OS | macOS 15.8.2, build 24H232 |
| Runner architecture | Native ARM64 |
| Xcode | 16.4, build 16F6 |
| Apple Clang | 17.0.0 |
| macOS SDK | 15.5 |
| Python | 3.12.10 ARM64 |
| Apple malloc header SHA-256 | \`9d7bc5853ad6c00a335592e17bd432b1517cb96acebe7c28d637b1b6ac271a2a\` |
| Malloc logging | \`MallocStackLoggingNoCompact=1\` only |

The standalone C control compiled with \`-arch arm64 -g -O0 -fno-omit-frame-pointer -Wall -Wextra -Werror\`. The executable and dSYM UUIDs both equal \`F20D50F4-44D2-4E38-84ED-327CEC30A73E\`. The executable SHA-256 is \`50e23dee78bf5ca629ee16eb13e222ae36364e181444633637346a1e33cd5d13\`.

## 3. Address-indexed live-range results

The control process obtained one malloc-zone inventory and reused it for both snapshots. Both zones returned successful introspection status.

| Snapshot | Zones | In-use ranges | Enumerated bytes |
|---|---:|---:|---:|
| First, while retained and generation-2 blocks are live | 2 | 185 | 206,064 B |
| Final, after explicit free of both live markers | 2 | 183 | 9,456 B |

First snapshot address matches:

| Marker | Requested / usable size | In-use matches | Result |
|---|---:|---:|---|
| Retained marker | 131,072 / 131,072 B | 1 | PASS |
| Released marker | 262,144 / already freed | 0 | PASS |
| Reused generation address | 65,536 / 65,536 B | 1 | PASS |

The generation-1 address was returned again by generation 2 on the **first** reuse attempt. The same pointer therefore had a directly observed allocation-generation sequence rather than an assumed reuse.

After explicit free of the retained and generation-2 markers, all three recorded addresses had zero in-use matches. Zone 1 fell from nine ranges / 199,584 B to seven ranges / 2,976 B: exactly two ranges and 196,608 B less, matching the two live markers (131,072 B + 65,536 B). Zone 0 remained at 176 ranges / 6,480 B. This is an exact control reconciliation, not a process-wide memory-footprint comparison.

## 4. Address-specific malloc_history results

Raw address histories were captured while the process was paused at both checkpoints. The parser matched the requested address in each ALLOC/FREE event header and verified the named noinline control function in the corresponding stack.

| Address | First checkpoint | Final checkpoint |
|---|---|---|
| Retained | \`ALLOC retained_marker\` | \`ALLOC retained_marker → FREE retained_release\` |
| Released | \`ALLOC released_marker → FREE released_release\` | Same two events retained |
| Reused address | \`ALLOC generation1_marker → FREE generation1_release → ALLOC generation2_marker\` | Previous three events plus \`FREE generation2_release\` |

The raw output also contains a \`VM_ALLOC\` record for the allocator's backing region. It was preserved but not mistaken for an individual malloc-block ALLOC event. The marker-specific event sequence was parsed separately.

## 5. Independent artifact verification

The downloaded GitHub Actions artifact was checked outside the runner:

- Outer GitHub artifact: 30,838 bytes; SHA-256 \`37742abb03a83c860b5b7b1e2003f64fd6c1d49c2bb4c4d4d24825c9bd3d5ed7\`; ZIP CRC PASS; 31 files.
- Inner evidence ZIP: 16,552 bytes; SHA-256 \`9ac2c7eb51e83a86eb8e0526670d26d58ffe474133056c1d52ff5adeec9310b3\`; ZIP CRC PASS; 29 members.
- Inner SHA-256 manifest: 28 entries; zero missing files; zero hash mismatches.
- All six address-history stdout files, corresponding stderr files, both zone snapshots, toolchain receipt, executable/dSYM and validation receipts are retained.

The artifact receipt and manifest are included in the uploaded evidence. No customer Touchstone or private project data was used.

## 6. Qualification matrix

| ID | Requirement | Verdict | Evidence |
|---|---|---|---|
| 02421-01 | Native ARM64 | PASS | macOS 15.8.2 arm64 runner |
| 02421-02 | Tool/API preflight | PASS | Required tools and SDK malloc header |
| 02421-03 | Live enumeration | PASS | Retained and generation-2 each matched once |
| 02421-04 | Released detection | PASS | Released marker absent; all markers absent after final free |
| 02421-05 | Address-specific history | PASS | Six raw address-history captures |
| 02421-06 | Generation reuse | PASS | Same address reused on attempt 1 |
| 02421-07 | Event ordering | PASS | ALLOC/FREE sequence independently checked |
| 02421-08 | Independent parser | PASS | Raw event, zone totals and marker receipts reconciled |
| 02421-09 | Evidence integrity | PASS | Outer/inner SHA-256, ZIP CRC and 28-member manifest |
| 02421-10 | Scope preservation | PASS | Exact parent, five-file diff, read-only workflow |

## 7. Final disposition and limits

**024_21 execution is CLOSED / CONTROL QUALIFIED.** The tested method can distinguish a known retained allocation, a freed allocation, and two successive allocation generations at one reused address on native macOS ARM64.

This result does not prove who retains an SParamView allocation. It does not attribute application-level object ownership, prove allocator cache boundedness, establish a leak, or qualify Windows ARM64 memory behavior. The next use of this method must target the actual SParamView process and preserve the distinction between allocation stack, live allocation generation, and the object/reference that retains it.

Unchanged gates:

- Issue #145 remains OPEN.
- MEM-05 remains NOT QUALIFIED.
- NQ-06 remains FAIL / non-PASS under the original release gate.
- Issue #143 remains OPEN.
- PR #142 remains Draft / Open / Unmerged.
- main remains \`7c67adf4dd8e124ae27b109a91ba4338c111be7f\`.
- No product source was changed; no main merge, version bump, tag or release was performed.
