# 035_08 CI 자원 효율화 통합 감사

2026-12-21 KST · [기준 main c8c2854](https://github.com/july-rust/SParamView-Public/commit/c8c2854a1220333aeab2d9b6e560e550fc51afa1)

공개 버전 자동화 변경에서 중복 제품 빌드는 관찰되지 않았다. 다음 신규 버전의
후보 → 승격 실측과 C++ 성능의 지속성은 미확정이다. 이번 감사는 기존 실행의
최종 시도와 로컬 시험을 사용했다. 재시도 비용을 포함한 청구 시간 집계는 아니다.

## 실제 실행 대조

| PR | PR C++ | main C++ | 별도 작업 |
|---|---|---|---|
| [#194](https://github.com/july-rust/SParamView-Public/pull/194) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50601909063) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50602803452) | SDK 관리 별도 실행 |
| [#195](https://github.com/july-rust/SParamView-Public/pull/195) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50605510361) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50606469832) | 없음 |
| [#196](https://github.com/july-rust/SParamView-Public/pull/196) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50614496918) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50615323769) | 없음 |
| [#197](https://github.com/july-rust/SParamView-Public/pull/197) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50619215917) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50620230522) | PR Calc 2종, main 설치 1종 |
| [#198](https://github.com/july-rust/SParamView-Public/pull/198) | [생략](https://github.com/july-rust/SParamView-Public/actions/runs/50622836869) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50623046686) | 없음 |
| [#199](https://github.com/july-rust/SParamView-Public/pull/199) | [생략](https://github.com/july-rust/SParamView-Public/actions/runs/50628270339) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50628492249) | 없음 |
| [#200](https://github.com/july-rust/SParamView-Public/pull/200) | [생략](https://github.com/july-rust/SParamView-Public/actions/runs/50629910537) | [실행](https://github.com/july-rust/SParamView-Public/actions/runs/50630103816) | 없음 |

- 위 14개 릴리즈 워크플로 모두 Python·Actions 검사 성공. 전체 제품 빌드, 후보 패키지 검증,
  배포 작업 실행은 각 0회다. main 7개 모두 CodeQL 구성 검증 성공.
- [SDK PR](https://github.com/july-rust/SParamView-Public/actions/runs/50601909085)의 Windows x64·ARM64와 macOS ARM64 로그 모두
  50288255606 재사용을 명시한다. [SDK main](https://github.com/july-rust/SParamView-Public/actions/runs/50602803865)에서만 세 SDK 저장 단계가 실행됐다.
  [SDK 코드](../tests/audit022/qt_sdk_reuse.py)의 빌드 허용 조건은 main 관리 워크플로의 수동 지정 대상이다.
- #197 Windows와 macOS PR에서 Calc 왕복 PASS. main은 macOS 설치만 성공했고 probe 빌드와 왕복 시험은 생략했다.
  [기본 브랜치 캐시 준비](CI_Calc_035_05.md)와 캐시 적중은 구분한다.
- [배포 경로](../scripts/promote_candidate.py)는 부모·트리·실행 시도·산출물 다이제스트를 검사한다.
  [035_01 기준 재집계](CI_Resources_035_04.md)의 v1.4.9 배포 반복 작업 8,414 s는 과거 비교 대상이다.
  Qt 준비 시간과 중복 합산하거나 실제 절감으로 처리하지 않는다.

## C++ 시간과 분석 범위

[035_07](CI_CodeQL_035_07.md)과 동일하게 첫 로그부터 마지막 로그까지 측정했다.
빌드는 추출 단계 시작부터 다음 단계까지, 분석은 analyze 시작부터 SARIF 요약 시작까지다.

| main | 빌드·추출 (s) | 분석·업로드 (s) | 전체 (s) |
|---|---:|---:|---:|
| #194–198 각 열 중앙값 | 504.551 | 225.773 | 782.965 |
| [#199 성공 시도](https://github.com/july-rust/SParamView-Public/actions/runs/50628492249/job/156222224376) | 387.812 | 231.680 | 654.915 |
| [#200](https://github.com/july-rust/SParamView-Public/actions/runs/50630103816/job/156226852737) | 605.022 | 298.965 | 942.017 |
| 변경 후 2건 중앙값 | 496.417 | 265.323 | 798.466 |

빌드 중앙값은 1.6% 감소했고 전체는 2.0% 증가했다. 표본 2개로 지속적인 개선이나 악화를
판정할 수 없다. #199 첫 설치 실패는 별도다. #198·199·200의 CXX 객체 출력 경로는
각 127개로 중복 없이 일치했고 추적 번역 단위 88개 전부 추출, 실패 0건이었다.
#200 세 언어 원시 SARIF 결과는 각각 0건이며 [main 조회 시점 열린 경고도 0건](https://github.com/july-rust/SParamView-Public/actions/runs/50630103816/job/156231972213)이다.

## 잔여 반복과 검증 범위

- [prepare](../.github/workflows/release-3platform.yml)에서 문서 링크 시험을 단독 실행한 뒤
  routing·promote·full_ci 경로는 같은 시험이 포함된 전체 배포 시험을 실행한다.
  [#200 단독 시험](https://github.com/july-rust/SParamView-Public/actions/runs/50630103816/job/156226726780)은
  0.008 s였다. 프로세스 시작 비용은 제외했다. 문서 전용 검사를 유지하며 이번에는 변경하지 않았다.
- 제품 변경의 PR·main 전체 검증은 남아 있다. 일반 제품 변경에는 후보 승격의 동일성 증명이 없다.
  macOS 탐색 시험의 두 비교 빌드는 서로 다른 기준 소스를 사용한다.
- 로컬 자원 8건, 승격 4건, Qt 런타임 10건, SDK 9건 통과.
  추가로 [scope 시험 함수](../tests/ci_resource_tests.py)에 PR/push, 공개/미공개,
  문서·릴리즈 워크플로·Calc 스크립트·제품 소스 포함 여부의 64개 조합을 대입했다.
  Git diff와 공개 여부는 모의 입력이다. 미공개 PR은 후보, 미공개 main은 승격,
  공개 제품 변경과 빈 diff는 전체 검증으로 분기했다.
- 다음 실제 신규 버전에서 후보와 main 트리·패키지 해시 일치, main 네이티브 빌드 0회,
  SDK 재사용 로그와 후보·배포 합산 시간을 확인한다. 측정을 위한 별도 릴리즈는 만들지 않는다.
