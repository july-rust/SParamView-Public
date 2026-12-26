# 041_01 · SParamView 테마 INI v1

기본 파일은 [Light](../../assets/themes/Light.ini), [Graphite](../../assets/themes/Graphite.ini),
[Navy](../../assets/themes/Navy.ini), [Forest](../../assets/themes/Forest.ini)이다.
원본을 복사해 Name과 바꾸려는 색상을 편집한다. 아래 예는 Navy의 그래프 배경과 첫 번째 곡선만 바꾼다.

```ini
[Theme]
FormatVersion=1
Name=저녁
Base=Navy

[Graph]
Canvas=#0E1825

[Trace]
T01=#89E5DB
```

## 파일 규칙

- 최대 65,536 바이트, UTF-8(BOM 선택), LF 또는 CRLF. 공백 줄과 첫 비공백 문자가 세미콜론인 주석 줄을 무시한다. 행 끝 주석은 지원하지 않는다.
- 섹션과 키는 대소문자를 구분한다. 순서는 자유이며 첫 등호를 기준으로 키와 값을 나누고 양쪽 공백을 제거한다.
- Theme의 세 항목은 필수다. FormatVersion은 1, Name은 표시용 일반 텍스트(인쇄 가능한 BMP 문자 1~64자), Base는 Light, Graphite, Navy, Forest 중 하나다. Name은 파일 경로나 고유 ID로 사용하지 않는다.
- 색상은 불투명 #RRGGBB만 허용한다. 16진수는 대소문자를 구분하지 않는다. 생략한 항목은 내장 Base에서 상속한다. 사용자 테마 간 참조는 지원하지 않는다.
- 알 수 없는 섹션·키, 중복, 잘못된 값, NUL, 잘못된 UTF-8, 읽기 실패는 파일 전체 오류로 처리한다. 키나 이름을 포함하는 진단은 일반 텍스트로 표시한다.

| 섹션 | 키 | 적용 대상(순서대로) |
|---|---|---|
| Window | Window, Base, Alternate, Hover | 창, 입력·목록 배경, 교차 행, 마우스 오버 |
| Text | Primary, Muted | 본문, 보조·비활성 글자 |
| Border | Edge, Divider | 윤곽선, 구분선 |
| Selection | Accent, OnAccent | 선택 배경, 선택 글자 |
| Result | NgRow, Ok, Ng, Warning | NG 행 배경, 정상, 오류, 경고 |
| Graph | Canvas, Grid, Readout, Missing | 그래프 배경, 격자, 수치 배경, 결측값 |
| Trace | T01 ~ T12 | 논리 순서 1~12의 곡선 |

## 구현 및 검증 경계

ThemeManager의 parseIni와 loadIni는 이름과 Colors 스냅샷을 반환한다. 실패 시 빈 결과와 진단만 반환하며 화면과 저장 설정을 변경하지 않는다.
기본 메뉴와 복구 기준은 기존 내장 팔레트를 유지한다. 체크박스 이미지와 수치 표시의 파생 규칙은 Base를 따른다.
4개 완전한 파일은 Qt 리소스 `:/themes/<Base>.ini`로 포함한다. 시작·그리기 중 외부 파일을 읽지 않는다.
사용자 저장소, 가져오기 UI, 실시간 적용, 렌더링 캐시와 배포용 별도 복사본은 후속 범위다.

`si_qt_tests`의 testThemeIni에서 4종 전체 팔레트 동등성, 외부 임시 파일, 부분 상속, 형식 오류, 실패 후 복구를 확인한다.
