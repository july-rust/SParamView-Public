# SParamView v1.4.8 — Eye range validation and export integrity

- [Packages and SHA-256 checksums for this source](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.8)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Previous release v1.4.7](Release_1.4.7.md)
- [English user guide](USER_GUIDE_EN.md) · [한국어 사용자 설명서](USER_GUIDE_KO.md)

## Application changes

- Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves large Eye CSV export responsiveness without changing the Width/Height formulas.
- The actual interpolation method, delay (including applied zero versus NOT_APPLIED), original and interpolated grid intervals, RX range status, and calculation provenance are recorded consistently in both formats. Application version and the Eye algorithm identifier are independent.
- Batched numeric CSV serialization reduces synchronous export delays while retaining protected atomic save and numeric precision. It does not guarantee a fixed latency on arbitrary storage.

## Verification and packaging

- Permanent regression coverage includes maximum FFT 65536, 128 samples/UI, interpolation factors 16x and 32x, phase-aware and fallback export metadata, and protected source/output paths.
- Stress-test RSS collection validates positive integer samples, records failures, and avoids unconsumed subprocess pipe buffers.
- Supported package targets: Windows x64, Windows ARM64 and macOS Apple Silicon. The release workflow checks exact package provenance, native execution, Qt corresponding source, predecessor integrity and SHA-256. Actual results accompany the release assets.
- Existing Touchstone and project formats, TDR, ILD and ICN numerical engines and default settings are retained. COM remains deferred.

## Interpretation and support limits

The simulated NRZ Eye is an engineering reference, not measured BER or PHY compliance. GUI responsiveness measurements are automated event-loop and dispatch proxies, not physical input-to-display measurements. The 200 ms responsiveness target is not an overall calculation or startup time limit. Private measured-channel qualification and exhaustive device/display/storage configurations are not established. macOS packages are ad-hoc signed, not notarized. Check the [cache policy](Temporary_Cache_Cleanup.md) and [revision history](Revision_History.md) for existing behavior.

## 한국어 요약

Eye 결과를 승인하기 전에 원본 및 Fourier 보간 RX 파형의 선형 범위를 모두 검증하고, CSV/PNG 계산 메타데이터를 일치시키며, Width/Height 계산식을 변경하지 않고 대용량 Eye CSV 저장 응답성을 개선합니다. RSS 검증 도구의 잘못된 표본 처리 및 대량 출력 교착 문제를 수정했습니다. 기존 Touchstone/Project 형식과 다른 분석 엔진은 유지합니다. 실제 계측 BER 또는 PHY 적합성을 보증하지 않습니다.
