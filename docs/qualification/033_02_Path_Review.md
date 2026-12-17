# 033_02 — Cache and probe path review

[Main inventory](https://github.com/july-rust/SParamView-Public/actions/runs/50164556685/job/154696164356)
at ffeb485703a5db9a8a0ef7c4798d84309f1ce009. All ten cpp/path-injection locations
are accounted for below. Line numbers refer to that baseline.

|Alert|Location|Operation and disposition|
|---|---|---|
|1071|src/cache.cpp:16|Caller chooses cache directory. Resolve it once, constrain generated leaf, refuse embedded NUL, open without following final links, require regular single-link handle and propagate unsafe opens.|
|1060|tests/audit021/application_probe.cpp:23|Pin test previously overwrote the supplied network fixture. Replace a private copy and verify the caller's bytes survive.|
|1061|tests/audit022/physical/probe.cpp:13|Physical export now stages and checks close before replacing the requested output.|
|1076|tests/file_loss_019_probe.cpp:25|Read back the mapping just exported. Require regular non-symlink input.|
|1080, 1081|tests/real_file_probe.cpp:18,31|Matrix and metadata now use individual atomic replacements with source and cache protection.|
|1082|tests/spreadsheet_probe.cpp:13|User selects mapping input. Require a regular non-symlink file.|
|1083|tests/termination_probe.cpp:6|Same mapping input policy.|
|1084, 1085|tests/termination_probe.cpp:13,15|Stage index and binary outputs separately, retaining all-target preflight and protecting mapping, source and cache.|

The user controls the local directory. Absolute and relative choices remain supported.
Use a trusted workspace with no untrusted writers to its ancestors. Canonicalization
does not lock ancestors against concurrent replacement. Probe input checks are
preflight checks. Output atomicity applies per file, not to a group of files.
No alert was suppressed or dismissed. The inventory describes locations, not
proof of exploitability or a post-change count.

Linux baseline rejected by the new second-link regression (unsafe input accepted).
Updated source/cache and independent CLI checks, 021 replay, 032 scratch preservation,
spreadsheet round trip and mapping readback passed locally.
