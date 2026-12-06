# 024_21 — Native macOS address-indexed live allocation generation control

**Initial state: PREPARED / NOT RUN.** This document is a bounded execution record, not a MEM-05 or NQ-06 qualification receipt.

## Purpose

Validate, on a native macOS ARM64 process independent of Qt and SParamView, that:

1. Apple malloc-zone introspection can enumerate actual in-use ranges.
2. A retained control allocation appears in the live-range enumeration.
3. A released control allocation disappears from the live-range enumeration.
4. Address-specific \`malloc_history\` output preserves allocation and free events.
5. A deliberately freed and same-address reallocated block can be separated into distinct allocation generations by its recorded call stacks.
6. An independent parser reconciles raw events, address identities, zone results and artifact hashes.

This test is a method control only. Allocation call stacks identify where memory was allocated or freed; they do not identify the current object that retains a pointer.

## Provenance and scope

- Repository: \`july-rust/SParamView-Public\`
- Base commit: \`9c8bd52e5120593bdc64d14ed97664c8f2c2ff5b\`
- Parent candidate: \`9307906cba0ba2bcd04051711c8738b6f3a6abc3\`
- Branch: \`qualification/02421-address-indexed-allocation\`
- Native target: macOS ARM64
- Workflow cap: 15 minutes; one native job
- Diagnostic source: standalone C control; no Qt or SParamView build
- Malloc environment: \`MallocStackLoggingNoCompact=1\` only

The workflow has read-only repository permissions. It cannot modify main, PR #142, tags, releases or product source.

## Technical corrections

- \`mach_vm_read_overwrite\` is not required for self-process enumeration; the local memory reader returns the current process address directly.
- \`MallocStackLogging\` is removed from the child environment and is not combined with \`MallocStackLoggingNoCompact\`.
- The zone enumerator callback uses fixed-size static state and performs no dynamic allocation.
- The zone inventory is obtained before the marker allocations and reused for both snapshots.
- Address reuse is attempted at most 256 times. If not observed, the method is NOT QUALIFIED; no reuse is assumed.
- Unknown malloc-history output, missing symbols, unsupported zones, parser ambiguity or evidence mismatch fail closed.

## Controls

| Control | Expected first snapshot | Expected final snapshot |
|---|---|---|
| Retained marker | In use; one matching range | Absent after explicit free |
| Released marker | Absent after explicit free | Absent |
| Generation address | In use as generation 2 | Absent after explicit free |

Expected marker-specific history:

- Retained: ALLOC → FREE
- Released: ALLOC → FREE
- Reused address: generation 1 ALLOC → generation 1 FREE → generation 2 ALLOC → generation 2 FREE

Unrelated historical events at the same address are retained in raw output. Marker events are independently filtered by unique noinline C function names.

## Qualification matrix

The initial matrix is \`NOT_RUN\`. The final execution report must replace each verdict with the actual evidence-based result.

| ID | Requirement | Acceptance |
|---|---|---|
| 02421-01 | Native ARM64 | macOS and arm64 verified |
| 02421-02 | Tool/API preflight | Required tools and SDK header available |
| 02421-03 | Live enumeration | Retained and generation-2 addresses each appear exactly once |
| 02421-04 | Released detection | Released address is absent; all markers absent after final free |
| 02421-05 | Address-specific history | Raw malloc_history output contains the marker stacks |
| 02421-06 | Generation reuse | Same address reused within 256 attempts |
| 02421-07 | Event order | Marker ALLOC/FREE generation order matches expected sequence |
| 02421-08 | Independent parser | Raw output, event blocks, zone totals and marker receipts reconcile |
| 02421-09 | Evidence integrity | Manifest SHA-256 and ZIP CRC/SHA-256 pass |
| 02421-10 | Scope preservation | Exact branch, parent, five-file diff and read-only workflow verified |

## Non-goals and preserved release gates

This test does not:

- inspect the SParamView process;
- prove Qt/macOS allocator boundedness;
- prove the identity of a retaining C++ object;
- qualify the Windows ARM64 residual;
- close MEM-05 or NQ-06;
- authorize a product patch, PR merge, tag, version bump or release.

Issue #145 remains OPEN unless a later, separately authorized investigation supplies the missing application-level evidence. Issue #143 remains the parent release gate. The existing NQ-06 FAIL disposition and v1.4.5 release BLOCKED status are preserved.
