# 033_19 · CodeQL and integration audit

On 2026-12-20 at 13:26:11 KST, [main at 127f0f27](https://github.com/july-rust/SParamView-Public/commit/127f0f27f945ba45d9f897cf25590ae13c6cce10) had **zero open CodeQL alerts**. The [verification job](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156073038267) checked the processed analyses for this SHA and separately enumerated open alerts for refs/heads/main with pagination. The workflow reports the count without requiring it to be zero. Read the count on future runs.

## Independent checks within the same run

Each security-and-quality job produced one SARIF file. CodeQL 2.27.7 reported the following totals.

| Language | Raw SARIF | Processed results | Analysis ID |
| --- | ---: | ---: | ---: |
| [C/C++](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083421) | 0 | 0 | 2445556179 |
| [Python](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083347) | 0 | 0 | 2445518715 |
| [Actions](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083327) | 0 | 0 | 2445518081 |

The manual C++ build extracted all 88 tracked translation units with no failed invocations. This snapshot covers the active build. It cannot establish absence of defects or rule out historical dismissals.

## Merge ledger

All 21 PRs merged to main. Each successive base SHA matches the preceding merge SHA, starting from [acf3caff](https://github.com/july-rust/SParamView-Public/commit/acf3caff37891ce44a0e821ffddd16805448336c). Each run was selected by merge SHA and push event. The open count links to its verification log. A dash means a documentation run with only the version and release consistency check.

| Step | PR | Main push | C/C++ | Python | Actions | Open |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 033_01 | [#171](https://github.com/july-rust/SParamView-Public/pull/171) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50075885514) | 112 | 29 | 0 | [141](https://github.com/july-rust/SParamView-Public/actions/runs/50075885514/job/154431720215) |
| 033_02 | [#172](https://github.com/july-rust/SParamView-Public/pull/172) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50181342806) | 102 | 29 | 0 | [131](https://github.com/july-rust/SParamView-Public/actions/runs/50181342806/job/154767853009) |
| 033_03 | [#173](https://github.com/july-rust/SParamView-Public/pull/173) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50206123651) | 102 | 0 | 0 | [102](https://github.com/july-rust/SParamView-Public/actions/runs/50206123651/job/154846308561) |
| 033_04 | [#174](https://github.com/july-rust/SParamView-Public/pull/174) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50216318979) | — | — | — | — |
| COM archive | [#175](https://github.com/july-rust/SParamView-Public/pull/175) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50224476754) | 77 | 0 | 0 | [77](https://github.com/july-rust/SParamView-Public/actions/runs/50224476754/job/154905833225) |
| 033_06 | [#176](https://github.com/july-rust/SParamView-Public/pull/176) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50243345754) | 77 | 0 | 0 | [77](https://github.com/july-rust/SParamView-Public/actions/runs/50243345754/job/154987124698) |
| 033_07 | [#177](https://github.com/july-rust/SParamView-Public/pull/177) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50288255606) | 77 | 0 | 0 | [77](https://github.com/july-rust/SParamView-Public/actions/runs/50288255606/job/155256899592) |
| 033_08 | [#178](https://github.com/july-rust/SParamView-Public/pull/178) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50418759486) | — | — | — | — |
| 033_09 | [#179](https://github.com/july-rust/SParamView-Public/pull/179) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50422666015) | 60 | 0 | 0 | [60](https://github.com/july-rust/SParamView-Public/actions/runs/50422666015/job/155584842679) |
| 033_10 | [#180](https://github.com/july-rust/SParamView-Public/pull/180) | [failure](https://github.com/july-rust/SParamView-Public/actions/runs/50432379514) | 60 | 0 | 0 | [60](https://github.com/july-rust/SParamView-Public/actions/runs/50432379514/job/155612380267) |
| 033_10 | [#181](https://github.com/july-rust/SParamView-Public/pull/181) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50438917630) | 60 | 0 | 0 | [60](https://github.com/july-rust/SParamView-Public/actions/runs/50438917630/job/155634593728) |
| 033_11 | [#182](https://github.com/july-rust/SParamView-Public/pull/182) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50459369353) | 60 | 0 | 0 | [60](https://github.com/july-rust/SParamView-Public/actions/runs/50459369353/job/155699966908) |
| 033_12 | [#183](https://github.com/july-rust/SParamView-Public/pull/183) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50465348448) | 60 | 0 | 0 | [60](https://github.com/july-rust/SParamView-Public/actions/runs/50465348448/job/155717983394) |
| 033_13 | [#184](https://github.com/july-rust/SParamView-Public/pull/184) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50470168479) | 55 | 0 | 0 | [55](https://github.com/july-rust/SParamView-Public/actions/runs/50470168479/job/155733097719) |
| 033_14 | [#185](https://github.com/july-rust/SParamView-Public/pull/185) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50478983293) | 51 | 0 | 0 | [51](https://github.com/july-rust/SParamView-Public/actions/runs/50478983293/job/155762653690) |
| 033_15 | [#186](https://github.com/july-rust/SParamView-Public/pull/186) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50484768260) | 22 | 0 | 0 | [22](https://github.com/july-rust/SParamView-Public/actions/runs/50484768260/job/155778225653) |
| 033_15 | [#187](https://github.com/july-rust/SParamView-Public/pull/187) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50503883301) | 21 | 0 | 0 | [21](https://github.com/july-rust/SParamView-Public/actions/runs/50503883301/job/155839279304) |
| 033_16 | [#188](https://github.com/july-rust/SParamView-Public/pull/188) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50548432329) | 19 | 0 | 0 | [19](https://github.com/july-rust/SParamView-Public/actions/runs/50548432329/job/155977637017) |
| 033_17 | [#189](https://github.com/july-rust/SParamView-Public/pull/189) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50574367151) | 0 | 0 | 0 | [0](https://github.com/july-rust/SParamView-Public/actions/runs/50574367151/job/156060210135) |
| 033_18 | [#190](https://github.com/july-rust/SParamView-Public/pull/190) | [failure](https://github.com/july-rust/SParamView-Public/actions/runs/50578174393) | 0 | 0 | 0 | [0](https://github.com/july-rust/SParamView-Public/actions/runs/50578174393/job/156068279111) |
| 033_18 | [#191](https://github.com/july-rust/SParamView-Public/pull/191) | [success](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258) | 0 | 0 | 0 | [0](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156073038267) |

## Findings and recovery

- #171 aligned the analysis configuration. #172 removed ten path findings and #173 cleared 29 Python findings. #175 retired 25 findings by archiving COM outside the active build. Those 25 received no numerical correction.
- #176 improved interpolation while the count stayed at 77. #177 retained that count with Qt reuse. #179 cleared 17 documentation findings. #184 and #185 reduced the count by five and four. The 30 comparison changes in #186 left 22 findings including a documentation finding addressed in #187. #188 cleared two and #189 cleared the last 19 non-header includes. These are snapshot deltas, not a one-to-one history of alert IDs.
- #180 timed out after 15 minutes in repeated Cocoa mapping. #181 passed that step. #182 and #183 covered Windows ILD export and Cocoa New/Save. [#189 integration](https://github.com/july-rust/SParamView-Public/actions/runs/50574367151) passed core, Linux replay, macOS ARM64, Windows x64 and ARM64, and the native ARM64 gate.
- #190 failed the macOS real exit boundary at trial 11 despite zero alerts. #190 and #191 changed only scripts/stress_test.py and tests/test_stress_test.py. #191 passed the focused matrix below. The application matrix was skipped on that SHA. Intermittent failures remain possible.

| RSS job | Passed | Skipped | Exit trials |
| --- | ---: | ---: | ---: |
| [Linux](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083265) | 43 | 1 | 24 |
| [Windows](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083274) | 42 | 2 | 24 |
| [macOS](https://github.com/july-rust/SParamView-Public/actions/runs/50579419258/job/156069083289) | 43 | 1 | 240 |

The 033 zero-alert objective is met at the audited revision. No release is requested.
