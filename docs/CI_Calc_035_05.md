# 035_05 LibreOffice 설치와 스프레드시트 검증

[v1.4.9 후보 macOS 로그](https://github.com/july-rust/SParamView-Public/actions/runs/50583166616/job/156082476637)에서
Homebrew 다운로드 시작은 05:24:01.879 UTC, 완료는 06:16:08.172 UTC였다.
설치 단계 3,132 s 중 약 3,126 s가 다운로드 구간이었다. 이 한 건으로 평균 절감량을 추정하지 않는다.

- Windows x64와 macOS ARM64에서 기존 설치의 버전 응답을 먼저 확인한다.
  없으면 Chocolatey 또는 Homebrew를 사용한다. 준비 단계 제한은 8분이다.
  초과하면 검증 실패로 처리한다. 이 값은 운영상 상한이며 예상 소요 시간이 아니다.
- macOS는 Homebrew가 지정한 설치 파일 하나만 OS, 아키텍처, SHA-256별로 캐시한다.
  복원 파일이 다르면 폐기하고 Homebrew로 다시 받는다. 사용자 프로필과 결과는 재사용하지 않는다.
- 공개 버전에서 설치 액션 또는 Calc 시험 스크립트와 기존 라우팅·문서 파일만 변경한 PR은
  두 플랫폼에서 Qt 없이 si_spreadsheet_probe만 빌드한다. main에서는 PR 전용 캐시를
  다른 PR이 읽을 수 없으므로 macOS 기본 브랜치 캐시만 준비한다.
- 제품 변경과 신규 후보는 기존 전체 시험에서 빌드한 실행 파일을 사용한다.
  Windows ARM64와 승격 작업에 추가 설치하지 않는다.
- GitHub Actions에서 Calc 미설치, 자동화 미완료는 UNVERIFIED와 종료 코드 2,
  비교 실패는 FAIL과 코드 1이다. 32행의 텍스트 128개와 포트 128개,
  수식 대조군과 저장 후 재입력을 검사한다. Excel과 수동 대화상자는 검증 범위 밖이다.

저장소 루트에서 python3 tests/ci_resource_tests.py 로 분기를 확인한다.
설치 단계 소요 시간, Verified cached LibreOffice installer 로그, results.json의
버전과 PASS를 함께 확인한다. 캐시 저장만으로 재사용이 입증되지는 않는다.
