# 024_22 — Native SParamView worker-stack lifecycle and address-indexed retention attribution

**Status: PREPARED / NOT RUN.** No technical verdict is asserted in this initial document.

## Purpose

This bounded macOS ARM64 experiment applies the 024_21 address-indexed allocation-generation method to the actual SParamView diagnostic process. It focuses on the QThreadPool/pthread allocation path isolated by 024_20 and tests worker-thread reuse, idle expiry, stack VM mapping lifecycle and selected live malloc address histories.

## Provenance

- Candidate: 9307906cba0ba2bcd04051711c8738b6f3a6abc3
- Candidate tree: 76f320f2a7873fda37659ac9839288af401eb479
- Parent diagnostic method: 024_21, address-indexed allocation-generation control
- Target: native macOS ARM64, pinned Qt 6.8.5
- Workload: one diagnostic process, 8 warm-up + 20 measured ILD cycles
- Idle checkpoints: 15 s, 35 s, 65 s; plus post-MainWindow shutdown
- Temporary instrumentation: only analysis_windows.cpp and generated workspace_tests.cpp in a detached worktree; no repository product source change

## Interpretation constraints

Thread termination, VM stack unmapping, allocator reuse and C++ object ownership are separate facts. A malloc history stack is not proof of the current retaining reference. This diagnostic does not replace the 120-cycle NQ-06 acceptance protocol or requalify Windows ARM64.

## Initial qualification matrix

See 024_22_Qualification_Matrix.csv. All execution verdicts begin as NOT_RUN. MEM-05 remains NOT QUALIFIED, NQ-06 retains FAIL/non-PASS, and v1.4.5 remains BLOCKED until the original acceptance criteria are met.
