# 022 — Strict CLI and mapping port boundary (CLI-02 / NET-06)

Baseline source: c4aba959e1c5b34e0fa1fd9bf93a8411674e972f. Reproduced on a locally compiled GCC Release + UBSan (-fno-sanitize-recover=undefined) build from the exact source archive. All inputs synthetic; no private data.

- CLI trace port "1junk" and "1.5": exit 0 and output generated. Channel optional farN "0junk": exit 0. INT_MIN input: UBSan signed overflow subtracting one in cli.cpp.
- Direct validateMapping accepted nearN=-2; writeMappingCsv with farP=INT_MAX generated UBSan signed overflow adding one.
- Corrected complete unsigned-decimal parsing, exact command arity and bounds, optional zero sentinel only; reject invalid mapping indices, missing/invalid reference metadata and unrepresentable CSV values before transaction creation.
- Same local compiler and UBSan configuration: cli_strict_port_arguments, cli_session_cache_cleanup, mapping_and_sign all PASS. 87 rejected CLI cases, positive trace/IL/near-only RL/help controls; original source and previous output bytes preserved. Mapping boundary includes all four fields, minimum/maximum signed indices, invalid reference vector and valid highest representable CSV index. No relaxation of existing tests.

This is scoped local qualification only. Native and final exact-head CI remain mandatory. The v1.4.5 receipt now includes CLI-02 and NET-06 in addition to the previous nineteen required defects. No release or main merge.
