# 032_13 GUI responsiveness qualification — final automated qualification and limitations

Baseline: ad56771e31b447ed8a73e16f5f0672401142b0e2; main CI 49412943278, CodeQL 49412943261, PR 164. Existing artifacts 16822758826 (x64), 16823313884 (native ARM64), 16825305949 (Cocoa). Existing graph heartbeat 6/7/12 ms respectively; ARM64 graph result is offscreen. Windows ordinary launches 5/5 and 2/2 succeeded; macOS package self-test and exposed-window coverage are not ordinary-launch timing.

Initial measurement candidate: bounded 5 ms precise Qt heartbeat with explicit initial and terminal gap, queued-dispatch proxy and wall-clock work duration. Each measured stage logs 032_13_GUI with platform, sample count, result and scripted-modal flag. A queued callback is not physical user input. No elapsed-work 200 ms limit; only event-loop gap and dispatch. Scripted dialogs have automated responses and their work time includes dialog handling and settle padding; not human wait. Fail if dispatch is missing or either responsiveness metric exceeds 200 ms. Do not infer cause from a single overrun; inspect repeat results and runner conditions.

Existing numerical, cancellation, export, cache and window assertions retained. Additional coverage of actual Auto/Manual calculations, FFT/Samples/UI sweep, CSV and PNG separately, protected-output failures, fixture cancellation and window close, TDR calculation, scripted batch open/mapping cancellation, real maximum Eye and synthetic S36P import task cancellation after task dispatch, New and clean Exit. Cancellation after dispatch does not prove a particular internal parser/FFT phase was reached. Existing navigation zoom maximum is now gated. The initial measurement commit had no product changes. The subsequent remediation is restricted to Eye CSV numeric-row serialization; no algorithm, version or release changes.

Historical initial candidate limitations: physical input latency; ordinary macOS launch/first input timing; native ARM64 on-screen navigation timing; cancellation at a specifically observed internal parsing/FFT phase; representative large private measured files; all graph interactions individually timed. Candidate and main qualification must be verified against actual CI logs; do not claim full 032_13 completion solely from this document.


## 032_13 measured failure and focused remediation

Run 49425984206 (a2c23389): Windows x64 offscreen 212.050 ms (65536/32) and 232.736 ms (65536/128); Windows ARM64 build-job offscreen 201.994 ms (65536/128); macOS Cocoa 74.802 ms (65536/128). Both Windows CTest jobs failed only channel_analysis_window_lifecycle; 94/94 macOS tests passed. CodeQL 49425984090 succeeded. These are actual synchronous CSV call delays, not Eye computation delays. Native ARM64 packaged gate was skipped. Initial PR review covered ca0e2f02 only.

Eye CSV numeric rows now use bounded 64 KiB ASCII batches, Windows std::to_chars general precision 17, reused phase strings, and the unchanged ProtectedSaveFile open/commit checks. Metadata is unchanged. Failure leaves the atomic output uncommitted. Optional SPARAMVIEW_EYE_CSV_TIMING reports row and commit time. Independent maximum-grid tests read every waveform and overlay row against Core values and retain all metadata/source protection assertions. This remains a synchronous performance optimization, not a guarantee for arbitrary slow storage. The 200 ms gate is unchanged; Windows requalification was required before merging and is documented below. If latency persists, investigate async export rather than weakening the gate.

## Final qualification — 2026-12-15

PR #165 merged at e41924aeab0657c8a621073fde205292f0e9dd2e (product qualification baseline). Candidate f5b85b9bdc93562a53ff7bcb789e4894299780c7: CI 49438442113 and CodeQL 49438442212 succeeded; exact-head Codex review completed without findings. Main CI 49448408801 and CodeQL 49448408862 succeeded, including both Windows builds, macOS Cocoa, native ARM64 packaged-binary gate, and release consistency. Publication job 152242547087 took the CI-only existing-release path; v1.4.7 tag/assets untouched. No numerical algorithm or version change. Alert #1126 (test-only exact decimal round-trip comparison) disposition is recorded in PR #165 discussion r4923447280; no dismissal/query suppression. The independent Core value comparison uses a scaled tolerance; round-trip comparison does not prove original writer bit identity.

