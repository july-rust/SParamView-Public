# 024_22 — Native SParamView worker-stack lifecycle and address-indexed retention attribution

**Prepared scope. Execution verdict must come only from the native run and independently reconciled evidence.**

## Objective

Use the 024_21 address-indexed allocation-generation method inside the actual SParamView diagnostic process, and specifically test whether the 024_20 QThreadPool/pthread allocation path represents worker threads that are reused, expire after the configured 30,000 ms idle timeout, leave mapped stack VM regions, or leave ordinary live malloc allocations.

This is an attribution experiment, not a new 120-cycle NQ-06 requalification.

## Exact source and platform

- Repository: july-rust/SParamView-Public
- Candidate: 9307906cba0ba2bcd04051711c8738b6f3a6abc3
- Candidate tree: 76f320f2a7873fda37659ac9839288af401eb479
- Platform: one native macOS ARM64 runner
- SDK: pinned Qt 6.8.5, 35 existing patches, same 024_20 SDK build path
- Build: si_workspace_tests, RelWithDebInfo, diagnostic-only compile macro
- Workload: one actual SParamView application process, 8 warm-up + 20 measured ILD lifecycle cycles
- Idle observation: 15 s, 35 s and 65 s after final reset; then MainWindow/scheduler destruction
- Job cap: 60 minutes; no second workflow or platform rerun

## Instrumentation boundaries

A detached temporary worktree is built from the exact candidate. Only these two files are changed in that temporary worktree:

1. src/gui/analysis/analysis_windows.cpp — compile-time-only worker begin/end, pthread ID, stack bounds, pool active/max/expiry and scheduler destructor trace.
2. tests/workspace_tests.cpp — diagnostic test entrypoint, in-process malloc-zone live-range addresses, current Mach thread IDs, stack VM-region checks and checkpoint handshakes.

The temporary source diff is hashed and retained as evidence. No product source is committed or modified in the repository branch. No PR, main, tag, version or release operation is permitted.

## Measurement points

- Cycle 8, 18 and 28 after reset2.
- 15 s, 35 s and 65 s idle checkpoints after cycle 28.
- Shutdown checkpoint after MainWindow and its analysis manager/scheduler have been destroyed but before QApplication exits.

At each detailed checkpoint collect process memory/thread/FD/widget counters, actual malloc-zone in-use range addresses and sizes, Mach thread identifiers, each observed worker thread's stack bounds and whether its ID remains alive, Mach VM mapping status for both ends of each recorded worker stack, and worker begin/end trace.

At cycle 28, query up to 12 selected live/released malloc addresses with malloc_history PID ADDRESS. Selection is deterministic: persistent addresses across cycles 8/18/28, newly persistent addresses and addresses present at cycle 8 but absent at cycle 28. Preserve raw stdout/stderr for every query.

## Interpretation rules

- A worker thread ID disappearing does not alone prove its stack mapping was unmapped.
- A mapped stack region after thread exit is reported as retained VM mapping, not automatically a leak.
- A malloc address present at multiple snapshots is not assumed to be the same allocation generation; its address-specific history must reconcile.
- Allocation stack frames identify an allocation path, not necessarily the C++ object/reference that retains memory.
- Instrumentation changes allocator behavior and timing; this diagnostic build is not the packaged application binary.
- Twenty measured cycles do not replace the original 120-cycle NQ-06 acceptance protocol.
- Windows ARM64 residual, full MEM-05 and original NQ-06 release gates remain unchanged.

## Expected deliverables

Native toolchain receipt, exact candidate and temporary instrumentation diff, binary/dSYM identity, raw lifecycle rows, worker trace, address-indexed malloc snapshots, address-specific malloc_history outputs, worker thread/stack/VM region lifecycle matrix, SHA-256 manifest and CRC-verified evidence ZIP, and a final report separating PASS/PARTIAL/NOT QUALIFIED.

## Release preservation

Issue #145 and parent gate #143 remain open unless original acceptance criteria are independently satisfied. MEM-05 remains NOT QUALIFIED and NQ-06 retains its prior FAIL/non-PASS disposition until complete evidence supports a change. No product edit, PR merge, main update, tag, version bump or release is authorized.
