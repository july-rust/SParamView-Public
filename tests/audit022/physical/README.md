# 022 physical requalification — private local execution only

**Status: BLOCKED until both original S36P bytes are available.** The 019 audit provided a 76-row comparison of the original two S36P files. The restored independent `reference.py` and C++ `probe.cpp` are byte-identical to their 019 evidence sources. The input files are not in this repository and must not be uploaded to public CI or committed.

Use a clean checkout of the exact candidate source and build the opt-in target:

```sh
cmake -S . -B build-private-audit -DSI_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-private-audit --config Release --target si_audit022_physical
```

Install NumPy in an isolated Python 3.12 environment. Then invoke the wrapper with the freshly built native probe, directory containing the two original uppercase .S36P files (one FMC), the original 019_Validation_Evidence.zip, and a **new private output directory outside both the repository and input directory**.

```sh
python tests/audit022/physical/run_local.py /path/to/si_audit022_physical /private/inputs /private/019_Validation_Evidence.zip /private/022-output
```

Windows multi-config builds generally place the executable under `build-private-audit/Release/si_audit022_physical.exe`. The wrapper verifies the original evidence ZIP SHA-256 and the two source hashes from the archive locally, checks the restored original oracle sources byte-for-byte, and requires exactly the original 76 unique test IDs and all PASS verdicts. It does not copy or transmit the original inputs to GitHub. The wrapper records the checkout and the executable hash, but does not independently establish that the executable came from that checkout; retain the actual build log. The physical summary, logs and receipts are confidential until separately approved for disclosure.

The original matrix verifies full-complex Sdd, frequency order and mapping, plus source SHA. The reference also reports matrix singular values, reciprocity and diagnostic properties; a true physical waveform, absolute delay, PCB topology, causality outside the measured band, or calibrated instrument correlation are not established by this experiment. Native final-package workflows and actual data requalification remain separate gates. A PASS is not valid without actual original files.