Focused qualification reused the exact main build artifacts from run 49448408801, rather than rebuilding. Isolated branch audit/032_13-native-evidence commit 5c10f7a6306501c7564e16a24ebf4e4bc7a60ed0, run 49457108149: all three jobs succeeded. The workflow is evidence-only, not a release workflow and not merged into main.

| Evidence | Job | Artifact | Platform / count | Maximum GUI heartbeat gap |
| --- | --- | --- | --- | ---: |
| Focused x64 | 152244772708 | 16840314064 | Windows QPA, 64 stages | 122.737 ms |
| Focused ARM64 | 152244772439 | 16840289037 | Native ARM64 Windows QPA, 73 stages | 145.698 ms |
| Main macOS | 152218651584 | 16838074102 | Cocoa, 73 stages | 148.558 ms |
| Main ARM64 packaged | 152241758156 | 16840960155 | Native ARM64 offscreen, 73 stages | 109.164 ms |
| Focused macOS launch | 152244772839 | 16840876319 | Ordinary process launch, 3 trials | AX dispatch max 172.854 ms |

Every actual logged stage in these four GUI measurement sets passed the unchanged 200 ms heartbeat and queued-dispatch gate. The x64 focused run covers analysis/exports/lifecycle; other x64 coverage uses main CI and native navigation. Windows native QPA is not evidence of physical monitor/input-device latency.

| Maximum-grid export | x64 Windows QPA | ARM64 Windows QPA | macOS Cocoa |
| --- | ---: | ---: | ---: |
| CSV 65536 / 32 | 96.7188 ms | 118.990 ms | 62.0478 ms |
| CSV 65536 / 128 | 97.4362 ms | 145.698 ms | 64.0106 ms |
| PNG 65536 / 128 | 122.737 ms | 120.986 ms | 106.540 ms |

Compared to the failed baseline, the original Windows CSV latency defect is resolved in both native-QPA test environments and in the full main CI. Different runners/QPA and load mean these are not controlled speedup measurements. The synchronous writer is not a guarantee against arbitrary disk delays.

Ordinary startup/exit: Windows x64 artifact 16839763052 (5/5 visible-responsive, startup 922/515/500/516/516 ms, shutdown 63/47/62/78/47 ms); native ARM64 artifact 16840960155 (2/2, startup 453/218 ms, shutdown 63/47 ms), exit 0 for all. WM_NULL responsiveness is a proxy, not physical input. macOS ordinary launch artifact 16840876319 (no selftest arguments, 3/3 visible windows and graceful exit 0): visible 1449.544/570.551/562.865 ms, AX-ready since launch 1622.438/583.714/570.782 ms, focused-window accessibility query 172.854/13.161/7.911 ms, quit 100.229/55.395/49.484 ms; all AX queries were successful. Overall startup time is separate from GUI response latency. Native ARM64 navigation heartbeat 6 ms (job 152244772439). Windows x64 native navigation main artifact 16839763052 heartbeat 7 ms; macOS main navigation heartbeat 13 ms. Synthetic S36P 1025-point cache cold/warm x64 333.4967/53.4311 ms, ARM64 offscreen 322.6262/52.166 ms, independent of GUI responsiveness. The synthetic S36P 2049-point import cancellation test verifies actual dispatched task cancellation and unchanged source, but not a specified internal parsing phase.

### Disposition

Automated product remediation, regression, independent review, merge, main CI/CodeQL, supplemental native evidence and ordinary launch qualification: **COMPLETE / PASS for measured scope**. No known outstanding defect from the measured 032_13 scope. Do not repeat full CI solely to update this document.

Explicit NOT TESTED / not a PASS: physical keyboard/mouse-to-pixel latency on end-user hardware, individually timed pan/resize/graph switch in every environment, cancellation at an observed internal parser/FFT phase (dispatch-level cancellation is tested), representative private measured large Touchstone files unavailable to this qualification (synthetic large multiport tests are qualified), exhaustive real-world disk/monitor/DPI combinations. These are coverage limits, not demonstrated defects. Record them as field qualification limitations, not as silently passed tests or an assertion of universal 200 ms latency. Full end-user physical qualification is not established by this report. No new release.
