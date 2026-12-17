# SParamView v1.4.8 — Eye range validation and export integrity

- [Packages and SHA-256 checksums for this source](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.8)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Previous release v1.4.7](Release_1.4.7.md)
- [English user guide](USER_GUIDE_EN.md) · [한국어 사용자 설명서](USER_GUIDE_KO.md)

## Application changes

- Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves Eye CSV and PNG export responsiveness through background serialization/rendering and protected saving without changing the Width/Height formulas.
- The actual interpolation method, delay (including applied zero versus NOT_APPLIED), original and interpolated grid intervals, RX range status, and calculation provenance are recorded consistently in both formats. Application version and the Eye algorithm identifier are independent.
- Eye CSV serialization and PNG rendering/encoding run in a background export job after capturing the eligible result. Export controls prevent duplicate requests while saving; Cancel requests cancellation. Workspace/context changes or closing the Eye window cancel pending exports. Protected source paths cannot be overwritten; atomic save prevents incomplete output from replacing an existing destination. Actual completion time depends on the data, rendering and storage.

## Verification and packaging

- Permanent regression coverage includes maximum FFT 65536, 128 samples/UI, interpolation factors 16x and 32x, phase-aware and fallback export metadata, and protected source/output paths.
- Stress-test RSS collection validates positive integer samples, records failures, and avoids unconsumed subprocess pipe buffers. Zero RSS is not a valid sample: only independently witnessed same-child terminal conditions can be classified as an exit race. A witnessed zombie permits bounded reaping; unresolved or live invalid samples remain failures. The v1.4.8 candidate and publication gates both require the RSS regression matrix.
- Supported package targets: Windows x64, Windows ARM64 and macOS Apple Silicon. The release workflow checks exact package provenance, native execution, Qt corresponding source, predecessor integrity and SHA-256. Actual results accompany the release assets.
- Existing Touchstone and project formats, TDR, ILD and ICN numerical engines and default settings are retained. COM remains deferred.

## Interpretation and support limits

The simulated NRZ Eye is an engineering reference, not measured BER or PHY compliance. GUI responsiveness measurements are automated event-loop and dispatch proxies, not physical input-to-display measurements. The 200 ms responsiveness target is not an overall calculation or startup time limit. Private measured-channel qualification and exhaustive device/display/storage configurations are not established. macOS packages are ad-hoc signed, not notarized. Check the [cache policy](Temporary_Cache_Cleanup.md) and [revision history](Revision_History.md) for existing behavior.

## 한국어 요약

Eye 결과를 승인하기 전에 원본 및 Fourier 보간 RX 파형의 선형 범위를 모두 검증하고, CSV/PNG 계산 메타데이터를 일치시키며, Width/Height 계산식을 변경하지 않고 Eye CSV 직렬화 및 PNG 렌더링·저장을 비동기 처리하여 저장 중 GUI 응답성을 개선합니다. Eye CSV 직렬화와 PNG 렌더링·인코딩은 내보낼 수 있는 결과를 확보한 후 백그라운드 작업으로 실행합니다. 저장 중 중복 요청을 막고 Cancel로 취소를 요청할 수 있습니다. Workspace/Context 변경 또는 Eye 창 종료 시 진행 중인 저장을 취소합니다. 보호된 원본 경로에는 덮어쓸 수 없으며 원자적 저장으로 불완전한 결과가 기존 출력 파일을 대체하지 않도록 합니다. 전체 완료 시간은 데이터, 렌더링 및 저장장치에 따라 달라집니다. RSS 검증 도구는 독립적으로 확인된 동일 자식 프로세스의 종료 경합을 구분하며, 종료가 확인되지 않은 0 Byte 등 무효 표본은 실패로 유지합니다. Candidate와 공식 배포 모두 RSS 검증 매트릭스를 필수로 요구합니다. 기존 Touchstone/Project 형식과 다른 분석 엔진은 유지합니다. 실제 계측 BER 또는 PHY 적합성을 보증하지 않습니다.
