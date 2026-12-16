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
