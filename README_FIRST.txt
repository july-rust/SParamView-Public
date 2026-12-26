SParamView v1.5.1
=================

SParamView v1.5.1 is a reference tool for calculating and visualizing Touchstone S-parameter data. Supported S-parameter file versions: Touchstone 1.0/1.1/2.0/2.1. Y/Z/H/G are not automatically converted to S parameters.

The interface starts in English. Choose Language > Korean or Japanese to switch. Your selection is saved.
한국어로 보려면 Language > Korean을 선택하세요. 다음 실행에도 선택한 언어가 유지됩니다.

IMPORTANT NOTICE
----------------
The displayed graphs and calculated results may differ from the actual system or measurement results depending on the input data, frequency range, port/channel mapping, interpolation or approximation, and other analysis conditions.

Do not treat SParamView output as 100% accurate or authoritative. Use it as a reference for engineering review, and independently verify important decisions against the original data and trusted measurement or analysis results.

중요 안내
---------
SParamView는 제공된 Touchstone 데이터를 계산하고 시각화하는 참고용 도구입니다. 입력 데이터의 상태, 주파수 범위, 포트/채널 매핑, 보간·근사 및 기타 분석 조건에 따라 표시된 그래프와 계산 결과가 실제 시스템 또는 계측 결과와 다를 수 있습니다.

프로그램의 결과를 100% 정확하거나 절대적인 값으로 간주하지 말고 설계·검토를 위한 참고 자료로 사용해 주십시오. 중요한 판단은 원본 데이터와 신뢰할 수 있는 계측 또는 별도의 분석 결과를 통해 다시 확인하시기 바랍니다.

The title bar shows the currently selected original Touchstone filename (including extension).
Hover over the Revision selector for its full source path. Open Project rotates and clears
the previous project cache/plot/comparison state after successful import; Open Touchstone
continues to append revisions for comparison.

v1.5.1 — Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.
Copy a bundled INI template, edit its colors and import it. The app stores a private copy. Edit that copy and select Reload current theme to preview changes.

For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.

First run
---------
Verify your file against SHA256SUMS.txt. Extract the Windows ZIP before running SParamView.exe or copy the Mac app from the DMG to Applications.
Use Open Sample, review the port mapping and run QUICK ANALYSIS.
The optional Windows CLI is tools/si_cli.exe.

설치 및 첫 실행
----------------
SHA256SUMS.txt에서 파일명을 찾아 SHA-256을 확인하세요.
Windows에서는 ZIP 전체를 풀고 SParamView.exe를 실행합니다.
Apple Silicon Mac(macOS 15 이상)에서는 DMG 안의 앱을 응용 프로그램 폴더에 복사합니다.
Open Sample → Channel Mapping → QUICK ANALYSIS 순으로 예제를 확인하세요.

Packages and Qt 6.12.1 corresponding source
https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1
Illustrated guides / 그림 설명서
https://github.com/july-rust/SParamView-Public/blob/main/docs/USER_GUIDE_EN.md
https://github.com/july-rust/SParamView-Public/blob/main/docs/USER_GUIDE_KO.md

License: MIT
Third-party notices: third_party/NOTICE.txt
Contact: sparamview@gmail.com
