# SParamView

Release for this source: **[v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)** · [한국어](README_KO.md) · [English](README_EN.md) · [Release notes](docs/Release_1.5.1.md)

SParamView opens Touchstone S-parameters, maps physical ports to logical channels and compares revisions. Inspect RL, IL, NEXT, FEXT and Quick TDR, then use ILD, ICN or simulated NRZ Eye for a closer look.

## Start with the demo · 예제로 시작하기

[한국어 사용자 설명서](docs/USER_GUIDE_KO.md) · [English user guide](docs/USER_GUIDE_EN.md) · [Documentation](docs/README.md)

1. **Open Sample** — Load the synthetic demo. 합성 예제를 엽니다.
2. **Channel Mapping** — Check Near/Far and P/N before analysis. 포트 방향과 극성을 확인합니다.
3. **QUICK ANALYSIS** — Select the channels and run. 분석할 채널과 판정 기준을 선택한 뒤 실행합니다.

![SParamView v1.5.1 demo with DATA2 selected](docs/images/01_Main_Window.png)

**DATA2 · 7.825 GHz** — The −9.279 dB reflection exceeds the −10 dB ceiling. The result is NG with −0.721 dB margin.
빨간 점선은 예제의 반사 상한입니다. 아래 표에서 마진이 음수인 행을 선택하고 그래프에서 해당 주파수 주변을 확인하세요.

## Downloads · 다운로드

| Platform | [v1.5.1 package](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) |
|---|---|
| Windows x64 | `SParamView_Windows_x64_v1.5.1.zip` |
| Windows ARM64 | `SParamView_Windows_ARM64_v1.5.1.zip` |
| macOS 15+ · Apple Silicon | `SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg` |

Check the file against `SHA256SUMS.txt`. The same release provides the Qt 6.12.1 corresponding source.
설치 전 같은 릴리즈의 체크섬과 대조하세요. Mac 앱은 임시 서명되어 있으며 Apple 공증을 받지 않았습니다.

## Display and export · 화면과 내보내기

Choose Light, Graphite, Navy or Forest in **View → Theme**. Edit a copy of an INI template and import it to try your own palette.
**보기 → 테마**에서 화면 색상을 선택합니다. PNG는 밝은 배경이 기본이며 현재 테마 적용 옵션은 재실행 시 해제됩니다. Excel 삽입 그림은 밝은 배경을 유지합니다.

## Engineering use · 사용 범위

Quick TDR is band-limited and Eye results are simulations. Confirm engineering decisions against source data and measurements.
예제 한계값은 규격값이 아닙니다. 실제 설계 조건에 맞게 설정하고 측정 결과와 교차 검증하세요.

[MIT license](LICENSE) · [Third-party notices](third_party/NOTICE.txt) · [Copyright](COPYRIGHT.txt) · sparamview@gmail.com
