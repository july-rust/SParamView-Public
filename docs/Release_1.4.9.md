# SParamView v1.4.9 — GUI responsiveness and numerical stability

- [Packages and SHA-256 checksums for this source](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.9)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Previous release v1.4.8](Release_1.4.8.md)
- [English user guide](USER_GUIDE_EN.md) · [한국어 사용자 설명서](USER_GUIDE_KO.md)

## Application changes

Improves macOS batch opening and New/Save responsiveness, moves ILD PNG export work off the GUI thread, hardens cache access and avoids overflow during interpolation. COM is archived and excluded from builds and calculations.

When opening a batch on macOS, the application returns to the event loop between mapping steps. The 200 ms target applies to GUI event handling. Large file reads, rendering and writes can take longer.

## Qualification

The candidate and publication workflows require RSS regression tests, including macOS process termination checks. A zero-byte reading cannot count as a valid sample. Packaging checks cover Windows x64, Windows ARM64 and macOS Apple Silicon, native startup, Qt source, regression evidence and predecessor assets.

## Interpretation and support limits

The simulated NRZ Eye is an engineering reference, not measured BER or PHY compliance. GUI responsiveness measurements are automated event-loop and dispatch proxies, not physical input-to-display measurements. The 200 ms responsiveness target is not an overall calculation or startup time limit. Private measured-channel qualification and exhaustive device/display/storage configurations are not established. macOS packages are ad-hoc signed, not notarized. Check the [cache policy](Temporary_Cache_Cleanup.md) and [revision history](Revision_History.md) for existing behavior.

## 한국어 요약

macOS에서 여러 파일을 열거나 새 프로젝트를 만들 때 저장 확인창의 응답성을 개선했습니다. ILD PNG 내보내기 작업을 백그라운드로 옮기고 캐시 접근 검사와 보간 연산의 오버플로 방지를 강화했습니다. COM은 보관 처리하여 빌드와 계산에서 제외했습니다. GUI 응답성 목표 200 ms는 이벤트 처리 기준입니다. macOS 종료 시점의 메모리 측정 검사를 강화했으며 0 Byte 표본은 유효값으로 인정하지 않습니다.
