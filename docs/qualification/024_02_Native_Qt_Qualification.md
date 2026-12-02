# 024_02 — Native Qt Runtime, GUI & Performance Qualification

**Disposition: QUALIFICATION INCOMPLETE / RELEASE BLOCKED.** Evidence-only review executed 2026-12-03 KST. No production or test code change, no new native run, no publication, no waiver. Candidate remains version 1.4.4 internally until the planned final release version change.

## Baseline and exact evidence

Official baseline: `7c67adf4dd8e124ae27b109a91ba4338c111be7f`.
Qualified candidate: `2ee097ef67abbae16f096401c3f11163bcfb972a`.
Candidate merge-test checkout: `6e812126d0319fd0164ae51b256346735660d535`. GitHub comparison returned zero changed files between candidate and merge-test checkout.

- [#766 Three-platform](https://github.com/july-rust/SParamView-Public/actions/runs/46871840940): 10/10 nonpublication jobs successful; publish skipped. Windows x64 98/98, Windows ARM64 98/98, macOS 93/93 CTest suites; separate native ARM64 gate and Cocoa integration successful.
- [#14 Native Qt](https://github.com/july-rust/SParamView-Public/actions/runs/46871840532) 4/4, [#122 CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46871840627) 3/3, [#32 source](https://github.com/july-rust/SParamView-Public/actions/runs/46871840744) 5/5, [#75 file preservation](https://github.com/july-rust/SParamView-Public/actions/runs/46871840552) 1/1. Total 23 successful nonpublication jobs.
- [024_01 handoff](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7359279233) retained for security/runtime; not repeated.
- Actual downloaded evidence, SHA256 compared with API/previous pinned digest and ZIP CRC checked:

| Artifact | SHA-256 |
| --- | --- |
| #766 x64 validation 15603710470 | 3c76c9119c868db41130667b7c46d6139cc673d56d25f327c6f91114299f4925 |
| #766 native ARM64 validation 15603600277 | 78b99eb8266b1a65ead0638f369dac60b387a4d1f82ab791abae9271476befcc |
| #766 macOS validation 15601353634 | 4ababe1e43537ceec529213842b12f646fe26b66d82eee4883a5bf7797627aad |
| #765 macOS validation 15595523833 | ef8786f3b51c1906815159b491376c807f6c5f9c01449d83f6f58ce94848953d |
| #766 macOS distribution artifact 15601547011 | c7ea87f7f4c684ed4f6dd430b321e82ac5115a19774c103ec8e6929d70459476 |
| #32 exact tracked source artifact 15599850458 | da006800ad6e2896a5201c9ebbf9362e1c2036e956e18f541cc981e8d23d2ac8 |

Native user package smoke receipts x64 and ARM64 exit 0; macOS ZIP and mounted DMG exits 0/0. Native direct ARM64 build and independent packaged execution are distinct successful jobs. Reused existing 024_01 SDK/runtime integrity evidence. No claim of actual macOS 12 execution or exhaustive physical interaction.

## Independent performance review

Read the six original comparison.json/measurements.csv groups from the four validation artifacts. 168 unique raw rows per group (1,008 total), three trials for each variant/metric, 28 metrics per group (168 comparisons); recomputed every median and ratio, all equal the corresponding stored values. No new native execution in this checkpoint. The adjacent performance CSV retains selected ten metrics per group and all six observed trial values (60 comparison rows); original complete raw records remain in the linked CI artifacts. Windows common-runtime control is a disposable hybrid; Windows as-shipped comparison allows Qt/CRT/compiler differences; macOS is same-runner source build with same Qt kit, not old delivered macOS ZIP comparison. Do not combine these modes as a single isolated Qt effect.

Mac cursor 30 moves: #765 3.558541 -> 4.119166 ms (+15.75%); #766 5.616083 -> 7.854125 ms (+39.85%). #766 absolute increase 2.238042 ms/30, 0.0746014 ms/move average difference. P95 summary (median of three trial P95s) 0.32375 -> 0.705875 ms; median of trial maxima 2.135334 -> 1.820542 ms. Variability is substantial; two runs show aggregate slowdown but individual trials overlap. Corresponding recorded baseline and candidate executable SHA256 values are identical in #765 and #766 respectively (baseline 459e31c5925f17a0b6d9f6167e814d835aed419c4cc83fd46475e5bf2344e35f; candidate 74e30f670d0fe2adca65261702d0c6824c80e6473a915daaf9538ddc5b67b786). These hashes are from receipts; benchmark executables not separately rehashed here. #765->#766 diff only workflow and Windows comparison Python/test; no production change.

GitHub blob comparison baseline and candidate: src/navigation.cpp 6dde8a96edebbf17847d33a4059317578e70ffef; src/app.hpp 5a095ca2189368ff12f8b4d8e5816772d25f90aa; tests/navigation_tests.cpp bc5dc0b8be44a09f94f78ff069b395be9d106542, all byte-identical. Read actual mouseMoveEvent/paintEvent and the benchmark loop: synthetic QMouseEvent + synchronous repaint + time measurement. This is not hardware cursor end-to-end frame latency. Existing benchmark guard requires zero full static graph rebuilds on cursor movement; existing native paired results pass. Same-Qt comparison does not identify Qt upgrade as cause. Exact bottleneck, indirect changes, scheduler/paint/load effects not isolated. No blind optimization, test relaxation, or user-unapproved SLA. Further targeted Cocoa profile or controlled repeated instrumented test required if release gate remains open.

Memory: Windows as-shipped observed OS high-water working set x64 219246592 -> 218415104 bytes; ARM64 184209408 -> 184053760 bytes. Native macOS peak RSS 158072832 -> 158023680 bytes. Benchmarks include 32 revisions, 1000-row result table, multiple synthetic cache fixtures, lifecycle regression tests; peak-only comparisons do not establish leak absence or long-duration repeated lifecycle memory trend. Private original S36P data remains separate.

## GUI and OS scope

Inspected six actual ARM64 workspace screenshots including EN/KO/JA 984x688, graph/advanced and Korean open dialog. Offscreen workspace receipt explicitly marks fullscreen headless skipped; do not mislabel as physical display qualification. Cocoa workspace receipt reports compact three-language PASS and restored fullscreen, requested 1440x900 / actual 1440x656; actual macOS analysis geometry available work areas 1024x681/684. Native navigation and failure receipts substantiate scoped behavior. Actual hardware GPU renderer and complete physical multi-monitor/DPI/loading placement verification remain open.

Actual macOS nested user ZIP SHA256 004dd29dd409ef3f0d1e2954878521499e972b83a1233b1fc03c535cd4ce9de7, CRC passed. Parsed Info.plist and every detected thin arm64 Mach-O in actual ZIP: 13/13 application/Qt framework/plugin binaries CPU_TYPE_ARM64 (0x0100000c), LC_BUILD_VERSION platform macOS, minos 12.0.0; LSMinimumSystemVersion 12.0. Qt official documentation https://doc.qt.io/qt-6.8/macos.html lists macOS 12 or later. Static minimum deployment metadata is not proof of runtime API compatibility. Actual runner macos-15-arm64. A macOS 12 Apple Silicon environment is unavailable in this session; retain BLOCKED physical test, no silent minimum OS increase.

## Closure

See [matrix](024_02_Qualification_Matrix.csv) and [performance](024_02_Native_Performance.csv). PASS: NQ-01,02,07,09,10 (bounded to exact tested candidate). PARTIAL: NQ-03,04,05,06,08. Remaining subtests: actual hardware display/OpenGL and multi-monitor/DPI/loader, targeted native cursor profiling and repeated lifecycle memory trend, physical macOS 12 execution. Release remains blocked, no mandatory gate waived. Other 023 gates (private physical numerical and workload, semantic audit, final docs/legal and exact final release) unchanged. Proceed with independent 024_03 only as a separate scope while preserving blockers, not as a declaration that 024_02 passed. Documentation-only commit records earlier CI, does not claim new exact-tree CI execution. No main merge/tag/version bump.
