# Original 019 synthetic audit reproduction

Four byte-identical inputs reproduced from `019_Validation_Evidence.zip` (SHA-256 `8e501eaba16688b571e3d1eca1fccbf92971241c3954c195ad9249b597f7f6b9`): application/core_probe.cpp, application/cli_file_check.py, application/probe.py, application/gui/asymmetric.s4p. No measured Touchstone, user data, original audit archive, or screenshots included. The independent wrapper verifies the original SHA-256 values and invokes the original scripts in a disposable directory, gating only the requested file preservation defects and export controls. APP-F03/F06 are outside this patch.

The CLI script shares the 022 replay source. The wrapper restores the original unused hashlib import in scratch and checks all four historical digests before execution.
