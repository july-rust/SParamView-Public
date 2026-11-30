# 022 physical requalification — private local execution only

**Status: BLOCKED until both original S36P files are available.** The 019 audit contains 76 independent physical-file numerical assertions. The restored C++ probe and Python reference remain byte-identical to the original 019 evidence. No customer data belongs in GitHub or public CI.

## Single-command local qualification

Use a trusted, clean checkout of the exact candidate commit, Git, CMake 3.24 or later, a native C++20 compiler and Python 3.12 with NumPy installed locally. Keep the original 019 evidence archive and both original uppercase .S36P files (one FMC) outside the repository. Choose a new directory on a private local disk with appropriate permissions, free space for the two input snapshots, build and temporary caches, and no automatic cloud synchronization. On Windows prefer ASCII-only paths for the unchanged original C++ probe.

```sh
python tests/audit022/physical/run_local.py /private/inputs /private/019_Validation_Evidence.zip /private/022-output --commit EXACT_40_HEX_CANDIDATE_COMMIT
```

Replace EXACT_40_HEX_CANDIDATE_COMMIT with the actual complete Git commit. The wrapper deliberately no longer accepts an externally built executable. It validates input identity before building, archives that exact Git tree into a temporary private workspace, builds the opt-in native Release probe from that tree, and checks the original oracle sources. It copies the two verified input files to temporary neutral A/B filenames, redirects the original oracle's temporary cache/trace location inside the same private workspace, rechecks both original and snapshot hashes and the executable hash after the run, then requires exactly all 76 original test IDs and PASS verdicts. A successful receipt is written only after temporary workspace cleanup. A failed or interrupted execution does not establish PASS. Keep the build log, oracle log and local receipt; they are private, not publication artifacts. The receipt records Git tree, source archive, probe and build log hashes; this is reproducible build provenance, not an externally signed attestation of the compiler or OS.

## Qualification of the runner, not of the private inputs

- CI #740 on 89f987e3: all public gates, including the exact Qt 6.8.2 physical probe compile, passed. Original oracle not changed.
- Local GCC/CMake Release build of the opt-in target from the hash-verified CI #740 source archive completed (initial tool timeout followed by successful build continuation); binary SHA-256 476c31cbd17f6f9bd4f5cfde0cb406682ef947a462795ee046e6298631ca530b.
- Seven local negative controls passed: wrong evidence digest, wrong private-input hash, missing input, existing destination, destination inside inputs, wrong commit and dirty checkout. A separate test with the actual pinned 019 ZIP and two synthetic substitutes correctly rejected the first input without creating output or building.
- New CTest negative-controls target contains synthetic data only; no physical PASS is synthesized. End-to-end new wrapper execution with the true original files remains BLOCKED.

The original 76-row matrix verifies full-complex Sdd, frequency order, mapping and source SHA. It also reports diagnostic singular values and reciprocity. It does not establish true instrument waveforms, absolute delay, PCB topology, or causality outside the measured band. Final native-package and real-data performance qualification are separate gates. Do not waive these gates.
