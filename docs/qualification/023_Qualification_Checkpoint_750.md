# 023 — CI #750 and outstanding release gates

**RELEASE BLOCKED.** Application candidate 3b3daf3ea38c3e95cdb18aa78ed937b695e6adc5. All ten nonpublication CI #750 jobs passed; publisher skipped. CodeQL #105 and file preservation #59 succeeded. Source & Qt audit #16 failed solely on separate Qt 6.8.5 feasibility job; four historical audit jobs succeeded.

Actual artifact 15466813058 SHA-256 5b1e5a23ba16d564d604802b11f47d74302854234b2089b96e12478831d0b5ed and ZIP CRC independently verified. 7 exact forward applications plus 3 context-adjusted applications, 6 reverse-context matches needing review, 2 unresolved conflicts. Previously adjusted QDom and SVG destructor patches passed full trial application and exact target file hash checks. CVE-2026-8168 part 0003 now also applies. No runtime build or CVE closure inferred.

Remaining conflicts: CVE-2025-3512 and CVE-2026-8168 part 0001. Actual official Qt 6.8.5 qtsvg source at 8a5de5f011591918891e506244725347aa9c1ab4 reviewed: qsvgstyle_p.h and qsvgnode.cpp ownership rules, qsvghandler.cpp parsing and temporary-node lifetimes. A simple context replacement of the paint-style member type cannot establish safe lifetimes for unresolved style references. No forced patch or waiver. Full upstream-compatible remediation and regression review required. Official 6.8.5 LGPL source availability does not establish 6.8.9 commercial SDK access or license eligibility. See https://lists.qt-project.org/pipermail/announce/2026-October/000659.html and https://wiki.qt.io/List_of_known_vulnerabilities_in_Qt_products.

## Independent outstanding performance item

Added native Windows child-process working-set counter capture to the existing paired native benchmark without modifying the frozen C++ benchmark harness or production application. Uses Windows GetProcessMemoryInfo / PROCESS_MEMORY_COUNTERS.PeakWorkingSetSize with pointer-width SIZE_T values, preserves isolated execution and timeout, records successful queries and whether post-exit sampling succeeded. Label is observed high-water value, not guaranteed exact lifetime peak if post-exit query unavailable. Baseline and candidate use identical sampling and three alternating paired trials on Windows x64 and ARM64. No arbitrary acceptance threshold; real private-file workload remains separate. Native execution and result verification pending. Official API references: https://learn.microsoft.com/en-us/windows/win32/api/psapi/nf-psapi-getprocessmemoryinfo and https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters.

## Nonwaivable remaining gates

- Original private S36P metadata located; raw-byte access denied in current environment, original 019 evidence ZIP already recovered and hash-verified. No synthetic substitute. Physical 76 original IDs blocked.
- SEC-01 remains open; actual patched runtime, dependency/license inventory, complete advisory review and three-platform qualification are mandatory.
- Full source semantic audit, actual native ARM64 direct build and deploy, actual private workload/Excel/native performance, final documentation and screenshots, exact final version/package verification remain incomplete. Existing paired synthetic benchmark PASS is descriptive only.
- Do not produce final receipt, bump version, merge main, tag or publish until exact 27 defects, two limitations and 11 mandatory publisher gates are qualified. Preserve all historical releases.

Source: https://github.com/july-rust/SParamView-Public/actions/runs/46608011057 ; https://github.com/july-rust/SParamView-Public/actions/runs/46608011119/artifacts/15466813058 .
