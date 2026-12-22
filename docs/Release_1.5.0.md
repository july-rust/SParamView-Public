# SParamView v1.5.0 — Qt 6.12.1

[Published releases](https://github.com/july-rust/SParamView-Public/releases) · [Previous release](Release_1.4.10.md)

## Runtime and analysis

Windows x64, Windows ARM64 and macOS 15+ on Apple Silicon use shared Qt Base and Qt SVG 6.12.1. The build includes three Qt patches covering CVE-2026-124650 and CVE-2026-134946. This update preserves the graph readouts introduced in v1.4.10 and the NRZ Eye algorithm version. COM remains excluded.

## Choosing a package

| Platform | Application |
| --- | --- |
| Windows x64 | SParamView_Windows_x64_v1.5.0.zip |
| Windows ARM64 | SParamView_Windows_ARM64_v1.5.0.zip |
| macOS Apple Silicon | SParamView_macOS_AppleSilicon_arm64_v1.5.0.dmg or .zip |

Check the SHA-256 before installation. Windows QA archives add test tools. The Mac app is ad-hoc signed. See the [English guide](USER_GUIDE_EN.md) or [한국어 설명서](USER_GUIDE_KO.md) for startup and verification.

## Qt source and notices

Keep SParamView_Qt_6.12.1_Corresponding_Source.tar.gz and its .json receipt with these packages. Match the archive hash to third_party/NOTICE.txt. The archive README explains offline reconstruction and shared library replacement.

## 한국어 안내

세 플랫폼 모두 보안 패치 3개를 반영한 Qt 6.12.1을 사용합니다. v1.4.10에서 추가한 그래프 커서 표시와 NRZ Eye 계산 방식은 유지됩니다. Windows에서는 CPU에 맞는 일반 ZIP을 선택하고 macOS에서는 Apple Silicon용 DMG 또는 ZIP을 사용하세요. 설치 전에 SHA-256을 확인하세요. Qt 대응 소스의 복원 절차는 압축 파일 안의 README에 있습니다.
