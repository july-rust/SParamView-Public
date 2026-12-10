# 031_01 — Final Eye Analysis Diagnostics & Numerical Integrity Qualification

<ins>Final status: PASS — verification scope complete; production algorithm changes intentionally deferred.</ins>

## Baseline and candidate

- Protected baseline: v1.4.6 / main commit `7947e81808b9ab3729b2f4734bcdd0a2b913c0d6`.
- Candidate: `60eacb28769cc3d9c80978de7de67e307d343a4b`.
- PR: https://github.com/july-rust/SParamView-Public/pull/148
- Candidate adds qualification scripts, an independent Linux workflow, and evidence documentation only. No product C++ source, golden reference, release version, or release asset changed.

## Completed verification

| Scope | Result |
|---|---:|
| Finite-transition synthetic NRZ screen | 240 cases |
| Rectangular NRZ synthetic screen | 120 cases |
| Unchanged C++ Eye probe vs independent analytic reference | 24/24 PASS |
| Existing normal Core CTest | 78/78 PASS |
| Existing ASan/UBSan Core CTest | 78/78 PASS |
| Existing independent Eye evidence | 140 + 4 + 13 PASS |
| Measured TE Connectivity S4P independent taper comparisons | 20 cases |
| Measured S4P C++ cap/reference comparisons | 4/4 PASS |
| Three-platform required CI | All required jobs PASS |
| Standalone CodeQL | 3/3 PASS |
| Outstanding CodeQL review threads | 0 unresolved |

Synthetic C++ maximum RX/impulse difference: 2.0761170560490427e-14 V. Measured S4P maximum RX difference: 1.1352030426792226e-14 V. Independent mixed-mode conversion maximum complex error: 3.7192730237993177e-16.

## Measured-channel result

The pinned TE Connectivity Whisper 27-inch Megtron 6 S4P is identified by its original header as a measured 4-port channel, DC..40 GHz, 10 MHz spacing, 50-ohm reference. The original file was fetched from a pinned public commit and checked against its Git blob identity and SHA-256. Port mapping and Sdd21 were independently checked. The supplied DC model point is not represented as a direct instrument DC measurement. No response was extrapolated above 40 GHz.

The 5/10/20/40 GHz cap results and all 20 taper comparisons are documented in `031_01_Measured_Channel_Checkpoint.md`. No taper candidate shows a consistent improvement over the hard cap; the 5% taper worsens NRMSE at all tested caps and increases sampled width error at 10 GHz. Keep hard cap / Brick-wall as the default.

## CI

- Independent Eye + measured-channel workflow: https://github.com/july-rust/SParamView-Public/actions/runs/48501300387
- Three-platform CI: https://github.com/july-rust/SParamView-Public/actions/runs/48501300446
- CodeQL Advanced: https://github.com/july-rust/SParamView-Public/actions/runs/48501300379

All three exact-head workflows completed successfully. Release publication was skipped as expected because this is not a release PR.

## Final decision

031_01 is complete as a diagnostic and numerical qualification task. Keep the existing hard frequency cap and current product algorithm unchanged. Do not adopt Raised-Cosine by default. The test evidence does not establish external oscilloscope correlation or universal Eye accuracy.

The requested v1.4.7 Eye accuracy improvement still needs a production implementation and separate qualification of the strongest candidates: sub-sample threshold-crossing interpolation and guarded phase-aware interpolation, with the rectangular default, existing AC behavior, delay safeguards, and all current golden references preserved. This is follow-up implementation scope, not a hidden PASS claim in 031_01.

Private S36P files remain NOT VERIFIED because the earlier Dropbox links were unavailable. They were not required to establish the independently sourced measured S4P coverage above.
