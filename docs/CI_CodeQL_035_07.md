# 035_07 CodeQL C++ 전체 빌드 비용

기준 main d300c2bc. 아래는 같은 main push 작업의 로그 기준 경과시간(s)이다.
빌드에는 CMake 구성, 컴파일, 링크와 동시 추출을 포함한다. 분석은 analyze 액션 시작부터
SARIF 요약 시작까지이며 전체는 첫 로그부터 마지막 로그까지다. CPU 시간이나 청구액과 구분한다.

| 병합 | 빌드·추출 | 분석·업로드 | 전체 |
|---|---:|---:|---:|
| [#194](https://github.com/july-rust/SParamView-Public/actions/runs/50602803452/job/156141467068) | 494.273 | 221.612 | 768.531 |
| [#195](https://github.com/july-rust/SParamView-Public/actions/runs/50606469832/job/156152983463) | 495.994 | 225.773 | 772.310 |
| [#196](https://github.com/july-rust/SParamView-Public/actions/runs/50615323769/job/156180795686) | 779.435 | 291.490 | 1113.774 |
| [#197](https://github.com/july-rust/SParamView-Public/actions/runs/50620230522/job/156196111367) | 504.551 | 225.755 | 782.965 |
| [#198](https://github.com/july-rust/SParamView-Public/actions/runs/50623046686/job/156204911569) | 810.683 | 298.212 | 1154.406 |

main 중앙값은 빌드 504.551 s, 전체 782.965 s다. #197 PR은 TRAP 캐시를 복원했고
main은 다운로드를 건너뛰고 새 캐시를 게시했다. 따라서 변경 효과는 main끼리 비교한다.
다섯 건 모두 CXX 객체 빌드 127건, 추적 소스 88개, 추출 경고 및 실패 0건이다.
한 소스가 여러 타깃에서 다른 정의로 컴파일될 수 있어 경로만으로 중복을 제거하지 않는다.

## 변경 및 점검

- Ubuntu CodeQL 전용 Release 구성에서 C++ 컴파일을 -O1 -DNDEBUG로 제한한다.
  최적화 전처리 분기를 유지하면서 기계어 최적화 비용을 줄이려는 설정이다.
  컴파일러 최적화 수준에 따른 차이는 가능하다. 제품 빌드와 패키지 설정은 그대로다.
- 감지한 CPU 수와 4 중 작은 값으로 두 빌드의 병렬도를 제한한다. 기존 4 CPU에서 2개 사용.
  렌더링을 실행하지 않는 이 작업에서만 글꼴 두 패키지(#198 기준 71.5 MB)를 제외한다.
- python3 tests/ci_resource_tests.py 실행 후 main에서 전체 타깃 및 별도 검증 타깃,
  ExtractedFiles와 FailedExtractorInvocations, 경고, SARIF 및 세 언어 처리 결과를 대조한다.
  소스가 바뀌면 git ls-files가 기준이다. 88개를 고정하지 않는다.
  성능 비교 시 러너 편차와 캐시 상태를 함께 기록한다.

## 첫 적용 결과

[#199 main C++ 로그](https://github.com/july-rust/SParamView-Public/actions/runs/50628492249/job/156222224376)
기준 4 CPU, TRAP 다운로드 생략, 빌드·추출 387.812 s, 분석·업로드 231.680 s,
전체 654.915 s. 기존 main 중앙값 대비 빌드 23.1%, 전체 16.4% 감소했다.
첫 시도는 Microsoft APT 저장소 HTTP 403으로 설치 단계에서 종료(7.620 s)되어 별도 집계했다.
APT 표시 다운로드는 #198의 95.0 MB에서 23.5 MB로 줄었다.
객체 빌드 목록 127건 일치, CMake TryCompile 임시 이름 정규화 후 추출 목록 133건 일치,
추적 소스 88개 전부 추출, 실패·추출 경고·C++ SARIF 결과 0건이다.
첫 측정만으로 지속적인 절감률이나 개별 변경의 기여도는 확정할 수 없다.
#199의 Python 회귀시험에서 보고된 암시적 문자열 연결 1건은 명시적 타깃 변수로 수정한다.
