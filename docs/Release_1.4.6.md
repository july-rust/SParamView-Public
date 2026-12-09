# SParamView v1.4.6 — Startup and UI maintenance

- [Official packages and SHA-256 checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.6)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Hotfix PR #147 and qualification](https://github.com/july-rust/SParamView-Public/pull/147)
- [v1.4.5 predecessor](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.5)

## Changes

- Explicit 18-logical-pixel checkbox and list indicators: stronger outline, checked, partial and disabled states.
- Interactive startup defers ownership-checked abandoned-cache sweeping until after the main window is shown and runs it outside the GUI thread. Cache ownership, live-instance protection and normal shutdown cleanup remain mandatory.
- Numerical algorithms, defaults, input and project formats, and COM deferral remain unchanged.
- Patched Qt 6.8.5 and the existing Windows x64, Windows ARM64 and macOS Apple Silicon support policy are retained.

## Downloads and qualification

Windows x64/ARM64 user ZIP and optional QA ZIP; macOS Apple Silicon ARM64 ZIP and DMG (macOS 15 or later under the existing support policy). Verify the matching SHA-256 file before use. The release page and attached final status/evidence record actual automated qualification; a link to a release tag is not itself evidence of publication.

The startup change removes a potential delay in window construction; it does not prove the root cause of every previously reported invisible-window incident. Native window tests do not certify a user's physical desktop, GPU, DPI or all filesystem delays. Inherited engineering-reference limitations, including Quick TDR approximation, simulated NRZ Eye and no PHY compliance or measured BER claim, remain in effect.

[English guide](https://github.com/july-rust/SParamView-Public/blob/v1.4.6/docs/USER_GUIDE_EN.md) · [한국어 사용자 설명서](https://github.com/july-rust/SParamView-Public/blob/v1.4.6/docs/USER_GUIDE_KO.md) · [Cache policy](https://github.com/july-rust/SParamView-Public/blob/v1.4.6/docs/Temporary_Cache_Cleanup.md).
