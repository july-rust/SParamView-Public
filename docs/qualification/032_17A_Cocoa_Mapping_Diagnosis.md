# 032_17A — Cocoa batch mapping diagnosis (open)

Historical original failure: [run 49734090793, macOS job 153210955254](https://github.com/july-rust/SParamView-Public/actions/runs/49734090793/job/153210955254), heartbeat 200.565 ms. Original head 42be710879173fe75f6e52b77d76c330d8a5bdc4, tree b3a26ed979d9c3d6266652bd88c704511b1ef2c3.

Diagnostic head 8022b5c8ceeb4e8a34e9cb7853e35c0b21a53931, tree e3a39f21a6d936f710455a8fde78122576669af0. [Run 49747146868](https://github.com/july-rust/SParamView-Public/actions/runs/49747146868), [macOS job 153253199154](https://github.com/july-rust/SParamView-Public/actions/runs/49747146868/job/153253199154), [artifact 16976822533](https://github.com/july-rust/SParamView-Public/actions/runs/49747146868/artifacts/16976822533).

Original isolated same-binary trials (heartbeat/dispatch ms): 151.875/113.483 PASS; 256.826/214.327 FAIL; 854.983/255.055 FAIL. Diagnostic same-binary focused trials: 118.590/91.0278; 134.959/109.665; 161.952/117.019; 143.538/102.370; 136.430/110.109, all PASS. Traced trial 148.951/112.643 PASS, 155 spans and zero drops. Cancellation traced 128.204/98.0706, 58 spans and zero drops. No product mapping behavior changed between these binaries; passing reruns are not a root-cause fix.

## Traced stage evidence

| Stage | Count | Maximum ms | Total ms |
|---|---:|---:|---:|
| Signal dialog construction | 4 | 1.266 | 4.287 |
| Mapping dialog construction | 4 | 7.895 | 22.150 |
| Dialog geometry | 8 | 10.472 | 48.434 |
| Scripted signal dialog response | 4 | 63.315 | 135.518 |
| Mapping approval | 3 | 45.851 | 103.017 |
| Mapping table fill | 4 | 0.022 | 0.056 |
| Revision registration (inclusive) | 3 | 1.989 | 5.577 |
| Title refresh | 6 | 0.462 | 1.347 |
| Channel rebuild | 6 | 0.091 | 0.349 |
| Analysis context | 6 | 0.069 | 0.169 |
| Results refresh | 3 | 0.024 | 0.053 |
| Plot refresh | 3 | 0.014 | 0.036 |
| Invalid file warning (inclusive) | 1 | 81.711 | 81.711 |

Spans overlap and must not be added as exclusive CPU time. Largest observed batch gap overlapped the scripted Signal Type response (63.315 ms), signal dialog exit, construction/geometry of next mapping dialog and subsequent modal entry. The largest cancellation gap showed the same transition pattern without registration. Native Cocoa dialog transition, synchronous scripted responses, and runner scheduling are plausible contributors. Exact attribution of the historical 200.565/256.826/854.983 ms gaps remains unresolved: no detailed trace of those failing intervals exists. Duplicate revision refresh is a confirmed inefficiency, but measured cost is too small to attribute the large gaps to it.

## Remediation and verification boundary

Atomic combo registration blocks intermediate selection signals until item data and final index are set; a shared refresh method preserves title/channel/results/plot/context refresh once per registered revision. Normal user selection still invokes the same method. Functional assertions and traced call-count assertions added. Existing gate and scripted modal scope unchanged. Reuse original baseline evidence instead of rebuilding it in future runs. Five untraced same-binary focused trials and three traced trials are required on the changed candidate. Do not claim closure before actual verification and root-cause disposition.

Independent release blockers observed in the diagnostic run: Linux RSS invalid zero with VMS=0 and nonterminal status=running (issue #169, job 153249647705); macOS DMG hdiutil create failed - Resource busy (job 153253199154). Neither is a Mapping remediation; retain fail-closed behavior and handle packaging/RSS separately. No main merge or official publication.


## Second qualification and modal-path remediation

Head 5a474cd053a9ed51bed3c988b87210b739f99ef8, tree d97d4dbbd469b8aa89ff3a5eba55eda43e74154e: [run 49772262463](https://github.com/july-rust/SParamView-Public/actions/runs/49772262463), [Cocoa job 153338326707](https://github.com/july-rust/SParamView-Public/actions/runs/49772262463/job/153338326707), [artifact 16987848541](https://github.com/july-rust/SParamView-Public/actions/runs/49772262463/artifacts/16987848541). Full native integration initially passed (102.898/117.167 ms batch/cancel heartbeat), but same-binary repeated gate failed 4/5. Heartbeat batch/cancel and maximum dispatch (ms): 166.185/202.424/240.131; 206.145/155.558/144.858; 160.100/211.423/164.643; 188.615/116.888/151.169 PASS; 131.856/228.589/166.642. All three traced trials passed with zero dropped spans, exactly 3 title/channel/context refreshes and no registration in cancelled batches. The largest traced batch gap (173.911 ms) overlapped signal response, dialog close and mapping dialog geometry (40.604 ms) and entry; cancellation has the same transition pattern without registration. This proves deduplication is not sufficient; exact failed intervals remain untraced. All RSS jobs passed, but the earlier RSS failure remains evidence. Packaging was not reached, so earlier DMG failure is not closed.

Targeted further remediation: maintain one modal window for the two logical review pages per file; queue the transition after the signal button handler returns, dispose only the old page, keep physical mapping validation and staged revision semantics. Mapping controls capture widget pointers/helpers by value; referenced staged revision and dialog remain live until the one modal execution returns. No Eye/CSV/PNG/RSS change or gate relaxation. Require exact same-dialog identity and one modal execution per file, old functional checks, three traced and five clean native trials. This is a testable mitigation of an observed hotspot, not yet proven root-cause closure. No merge or publication.


## Third qualification: timing mitigation passes; legacy GUI driver requires correction

Head `c6f4811471de0bfee4e9fc14d205ac96b7f3bbdd`, tree `c21aba28a74809c0c34ef7f0d8e6efa8d538db53`; [run 49782653752](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752), [macOS job 153375779190](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752/job/153375779190), [macOS artifact 16995442806](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752/artifacts/16995442806).

All five clean same-binary trials and all three traced trials passed, with trace drops = 0. The two native stages' maximum heartbeat and maximum queued dispatch, in ms:

| Trial | Batch heartbeat | Batch dispatch | Cancel heartbeat | Cancel dispatch |
|---|---:|---:|---:|---:|
| Repeat 1 | 132.426 | 102.834 | 105.702 | 78.2312 |
| Repeat 2 | 84.6008 | 68.7939 | 72.3632 | 81.7114 |
| Repeat 3 | 103.422 | 87.1164 | 88.1683 | 53.4635 |
| Repeat 4 | 81.2843 | 58.6245 | 92.2119 | 74.619 |
| Repeat 5 | 85.7402 | 53.2165 | 68.2504 | 56.7151 |
| Profile 1 | 128.829 | 95.0463 | 73.4986 | 75.8994 |
| Profile 2 | 96.9424 | 73.699 | 66.7704 | 47.3327 |
| Profile 3 | 103.579 | 68.3918 | 72.7329 | 73.1077 |

Mitigation evidence is positive; historical outlier attribution remains limited to observed stage overlap, not proven exact causality. However, deterministic suites failed the same `v124_gui_single_review` test, Windows x64 98/99 ([job 153375779269](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752/job/153375779269)), Windows ARM64 98/99 ([job 153375779192](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752/job/153375779192)), macOS 93/94. The old driver calls `QDialog::accept()` after setting the single-ended selector; this now exits the whole two-page modal instead of triggering its Continue button, so the test's mapping-page observation is never reached. This is confirmed by static control-flow inspection; it does not establish a product inference failure. Correct the driver to click the actual Continue button, verify both reviews reach the mapping page and both Suggest from Labels actions execute, require nonempty rows with neither negative port assigned, and assert both cancellations preserve original state. No product behavior or gate changed. Requalification on the new head is required; do not conceal the failed attempt.

Independent RSS blocker: [macOS RSS job 153371724725](https://github.com/july-rust/SParamView-Public/actions/runs/49782653752/job/153371724725), utf8 case, 5 valid samples, peak 13418496 bytes, 1 failed sample (`NoSuchProcess`, pid 1464), exit race count 0, process return 0, partial/overall false. The log does not establish a contemporaneous independent terminal witness, and not all prior zero-byte failures are resolved. Keep issue #169 open; do not weaken RSS failure classification. Linux and Windows RSS passed on this run. Native packaging and read-only package gate were not reached; previous DMG resource-busy remains unresolved. CodeQL Advanced, Eye accuracy and Audit 019 passed; no merge or publication.

## Fourth qualification and batch workspace state

Head `fe198821dc464aea21ac26752953e532b2415189` and PR test merge `def8c6ca6e139cd3beb5d1906c26e028944e91dd` share tree `8d8896f82ea76a04fca6b4314bdc9ad9e16dd814`. [Run 49922537097](https://github.com/july-rust/SParamView-Public/actions/runs/49922537097) passed single_review and the full deterministic suites on Windows x64 (99/99), ARM64 (99/99) and macOS (94/94). The first macOS job was cancelled without steps or a runner. Only that job was requested again. [Native job 153907409487](https://github.com/july-rust/SParamView-Public/actions/runs/49922537097/job/153907409487), [artifact 17062504176](https://github.com/july-rust/SParamView-Public/actions/runs/49922537097/artifacts/17062504176).

The full native Cocoa integration **failed** batch open at 264.845 ms heartbeat and 205.579 ms dispatch (1517.22 ms work). Cancel passed at 92.3476/65.5135 ms. All five clean trials and three profiles passed but do not override the integration failure. The five clean batch heartbeat/dispatch pairs in ms were 114.420/81.9482, 86.4571/83.6515, 79.923/61.4733, 137.951/92.3005, 67.9571/66.758. Cancel pairs were 88.1232/96.1123, 72.5735/61.5873, 58.688/58.3468, 182.296/67.8394, 60.2353/65.0614. No trace records were dropped. Each of the three longest per-profile batch heartbeat gaps (106.779, 123.151 and 139.441 ms from trace timestamps) overlapped worker completion, workspace restoration, signal-dialog construction and modal entry. The exact overrun was untraced. The independent Linux RSS failure remains recorded in #169. No DMG qualification was reached.

The previous task completion path re-enabled the entire workspace body before each modal and immediately disabled it again for each subsequent file. A five-file batch therefore requested five disable/enable cycles even when no workspace interaction was possible between them. Retain the body lock across chained imports and release it once on final completion, error or cancellation. Queue the batch worker completion to return from the watcher event before opening native UI. Preserve progress cancellation, menu handling, staged edits, ordinary tasks and all timing boundaries. Verify actual EnabledChange counts, live dialogs, and final workspace state for successful, invalid, skipped, cancelled and interrupted imports. Enable buffered tracing for the integration invocation so future first-pass failures have timelines. Retain all five untraced and all three traced focused trials. This removes repeated workspace changes without asserting that any one change caused the 264.845 ms failure.
