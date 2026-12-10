# 031_01 — Measured-channel qualification checkpoint (final)

Status: PASS for the measured S4P scope in 031_01. Private S36P links previously shared by the user remain unavailable and are NOT VERIFIED; the task's actual-measured-channel requirement was independently covered using the public measured TE Connectivity S4P below.

## Source identity and provenance

- Source: TE Connectivity Whisper 27-inch Megtron 6 backplane channel.
- Source repository: `savob/statopt-python`, pinned commit `1cf410350d1c57b4a785bbcade99bc0e51e074a6`.
- File: `channels/TEC_Whisper27in_THRU_G14G15_07202016.s4p`.
- Git blob SHA-1: `ee8327b857fae150a91c11d6045de20b6c8d7348`.
- SHA-256: `e191ad1d7e595ca11fdc20bf2f17e3b71a11ee1b59578c6ab20fb06c4502b4d6`.
- Header states MODEL STATUS: Measured, frequency DC to 40 GHz in 10 MHz steps, 50-ohm reference, 4-port S-parameters. 4,001 frequency points.
- Port assignment from source header: Near G14/G15 = ports 1/3; Far G14/G15 = ports 2/4. Differential transfer is Sdd21 = (S21 - S23 - S41 + S43)/2.
- The DC point is part of the supplied model; it is not claimed to be a direct instrument measurement at DC.
- Attribution and dataset context: https://github.com/savob/statopt-python/blob/1cf410350d1c57b4a785bbcade99bc0e51e074a6/channels/readme.md
- Original measured file is fetched at its pinned public URL during CI and is not copied into this repository.

## Executed product-core verification

Exact candidate: `60eacb28769cc3d9c80978de7de67e307d343a4b`.

- Actual product Touchstone parser, channel mapping, mixed-mode extraction and unchanged C++ Eye Core were exercised.
- Independent MA-format reader versus product mixed-mode extraction maximum complex error: 3.7192730237993177e-16.
- Four C++ frequency-cap cases (5, 10, 20, 40 GHz) compared against an independent sampled discrete reference; maximum RX waveform difference: 1.1352030426792226e-14 V.
- Eye height / width / delay were cross-checked against the independent model with explicit tolerances.
- Twenty independent taper comparisons (four caps x five taper widths) completed.
- C++ calculation timings observed on the GitHub Linux runner: 2.764209, 2.434724, 2.445140, 2.569817 ms for 5, 10, 20, 40 GHz respectively. These are single-run observations, not a cross-platform performance benchmark.
- Probe process peak RSS: 134,868 KiB (whole process, not incremental Eye-only allocation).
- Reference uses only the supplied DC..40 GHz channel model; no above-band extrapolation. At 5 Gb/s and 32 samples/UI, the discrete reference grid extends to 80 GHz Nyquist, with no modeled response assumed above the supplied 40 GHz band.

## Measured channel taper observations

| Cap | Taper 0 NRMSE | Taper 5% NRMSE | Taper 0 width error | Taper 5% width error |
|---:|---:|---:|---:|---:|
| 5 GHz | 0.0247907344 | 0.0247951597 | 0 UI | 0 UI |
| 10 GHz | 0.0063133772 | 0.0063191111 | 0.03125 UI | 0.0625 UI |
| 20 GHz | 0.0005896542 | 0.0005944421 | 0 UI | 0 UI |
| 40 GHz | 0 | 0.0000004163 | 0 UI | 0 UI |

The 5% taper slightly increases NRMSE at all four caps and worsens sampled width error at 10 GHz. Some other individual metrics improve at particular caps, but there is no consistent multi-metric win. The hard frequency cap remains the default; no Raised-Cosine taper is introduced.

## CI evidence

- Independent Eye workflow: https://github.com/july-rust/SParamView-Public/actions/runs/48501300387 — PASS, including measured S4P step.
- Three-platform CI: https://github.com/july-rust/SParamView-Public/actions/runs/48501300446 — all required jobs PASS; release publication SKIPPED as intended for a qualification-only PR.
- CodeQL Advanced: https://github.com/july-rust/SParamView-Public/actions/runs/48501300379 — all three analyses PASS.
- Three previous CodeQL review threads were resolved by removing one unused import and two unnecessary lambda wrappers; no algorithm behavior changed.
- Artifact: `eye-031-rectangular-evidence`, artifact ID `16379359245`, SHA-256 digest `1c38f876c52d51baf4ba641b72cc51bde85a4ab0780660da75915a98b86d3307`.

## Final scope and limitations

031_01 is a qualification and diagnostics change only. No production C++ source, golden reference, release version, or release asset was changed. The results establish parser/mapping/mixed-mode/reference agreement for this pinned measured channel, not oscilloscope correlation, BER, or universal physical accuracy. The user's private S36P files remain unavailable and are not silently substituted.

Decision: retain Brick-wall hard cap as default. Do not adopt Raised-Cosine as default. Sub-sample Eye Width and guarded phase-aware interpolation remain candidates for a separately implemented and qualified follow-up. The v1.4.7 product accuracy improvement is not claimed complete by this verification-only PR.
