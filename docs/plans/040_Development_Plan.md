# SParamView v1.5.1 다크모드 개발 계획과 040_01 감사 기록

2026-12-23 KST · 기준 [v1.5.0 main 38861ab](https://github.com/july-rust/SParamView-Public/tree/38861ab343284a64a8b17234c3c89dd8f6c33707)

## 명령 기준표

039_11에서 재검토한 17단계 안을 기준으로 삼는다. 040_01 감사는 아래에, [040_02 색상 설계 및 검산](040_02_Theme_Design.md)은 별도 문서에 기록한다. 단계별로 시작 전 범위 대조, 해당 시험과 문서 갱신, 변경 검토, 병합 및 main 확인을 수행한다. 변경 이력은 PR과 main 커밋을 연결해 추적한다. 명령 추가·삭제·분할·통합 시 먼저 사유와 영향을 보고하고 승인을 받는다.

| 명령 | 작업 | 완료 판단 근거 |
|---|---|---|
| 040_01 | SParamView 전체 GUI 및 그래프 색상 구조 전수 감사·다크모드 적용 범위 확정 | 아래 원장, 비문자열 경로, 출력 경계와 후속 담당 대조 |
| 040_02 | Light·Graphite·Navy·Forest 4개 테마 색상 체계 및 GUI·그래프 가독성 설계 | 역할별 색상표, 실제 배경 조합별 대비, Light 호환 범위 |
| 040_03 | 공통 Theme Manager 및 4개 테마 색상·스타일 관리 구조 구축 | 공통 팔레트·스타일과 독립 렌더링 색상 전달 시험 |
| 040_04 | 실시간 테마 전환·사용자 설정 저장 및 복원·시작 화면 안정화 | 열린 창 갱신, 재시작, 잘못된 값 복구 및 자동 실행 격리 |
| 040_05 | 메인 GUI·메뉴·툴바·파일 목록·결과표 다크모드 적용 | 선택·교차 행·판정 셀 및 기존 데이터 유지 |
| 040_06 | 환경 설정·Port Mapping·Batch Mapping 및 입력 대화상자 다크모드 적용 | 입력·선택·오류·취소·저장 경로 |
| 040_07 | 아이콘·체크박스·버튼 이미지·Tooltip 및 공통 GUI 상태 표시 개선 | 6개 SVG 상태와 탐색 아이콘, 활성·비활성 식별 |
| 040_08 | RL·IL·NEXT·FEXT 그래프 및 최대 12개 Trace 다크모드 적용 | 12색 순환, 범례·방향·강조·제한선 일치 |
| 040_09 | Marker·Cursor·Hover 수치 정보 및 그래프 상호작용 표시 다크모드 적용 | 좌표·단위 유지, 선택·마커·읽기창 식별 |
| 040_10 | TDR·Heatmap 및 임피던스 분석 화면 다크모드 적용 | 영점·한계·결측값·마진 부호 및 색 순서 |
| 040_11 | ILD·ICN 분석 그래프 및 결과 표시 다크모드 적용 | 패널별 계열과 다국어 범례 일치 |
| 040_12 | Eye Diagram 다크모드 적용 및 렌더링 캐시·화면 배율 검증 | 중첩파형·기준선·비동기 화면 갱신 확인 |
| 040_13 | PNG Export 화면·출력 테마 분리 및 전체 Export 결과 무결성 검증 | 기본 Light 및 현재 테마, XLSX·CSV 보존 |
| 040_14 | 전체 테마 가독성·색상 정합성·GUI 기능 및 성능 통합 검증 | 4종 전환 왕복, EN/KO/JA, 분석값 및 과도한 지연 점검 |
| 040_15 | Windows x64·ARM64·macOS ARM64 HiDPI 및 다중 모니터 환경 검증 | 배율·창 이동 증거와 실제 장비 검증 범위 구분 |
| 040_16 | SParamView v1.5.1 버전 전환·문서 정합성·CodeQL 및 공식 릴리즈 후보 통합 검증 | 후보 버전·문서·보안 검사 및 배포물 검증 |
| 040_17 | SParamView v1.5.1 공식 릴리즈 및 3개 플랫폼 배포 후 최종 무결성 검증 | 검증된 후보와 게시 파일 대조 |

## 040_01 전수 조사

기준 커밋의 src 52개와 include 9개 C++ 파일, assets 12개를 목록으로 확인했다. 자산 중 SVG 6개, QRC 2개, RC 1개를 텍스트로 조사했다. ICO는 앱 식별용으로 유지하고 글꼴 및 라이선스는 색상 집계에서 제외했다. tests는 회귀 의존성만 확인했다. archive와 문서 이미지도 실행 대상에서 제외했다. 별도 UI·QML·QSS 파일은 없다. 아래 행 번호는 모두 기준 커밋 기준이다.

### 고정 색상 원장

소스 8개에서 132회, SVG 6개에서 16회, 합계 148회이며 전체 중복 제거 시 53색이다. 아래 표는 파일별 첫 등장 순서다. Qt 상수·수치 생성·투명도·Excel ARGB는 별도 관리한다.

| 경로 | 출현 | 고유 | 색상 |
|---|---:|---:|---|
| assets/checkbox/checked.svg | 3 | 2 | #006c70, #ffffff |
| assets/checkbox/disabled-checked.svg | 3 | 3 | #d4dce5, #8b9aab, #526579 |
| assets/checkbox/disabled-partial.svg | 3 | 3 | #d4dce5, #8b9aab, #526579 |
| assets/checkbox/disabled-unchecked.svg | 2 | 2 | #edf2f7, #8b9aab |
| assets/checkbox/partial.svg | 3 | 2 | #006c70, #ffffff |
| assets/checkbox/unchecked.svg | 2 | 2 | #ffffff, #526579 |
| src/gui/analysis/analysis_windows.cpp | 14 | 9 | #c75b44, #176eae, #e26c32, #8b4cb8, #236db6, #d47a24, #128b76, #aa6b24, #246cad |
| src/navigation.cpp | 2 | 2 | #8396aa, #006c70 |
| src/plot.cpp | 29 | 21 | #008f91, #7c5ce7, #ee8652, #3178c6, #e05273, #88942c, #269c70, #995ca4, #93502d, #44546a, #a1336b, #30603b, #172e47, #64758b, #a43f38, #e9eef4, #d44851, #e8eef4, #8396aa, #cc3f50, #b8c7d7 |
| src/plot_readout.hpp | 3 | 3 | #142c40, #ffffff, #7994aa |
| src/theme.cpp | 75 | 15 | #8b9aab, #20374f, #f1f5f9, #526579, #ffffff, #edf2f7, #006c70, #a5b4c3, #607286, #c2ceda, #b8c7d7, #e0f1f1, #d4e9e9, #e5edf4, #e2ebf3 |
| src/window.cpp | 2 | 2 | #f8fafc, #b8c7d7 |
| src/window_results.cpp | 4 | 4 | #fff0f1, #c6374a, #00856c, #6d7f94 |
| src/window_ui.cpp | 3 | 3 | #6f8297, #172e47, #64758b |

기준 커밋에서 재현하는 명령은 다음과 같다.

```sh
git ls-files src include assets
git grep -hoE '#[0-9a-fA-F]{6}\b' -- src include assets/checkbox | sort | uniq -c | awk '{n+=$1} END {print NR,n}'
git grep -nEi 'palette|styleSheet|QColor|QBrush|QPen|QPainter|setAlpha|Qt::(white|transparent)|foreground|background|rgb=|grab\(|graphImage|paintGraph|QIcon' -- src include
```

### 화면별 적용 경계와 회귀 위험

| 담당 | 근거 | 적용 범위와 확인 사항 |
|---|---|---|
| 03–04 | src/main.cpp 20–45, src/theme.cpp 89–190, src/user_preferences.hpp | 현재 시작 시 applyLightTheme가 Fusion, 로캘, 폰트, 팔레트, QSS, 필터를 함께 설정한다. 초기화와 반복 전환을 분리한다. 최초·오류 복구 기본값은 Light로 잡고 사용자 설정은 프로젝트와 분리한다. 자동 시험의 설정 오염 및 첫 화면 섬광을 확인한다. |
| 03, 05 | src/theme.cpp 110–177 | Active·Inactive·Disabled 각 18개 명시 역할과 전역 QSS를 함께 변경한다. 메뉴·상태줄·버튼·입력·팝업·목록·헤더·탭·분할선·그룹·진행률·툴팁을 포함한다. 미지정 Fusion 상태인 포커스, 스크롤바, 화살표와 키보드 선택도 실화면에서 확인한다. |
| 05 | src/window.cpp 19–32, src/window_ui.cpp 256, 465–467, 680, 727–789, src/window_workspace.cpp 73 | 설정 구획 배경·테두리, 브랜드 HTML과 QSS, 안내문을 별도 갱신한다. 채널·리비전·비교표·결과표와 확대 화면을 포함한다. 전역 포함 setStyleSheet 9곳 중 제어줄·탭·요약·표 글꼴 4곳은 크기·간격 전용이므로 보존한다. |
| 05 | src/window_results.cpp 39–54 | NG 행 배경, 10열 OK·NG·기타 전경 브러시는 기존 셀에 저장된다. 재분석 없이 갱신하고 선택·호버 해제 후 원래 상태를 복구한다. 판정 문자열을 유지한다. |
| 06 | src/window_mapping.cpp 471–888, src/window_export.cpp, src/window_project.cpp, src/navigation.cpp 228, src/startup_failure.hpp, src/ui_language.hpp | 신호 종류·종단·매핑·축 범위·내보내기·프로젝트 저장 확인·오류·파일 대화상자와 분석 창 입력부는 전역 스타일 상속 대상이다. 초기화 전 오류 처리는 테마 관리자에 의존시키지 않는다. OS 창 장식은 제외한다. |
| 07 | src/theme.cpp 14–87, 154–162, assets/checkbox.qrc | 파일 탐색 6종을 투명 바탕에 일반·비활성 각 1/2/3배로 그린다. Show 시 설치하므로 열린 창도 갱신한다. 체크·해제·부분 선택 각각 활성·비활성 SVG를 체크박스와 항목 뷰 양쪽에서 확인한다. |
| 08 | src/plot.cpp 6–10, 326–348, 480–613, src/navigation.cpp 29–34, 268–279 | 흰 캔버스, 제목·축·눈금·격자·범례·제한선과 곡선을 함께 갱신한다. 논리 키별 12색 순환이며 데이터 개수 제한을 추가하지 않는다. 역방향 점선, 비강조 알파 85와 범례를 동기화한다. 캐시 키가 크기·DPR·축만 확인하므로 전환 시 invalidateGraph가 필요하다. |
| 09 | src/plot.cpp 558–565, src/navigation.cpp 282–286, src/plot_readout.hpp 16–17 | 전역 마커 채움과 로컬 흰 채움, 십자선, 드래그 선택 RGBA(0,108,112,35), 공통 읽기창의 본문·배경·경계를 분리한다. ILD·ICN·Eye에도 같은 읽기창이 있다. |
| 10 | src/plot.cpp 373–377, 410–464, 488–506 | TDR 불가 경고·영점·임피던스 제한선과 비TDR 히트맵을 구분한다. NaN, 음수 마진, 양수·0 마진 RGB 보간, 일반 HSV 및 IL 반전 순서를 보존한다. |
| 11 | src/gui/analysis/analysis_windows.cpp 286–411, 470–559, src/ui_language.hpp | 팔레트 기반 바탕·문자·축과 고정 계열색이 혼재한다. ILD 원본·피팅·편차·경고, ICN NEXT·FEXT·합계 및 경로별 HSV를 구분한다. 범례에 파랑·주황·전경색이 명시되어 있어 번역과 실제 색을 함께 확인한다. |
| 12 | 같은 파일 567–688, 744–875, 933–998, 1044–1046 | Eye·파형·응답 패널, 중첩 RGBA(38,126,197,95), 임계·기준선·커서를 포함한다. 정적 레이어와 비동기 키는 팔레트를 비교한다. 팔레트 외 색상 변경도 키에 반영하고 전환 전 작업이 늦게 끝나도 이전 화면이 재표시되지 않게 한다. |

### 13단계 출력 계약

- 메인 PNG는 src/window_export.cpp 78 → src/plot.cpp 619–624의 graphImage → paintGraph 경로다. 화면도 같은 그리기 함수를 쓴다. 출력 요청 때 Light 기본 또는 사용자가 선택한 현재 테마를 고정한다. 전역 팔레트를 잠시 바꾸지 않는다.
- ILD·ICN은 analysis_windows.cpp 2264, 2646의 grab으로 화면을 캡처한다. 독립된 출력 색상으로 그릴 수 있어야 한다. Eye는 712–722, 3237–3238, 3387–3391의 패널 스냅샷과 바깥 배경·문자색을 함께 고정한다. 저장 중 테마 변경, 크기·축·라벨·메타데이터 및 화면 전용 오버레이 유입을 검사한다.
- Excel은 src/report.cpp 450의 graphImage를 Light로 유지한다. 617의 ARGB FFFFFFFF, FF172E47, FFD8F1E7, FFFFDDE0는 문서 전용이다. CSV 값·순서·형식은 유지한다. src/window_validation.cpp의 UI 검증 캡처는 실제 화면 테마를 기록한다.

### 가독성 기준선과 시험 범위

흰 배경의 불투명 sRGB 값을 선형화하고 상대 휘도 가중치 0.2126, 0.7152, 0.0722를 적용했다. 밝은 쪽과 어두운 쪽의 휘도에 각각 0.05를 더한 뒤 나눈 이론치다. 측정된 화면 픽셀과는 차이가 있을 수 있다.

| 대상 | Light 대비 |
|---|---:|
| 기본 문자 #20374f | 12.20 대 1 |
| 보조 문자 #64758b | 4.71 대 1 |
| 입력 경계 #b8c7d7 | 1.72 대 1 |
| 12개 곡선 색상 순서 | 3.93, 4.62, 2.57, 4.53, 3.73, 3.32, 3.46, 4.75, 6.13, 7.71, 6.56, 7.34 대 1 |

주요 문자 7, 보조 문자와 주요 곡선 4.5, 식별에 필요한 경계 3 대 1을 02단계 설계 검토 목표로 둔다. Light 곡선 5개가 목표 미만이다. 기존 Light 출력 호환과 화면 개선을 분리해 결정한다. 반투명·중첩·선택 상태는 합성 후 평가한다. 색만으로 상태를 구분하지 않도록 문자·선종·마커도 유지한다.

tests/qt_tests.cpp의 Light 팔레트·SVG 픽셀 시험과 tests/navigation_tests.cpp의 판정 셀 검사를 유지하고 새 테마 시험을 분리한다. 040_01은 정적 조사다. 실제 테마 구현·화면 판독·성능·배율·배포 시험은 해당 명령에서 판정한다. 계산식, 판정 기준, 프로젝트 형식, Qt SDK, COM, PAM4 및 IBIS-AMI는 변경 범위 밖이다.

## 040_03 공통 테마 관리

[ThemeManager](../../src/gui/theme_manager.hpp)의 colors(id)는 [설계표](040_02_Theme_Design.md)의 18개 역할과 T01–T12를 값으로 반환한다. 기본값과 잘못된 ID는 Light다. 화면용 작업은 요청할 때 이 값을 복사해 전달한다. trace(0)은 T01, trace(12)는 다시 T01이다. readoutText와 readoutBorder는 Light 예외를 포함한다. 기존 출력 경로는 유지한다.

[구현](../../src/theme.cpp)에서 applyLightTheme는 시작할 때 로캘·Fusion·글꼴·필터를 설정한다. 이후 GUI 스레드는 ThemeManager::apply(app, id)로 팔레트와 공통 QSS만 교체할 수 있다. Light의 Disabled Base는 기존 시험에 따라 흰색을 유지하고 비활성 입력 배경은 QSS에서 alt를 사용한다. 파일 탐색 버튼의 눌림 배경은 기존 어두운 아이콘을 고려해 hover를 사용한다. 아이콘과 SVG 교체는 07단계에 속한다.

[qt_workers_and_labels](../../tests/qt_tests.cpp)의 testThemeManager는 네 테마의 팔레트 그룹과 스타일 치환을 확인한다. 별도 QImage에 캔버스와 12색을 그리며 Navy 요청을 고정한 뒤 테마 변경 전후의 픽셀 및 앱 상태를 비교한다. 마지막에 Light로 복귀한다. 실제 그래프와 출력 파일 검증은 08–13단계에서 수행한다. 사용자 설정과 전환 메뉴는 04단계에 연결한다.

## 040_04 실시간 전환과 시작 설정

보기 → 테마(View → Theme)에서 Light, Graphite, Navy, Forest를 선택한다.
선택과 동시에 열린 창의 공통 팔레트와 QSS를 바꾸며 창이나 분석 세션을 다시 만들지 않는다.
개별 위젯의 고정색, 그래프와 출력은 05–13 단계에서 처리한다.

사용자 INI의 `ui/v1/theme`에 영문 이름을 저장한다. 없으면 Light를 사용하며
인식할 수 없는 값은 해당 키만 Light로 복구한다. 읽기 오류 시 덮어쓰지 않는다.
저장 실패 시 현재 화면은 유지하고 경고를 기록한다. 자동 실행은 이 키를 읽거나 쓰지 않는다.
시작 시 자동 실행 여부를 결정한 후 처음부터 선택한 색을 적용하고 그 다음 메인 창을 생성한다.

[header_project_buttons](../../tests/header_ui_tests.cpp)는 임시 설정 경로에서 열린 메인 창과
대화상자의 전환·입력 보존, 별도 프로세스의 Navy 복원과 표시 전 팔레트·메뉴 선택,
자동 실행 격리 및 잘못된 값 복구를 확인한다. 오프스크린 시험은 OS 합성기의 실제 섬광을 측정하지 않는다.

### 040_04 후속 검증

[main 실행 1031](https://github.com/july-rust/SParamView-Public/actions/runs/51223590081)에서
CodeQL 분석 3개가 업로드됐지만 C++ 경고 #1139가 있었다. 헤더 검사와 시작·복원 검사를
분리하고 각 함수의 역할을 기록했다. 분석 작업 성공 여부와 열린 경고 수를 별도로 확인한다.

macOS RSS 시험에서 종료 경계의 빈 표본과 뒤이은 프로세스 소멸이 관찰됐다.
두 번 연속 RSS와 VMS가 0이면 종료 플래그 외에 즉시 확인한 좀비 상태 또는
동일 PID의 소멸과 커널 ESRCH를 확인한다. 자식 회수가 확인될 때만 종료 경계로
분류한다. 실행 중이거나 권한 오류, PID 불일치, 회수 실패인 경우 측정 실패를 유지한다.
[시험](../../tests/test_stress_test.py)에 이 경계를 추가했다. 실행기 배정 실패는 시험 결과와 별도로 확인한다.

## 040_05 메인 화면과 결과표

메뉴·상태줄과 헤더 도구 버튼은 공통 스타일을 상속한다. 메뉴바 누름·비활성, 설정 구획, 브랜드와 버전, 안내문, 표 격자와 모서리도 같은 테마에서 갱신한다. 채널 목록과 리비전 비교표에 결과표와 같은 교차 행을 적용한다. 확대 시에도 기존 위젯을 사용한다.

결과표는 원본 셀의 브러시와 판정 문자열을 유지한다. refreshResults에서 NG 행에만 배경을 넣는 규칙을 이용해 화면에서 선택, NG, 호버, 교차 행 순으로 표시한다. 판정 열의 OK·NG·기타는 각각 ok·ng·muted를 사용한다. 테마 전환에 따른 재분석이나 셀 재생성은 없다.

si_header_ui_tests에서 네 테마 전환 중 선택·수치·원본 판정색, 교차 행 설정과 안내문 색, 실제 delegate의 NG 호버·선택·해제 배경을 검사한다. 기존 1,000행 원본 브러시 검사는 그대로 둔다. 아이콘과 체크 표시 자산은 040_07에서 다룬다.

## 040_06 환경 설정과 매핑·입력 대화상자

환경 설정 패널과 매핑 스크롤 영역은 window를 사용한다. 입력란·콤보·숫자 입력과 대화상자의 목록·표는 포커스를 accent 테두리로 표시한다. 자리표시자는 muted, 매핑 경고문은 warning이다. 단일·일괄 매핑이 공유하는 표에는 교차 행을 적용하고 셀 편집기의 세로 여백을 줄였다. 신호 종류, TDR, 축 범위, 내보내기, 파일 선택과 저장 확인은 기존 Qt 공통 스타일을 상속한다. 시작 실패 처리, 분석과 저장 형식은 유지한다.

- header_project_buttons에서 설정값과 입력 배경을 네 테마로 확인한다.
- mapping_fallback_gui에서 직접 입력한 채널명과 선택 행, 경고색 및 선택색을 전환 전후 비교하고 Navy에서 극성 오류 후 행 보존과 저장을 확인한다.
- workspace_layout의 기존 일괄 가져오기에서 Forest로 신호 확인·매핑·잘못된 파일 안내 창의 배경을 확인한다. 저장·일부 취소·전체 취소·신호 확인 취소를 거친다. 테마 변경은 측정 구간 밖에서 수행하고 Light로 복귀한다.

## 040_07 공통 상태와 탐색 아이콘

Light SVG 6개는 원본을 유지한다. Graphite·Navy·Forest에는 18×18 SVG를 각각 6개씩 내장한다. 체크박스와 항목 뷰가 같은 경로를 사용한다. 선택 행에서도 체크와 가로획을 구분하도록 활성 선택 상자에 onAccent 외곽선을 넣었다. 비활성은 alt 바탕에 edge 테두리와 muted 기호를 쓴다.

파일 대화상자를 표시하거나 스타일을 바꿀 때 탐색 버튼 6종을 1·2·3배로 다시 그린다. 선택은 accent/onAccent, 비활성은 alt/muted다. 선택되지 않은 탐색 버튼의 누름은 일반 아이콘을 유지하므로 hover/ink와 accent 테두리를 쓴다. 일반 버튼과 주요 버튼의 누름·호버, 키보드 포커스 및 툴팁 팔레트도 테마에 맞춘다.

si_qt_tests의 testCommonControls는 열린 파일 창의 아이콘 모드와 배율, 툴팁의 비활성 창 팔레트, 실제 체크박스와 목록 행의 세 상태를 활성·비활성으로 검사한다. Graphite → Navy → Forest → Light 순으로 전환한다. 기존 Light 픽셀 검사는 유지한다.
