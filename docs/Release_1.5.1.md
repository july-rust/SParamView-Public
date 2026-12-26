# SParamView v1.5.1 — Display themes

[Published releases](https://github.com/july-rust/SParamView-Public/releases) · [v1.5.1 packages](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)

## Display and export

Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.
Copy a bundled INI template, edit its colors and import it. The app stores a private copy. Edit that copy and select Reload current theme to preview changes.

For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.

Themes cover menus, dialogs, tables, trace readouts, TDR, heatmaps, ILD, ICN and Eye diagrams. The multi-screen tests used simulated layouts. Physical monitor combinations can differ.

## Runtime and analysis

Windows x64, Windows ARM64 and macOS 15+ on Apple Silicon use shared Qt Base and Qt SVG 6.12.1. The build includes three Qt patches covering CVE-2026-124650 and CVE-2026-134946.

## Choosing a package

| Platform | Application |
| --- | --- |
| Windows x64 | SParamView_Windows_x64_v1.5.1.zip |
| Windows ARM64 | SParamView_Windows_ARM64_v1.5.1.zip |
| macOS Apple Silicon | SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg |
| Qt corresponding source | SParamView_Qt_6.12.1_Corresponding_Source.tar.gz |
| SHA-256 for the four downloads above | SHA256SUMS.txt |

Compare your download with its line in `SHA256SUMS.txt` before installation. Windows QA archives, the macOS validation ZIP and verification reports stay in GitHub Actions. The Mac app is ad-hoc signed. See the [English guide](USER_GUIDE_EN.md) or [한국어 설명서](USER_GUIDE_KO.md) for startup and verification.

## Qt source and notices

Keep the Qt source archive with these packages. The JSON receipt is inside `third_party/` on Windows and `SParamView.app/Contents/Resources/third_party/` on macOS. Copy it next to the archive when retaining the source separately. Match the archive hash to third_party/NOTICE.txt. The archive README explains offline reconstruction and shared library replacement.

## 한국어 안내

보기 → 테마에서 Light(기본값), Graphite, Navy, Forest 중 하나를 선택하세요. 열린 그래프에 즉시 적용되며 다시 실행해도 선택한 테마가 유지됩니다.

Windows는 실행 파일 옆 Themes 폴더에, macOS는 앱 내부 Contents/Resources/Themes에 기본 INI 4종이 있습니다. 원하는 파일을 복사해 편집한 뒤 가져오세요. 앱이 사용자 폴더에 저장한 사본을 수정하면 현재 테마 다시 읽기로 적용할 수 있습니다.

어두운 PNG가 필요하면 어두운 테마를 선택하고 보기 → PNG에 현재 테마 사용을 켠 뒤 저장하세요. 이 옵션은 앱을 다시 실행하면 꺼집니다. PNG 기본 출력과 Excel 삽입 그림에는 밝은 보고서용 색상을 사용합니다. 테마를 변경해도 CSV와 Excel의 수치는 그대로 유지됩니다.

세 플랫폼 모두 보안 패치 3개를 반영한 Qt 6.12.1을 사용합니다. Windows에서는 CPU에 맞는 일반 ZIP을 선택하고 macOS에서는 Apple Silicon용 DMG를 사용하세요. 설치 전에 `SHA256SUMS.txt`에서 파일명에 해당하는 해시를 확인하세요. 검증용 ZIP과 보고서는 GitHub Actions에 보관합니다. Qt 대응 소스의 복원 절차는 압축 파일 안의 README에 있습니다.


Qt 대응 소스를 따로 보관할 때는 Windows의 `third_party/` 또는 macOS의 `SParamView.app/Contents/Resources/third_party/`에서 `.tar.gz.json` 파일도 함께 복사하세요.
