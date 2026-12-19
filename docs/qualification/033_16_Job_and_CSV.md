# 033_16 — Direction jobs and CSV v3 decoding

[Baseline C++ scan](https://github.com/july-rust/SParamView-Public/actions/runs/50503883301/job/155833114677)
at 84cef6a1 reported 19 include-non-header results, one large-parameter
and one loop-variable-changed. The latter two correspond to #654 and #77
in the 033_04 inventory.

- Both appendDirections callers construct temporary Jobs. Bind the input
  by const reference for the synchronous call only. Keep the owned copy for
  each available direction, forward first. No reference escapes. The local
  GCC build measured sizeof(Job) as 360 bytes. Direct construction from a
  prvalue was already possible, so no runtime copy saving is assumed.
- Consume one literal byte or three bytes per validated %HH. Check remaining
  length before indexing and validate both nibbles before shifting. Preserve
  the v3 error message and leave v1 and v2 paths unchanged.

Local GCC 14.2 C++20 mapping_and_sign passed the original 132 checks on the baseline.
The expanded suite passed 140 checks on both the old and new core. The new
cases exercise adjacent, mixed-case, terminal and single-pass escapes,
embedded zero and five malformed inputs. An isolated ASan/UBSan probe
(leak detection disabled) used the updated lambda with simulated direction
availability (four masks, with and without aggressor). All eight cases
preserved ordering and independent data after the temporary expired.
The probe does not exercise Qt or actual direction eligibility.
