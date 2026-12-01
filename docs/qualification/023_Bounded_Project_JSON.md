# 023 — bounded project and limit-preset JSON input

Status: candidate implemented; native build and regression execution pending. No final security or release qualification.

## Actual source finding at 022 handoff

At ac050806a012824919e5633014fde6b60ef65138, src/window_project.cpp lines 139–150 checks project size before an unbounded readAll; lines 323–328 read a user-selected limit preset without a size check. A sufficiently large file can cause excessive allocation before JSON validation. This is an application input-resource risk, distinct from upstream Qt CVEs. A crash has not been reproduced in this environment.

## Candidate change

Shared bounded reader retains the existing 16 MiB project policy for both project and limit-preset files; read at most 16 MiB + 1 byte even if the file grows after the initial size check, reject read errors, oversized input and malformed/non-object JSON before applying settings. The existing format/schema checks remain at the caller. The preset-specific error is translated in EN/KO/JA. This is a resource bound, not a substitute for upgrading or patching Qt. The 16 MiB preset bound is a compatibility decision based on the existing project policy; generated presets are small.

The existing GUI CTest target adds bounded_json (missing file, malformed JSON, array, valid object, exact budget, budget + 1, rejected input preserved). Full actual caller behavior, build and native regression must still be checked. No test execution is claimed until a run succeeds.

Track as SEC-01 application hardening subitem, with the 022 register preserved. The official Qt advisories, dependency patching, physical 76 IDs, complete audit, final package qualification and all publisher gates remain required.
