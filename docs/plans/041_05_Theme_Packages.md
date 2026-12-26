# 041_05 · 기본 테마 배포 검증

Windows x64·ARM64 사용자 ZIP의 `Themes/`와 macOS ARM64 ZIP·DMG의
`SParamView.app/Contents/Resources/Themes/`에 Light, Graphite, Navy, Forest
INI 원본을 포함한다. 기본 팔레트와 내보내기용 Qt 리소스는 유지한다.
사용자가 가져온 사본은 사용자별 앱 데이터에 남으며 배포물에 넣지 않는다.

- CMake 설치와 별도의 Qt 6.12.1 시험 패키지에 같은 네 파일을 복사한다.
- 정식 패키지 경로에서는 tests/audit022/package_docs.py가 서명 전 리소스를 준비한다.
  Windows ZIP과 macOS 압축 해제본·마운트된 이미지에서 파일 목록과 원본 바이트를
  대조한다. 검증 JSON의 theme_hashes에 SHA-256을 기록한다.
- [한국어](../USER_GUIDE_KO.md)와 [영어](../USER_GUIDE_EN.md) 설명서 2절의
  Evening 예제는 Navy의 Canvas와 T01만 바꾼다. [규격](041_01_Theme_INI.md)과
  [사용자 사본 처리](041_03_Theme_Menu.md)를 함께 참고한다.

검증 브랜치는 기존 버전 번호를 유지한다. 공식 버전 전환과 공개 배포는 별도 작업이다.
