# Qt 6.12.1 corresponding source

Keep SParamView_Qt_6.12.1_Corresponding_Source.tar.gz and its .json
beside all three native distributions. Verify the SHA-256 against the
binary's third_party/NOTICE.txt before extracting. This kit contains the
complete upstream Qt Base and Qt SVG tarballs and three Qt security diffs.
The first applies to src/* only. The two HTTP/2 patches follow in order.
See qt6121.py for hashes, seven postimages and exact shared build flags.
Qt license texts and attributions are in each module and in the binary's
third_party/Qt-LICENSES. The included MIT license covers project scripts.

Extract to a short writable path outside a Git checkout. Use Python 3.12
and Git on PATH. Run python rebuild.py verify to reconstruct without network.
For a build use a fresh extraction, CMake, Ninja and the native toolchain
listed in third_party/qt-sdk.json. Use an MSVC native developer prompt
for Windows or Xcode with the macOS SDK for Apple Silicon. Run one of

    python rebuild.py windows-x64
    python rebuild.py windows-arm64
    python3 rebuild.py macos-arm64

Sources are in work/src and the shared installation is in work/sdk.
For local changes edit work/src after the build and rerun cmake --build
and cmake --install for work/qtbase then work/qtsvg. Replace compatible
libraries and plugins as described in NOTICE.txt. No vendor signing key
is required for ad-hoc signing of a local macOS copy.

Actions retains internal artifacts for 14 days. Before public distribution
publish both source files beside the binaries with equivalent access,
verify public downloads, and retain them with the release. The previous
6.8.5 publication workflow remains separate pending v1.5.0 promotion.
