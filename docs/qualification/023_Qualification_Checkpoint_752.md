# 023 — actual Linux shared Qt build passed; native source-build qualification

RELEASE BLOCKED pending all mandatory release gates.

## Verified #752 / Source & Qt #18

- Candidate 59cc860851b0f4c5051d22994570d4d19d9ebfec: CI #752 ten nonpublication jobs SUCCESS, publisher skipped; CodeQL #107 and file preservation #61 success. Source/Qt #18 five jobs SUCCESS.
- Exact Qt artifact 15480727141 independently downloaded: SHA-256 63e3bc877fed7a0c08b96178947c313af8ffd17ed85e673c774e072fa9bc6adb and ZIP CRC verified. Patch dispositions 7 exact forward, 3 context-adjusted, 1 official prerequisite + forward, 6 reverse context, 1 existing Markdown source review. No unresolved application conflicts in this finite set. Not 18 CVEs closed.
- Actual JUnit: upstream Qt Markdown and QDom 2/2, SVG renderer 1/1, application 98/98, no failed/skipped CTest entries. Actual ldd verifies Core, Gui and Widgets from rebuilt shared 6.8.5 SDK. 54 library/tool SHA-256 records. Linux build-scope receipt explicitly scoped.
- New independent native diagnostic tests exact source baseline/patches and canonical full source diffs (including additions) matching #18. Native MSVC compiler PE architecture and host/target environment checked; native ARM64 deploy tool and all deployed PE images must be ARM64. Apple Silicon source build retains 12.0 deployment target and checks deployed Mach-O minimum OS and architecture. Exact upstream suites + expected application CTest counts, native deployment and isolated selftest required. No private data, production release route or signing credentials. Windows uses runner CRT, not final redistributable package; macOS ad-hoc signing not notarization. Native result not yet qualified.
- Official references: https://doc.qt.io/qt-6.8/windows-building.html ; https://doc.qt.io/qt-6.8/macos-building.html ; https://learn.microsoft.com/en-us/visualstudio/install/visual-studio-on-arm-devices ; https://wiki.qt.io/List_of_known_vulnerabilities_in_Qt_products . Upstream public source availability/patch success does not establish complete current advisory coverage. Remaining applicable advisories and bundled third-party components need verification.

Original private 76/76 and additional 1276/1276 scoped checks previously completed; retain evidence privately. No repeated upload. Exact final runtime and full native real-data tests, formal clean-checkout replay guard, full semantic audit, final documentation and corresponding source/license inventory, final version/package verification and independent review still required. Do not manufacture final receipt, change supported OS, merge main, bump version, tag or publish.

Sources: https://github.com/july-rust/SParamView-Public/actions/runs/46630583705 ; https://github.com/july-rust/SParamView-Public/actions/runs/46630583839/artifacts/15480727141 .
