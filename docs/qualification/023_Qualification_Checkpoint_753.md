# 023 — #753 Native regression failure triage (not release qualification)

Native run #1 failed on all three platforms; all original patch reconstruction and native QtBase build/install steps reached completion. Artifact SHA-256 and ZIP CRC independently verified:
- Windows x64 15485575077 b71fd0e4a7f108581bb49d6c65d2c95a147819b9e157d95c29bf9f0249b4ce51
- Windows ARM64 15485036386 73d15fa70878bc9d4108e1226fdae80f91a3c9c2a8aa681cd362a82c33c318e0
- macOS ARM64 15484011602 e7494c536788320d647bdf93a802db062edd3a74266b66cbf942f0b3c1634462

Windows x64 and ARM64: QDom passed; Markdown importer CTest failed with wrapper exit 1, no detailed QtTest assertion retained. Root cause NOT established. Native compiler identities confirmed (ARM64 HostARM64/ARM64 MSVC 14.52.37025). New diagnostic sets native Windows QPA for the upstream base suite and captures explicit QtTest logs and wrapper on failure. Does not waive a failing CTest.

macOS: QtBase Markdown/QDom and QtSvg suites passed, SParamView compiled; 96/97 application CTest entries passed. workspace_layout failed "Compact strip clipped vertically" under offscreen QPA. Existing release-3platform.yml uses Cocoa for four particular GUI tests for this known platform limitation. Match that existing native test route, require exact 97 registered unique names, 93 CTest passes plus four explicitly executed Cocoa tests; no removal or relaxed assertions. A native Cocoa failure will remain a failure. Preserve original #1 failure.

The twelve additional QtBase patch files identified in #753 security coverage review are collected separately from the exact #18 source trial, with three expected hash pins and nine observed download hashes. Sequential diagnostic application only, no forced hunks or automatic security closure. Any conflict retained. No new production code or release path changes. No public private-data upload. Final SEC-01, native direct deployment, semantic audit, actual native private workloads, documentation/license and exact final version/package receipt remain mandatory. Main and prior releases remain unchanged.

Source: https://github.com/july-rust/SParamView-Public/actions/runs/46635389412 ; https://github.com/july-rust/SParamView-Public/actions/runs/46635389272 .
