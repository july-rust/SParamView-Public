# 035_06 CodeQL 실행 범위와 측정 근거

기준 main 794c683c. PR #194~197의 최종 실행과 각 병합 후 push에서 언어별 1회씩, 총 24회 성공했다.
동일 이벤트에 중복된 언어 작업은 관찰되지 않았다. PR과 main은 분석 대상 ref와 결과의 용도가 다르다.
아래는 PR의 C++ 작업 로그 첫 시각부터 마지막 시각까지의 경과시간이다.

| PR | C++ job | 시간 (s) |
|---|---|---:|
| #194 | [SDK](https://github.com/july-rust/SParamView-Public/actions/runs/50601909063/job/156138673396) | 475.977 |
| #195 | [배포](https://github.com/july-rust/SParamView-Public/actions/runs/50605510361/job/156149946879) | 525.330 |
| #196 | [회귀시험](https://github.com/july-rust/SParamView-Public/actions/runs/50614496918/job/156178244191) | 469.290 |
| #197 | [Calc](https://github.com/july-rust/SParamView-Public/actions/runs/50619215917/job/156193039179) | 557.105 |

네 작업 모두 번역 단위 88개 추출, 실패 0건. 현재 분류를 과거 변경 목록에 적용하면
C++ 작업 합계 2,027.702 s를 생략할 수 있다. 병렬 실행 대기시간이나 실측 절감액은 아니다.

## 판정 기준

- 공개된 버전에서 main 대상 PR의 문서 외 변경이 배포 자동화·Calc 또는 SDK 허용 목록에 한정될 때만
  Python과 Actions를 실행한다. 이때 C++ 결과를 생성하거나 재사용했다고 표시하지 않는다.
- 제품, 헤더, CMake, 미분류 경로, RSS 전용, 릴리즈 후보, 수동 및 주간 검사, integration 직접 실행과
  main의 모든 CodeQL 실행은 세 언어를 유지한다. 기존 문서 전용 생략 조건은 유지한다.
- main은 해당 SHA의 세 카테고리와 처리 오류를 확인한다. 공개 경고 수는 별도로 확인한다.
  후보 및 배포 검사는 기존 세 작업의 성공을 요구한다.
- 자동화 허용 목록을 확장할 때 C++ 생성·컴파일 입력을 포함하지 않는다.
  python3 tests/ci_resource_tests.py로 범위 분류와 호출 조건을 확인한다.
