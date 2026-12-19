# 033_15 | Floating-point comparison review

[Baseline 16cb1ca](https://github.com/july-rust/SParamView-Public/commit/16cb1cab8403452e484755eb8a29103f6bd5c5b8)
reported [30 cpp/equality-on-floats notes in 51 C++ results](https://github.com/july-rust/SParamView-Public/actions/runs/50478983293/job/155762678677).
IDs refer to the [033_08 ledger](033_08_CodeQL_Disposition.md). Locations shifted during test extraction.

| IDs | Decision |
|---|---|
| 7, 18, 1041, 1042, 1131 | Return stored samples at knots. Interpolate adjacent coordinates without snapping. |
| 1048, 1115 | Require the exact Eye cap for delay reuse and the original frequency for first-sample focus. |
| 9, 10 | ICN intersection can only raise the lower bound or lower the upper bound. Keep the positive-start flag. |
| 21, 22 | Use one bucket function for both loops. Divide only on a positive span. |
| 17, 23 | Only view bounds allow paired NaNs for automatic axes. |
| 1112–1114, 1116 | Any change to pixel ratio, scale or shift invalidates the cached layer. |
| 1117–1120 | Use [Qt integer conversion](https://doc.qt.io/qt-6/qjsonvalue.html#toInt) with a fallback below the legal range. Port -1 remains valid. |
| 24–27 | Pin both expected sample positions, the retained peak, the negative-infinite notch and the selected impedance. |
| 1121–1124, 1126 | Require exact zoom, limit and 17-digit round trips. Keep the independent waveform tolerance. |

The shared C++20 partial-order predicate uses numerical equality, including signed
zeros, and rejects unordered pairs. No global epsilon applies. The view predicate
adds paired NaNs only. A tolerance could reuse the wrong interpolation interval
or hide a serialization change.

Core regression cases cover adjacent doubles around a knot, a zero span versus
one representable step, signed zero and missing view bounds. Workspace tests
reject a fractional port, marker count, performance setting, metric and
termination. No query exclusions or dismissals were introduced.

## Verification after PR 186

The [main scan](https://github.com/july-rust/SParamView-Public/actions/runs/50484768260/job/155774420564)
extracted 88 of 88 units. Both PR and main recorded **22** C++ results,
correcting the subtotal of 21 in the merge message. All 30 equality notes
cleared. The other 21 existing notes remained and one documentation warning
appeared. The added integer tests took preferencesQualification from 97 to
113 lines without an internal comment. Document the fixture and its boundary
conditions without changing any test statements.

[PR macOS attempt 1](https://github.com/july-rust/SParamView-Public/actions/runs/50481781169/job/155766970835)
recorded 256.353 and 239.816 ms in two untraced batch mapping repeats.
The same-head rerun and [main](https://github.com/july-rust/SParamView-Public/actions/runs/50484768260/job/155776015083)
passed the unchanged 200 ms gate. The two original delays remain unexplained.
