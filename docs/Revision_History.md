# SParamView · 변경 요약 / Release history

**Release for this source: [v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)** · [Release notes](Release_1.5.1.md) · [Documentation](README.md)

## v1.5.1 · 화면 테마와 PNG 출력

- Light, Graphite, Navy, Forest 테마를 전환하면 열려 있는 분석 창도 함께 바뀝니다. 마지막 선택은 재시작 후 복원됩니다.
- INI를 가져오면 사용자 폴더에 별도 사본이 생깁니다. 테마 폴더에서 사본을 수정한 뒤 다시 읽으세요.
- PNG는 기본적으로 밝은 배경을 사용합니다. 현재 테마 사용 옵션은 재시작하면 꺼집니다. Excel 그림은 밝은 배경을 유지합니다.
- 화면 테마는 CSV, Excel 수치와 NRZ Eye 계산 방식에 영향을 주지 않습니다.

## Display and export

Select a built-in palette or import an INI file. Open plots follow the selected theme. To change an imported theme, edit the stored copy and reload it.

PNG uses the light report palette unless you enable the current theme for this session. Spreadsheet images stay light. Display choices leave CSV and spreadsheet values and the NRZ Eye algorithm unchanged.

[이전 버전별 기록 / Earlier releases](https://github.com/july-rust/SParamView-Public/releases)
