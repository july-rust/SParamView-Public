# 033_03 Python CodeQL review

[Main snapshot](https://github.com/july-rust/SParamView-Public/actions/runs/50181342806/job/154767853009)
at f56e3cab27c2d87cd86cf3ce3f19470e0c13cb94, Python analysis 2431063158.
All 29 open Python findings were notes. No dismissals or query changes.

| Rule (py/) | Alerts | Disposition |
|---|---|---|
| unused-import | 657–662, 664–666, 926, 955, 988, 990, 1003, 1006, 1007, 1010 | Remove unused dependencies. Share one active CLI replay across 019 and 022. |
| import-and-import-from | 655, 656, 1004, 1044 | Import ctypes.wintypes as wintypes at the existing platform boundary. |
| unused-global-variable | 668, 669, 989 | Validate all copied traces after timing, consume and check the frequency vector before matrix reads, drop the obsolete GUI counter. |
| unused-local-variable | 670 | Keep the full qualify call and propagate errors. |
| mixed-returns | 984 | Return None explicitly after recording a rejection. |
| print-during-import | 985, 986 | Execute the base suite through main and guard script entry. |
| polluting-import | 987 | Use an explicit module and invoke the base suite before extra cases. |

The 019 wrapper restores the single historical import in scratch and checks
the original four SHA-256 values before execution. The live 022 pins for CLI,
GUI, network and Eye were updated with the reviewed changes. Test IDs, formulas,
thresholds and the C++ implementation remain unchanged. The Eye import check
runs before replay. The ARM64 synthetic unit tests now carry the six tolerances
from the generator because the historical JSON is absent from this checkout.
This does not supply or replace a native validation baseline.

Local Linux checks passed: original 019 reproduction, all three cache layouts,
52 unit tests (ARM64 validation, Qt runtime, native navigation, COM preflight
and reference compare). With the same compiled probe, all 13 Eye output files
and stdout matched the baseline byte for byte (140 base and 4 extra checks).
