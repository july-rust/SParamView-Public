# SParamView v1.5.1

[v1.5.1 다운로드](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [v1.5.1 릴리즈 노트](docs/Release_1.5.1.md) · [최신 공식 릴리즈](https://github.com/july-rust/SParamView-Public/releases/latest) · [전체 문서](docs/README.md)

SParamView는 Touchstone S-parameter 데이터를 열고 채널 기준으로 분석하는 C++20 / Qt 6 데스크톱 프로그램입니다.

> **중요 안내**
> SParamView는 제공된 Touchstone 데이터를 계산하고 시각화하는 참고용 도구입니다. 입력 데이터의 상태, 주파수 범위, 포트/채널 매핑, 보간·근사 및 기타 분석 조건에 따라 표시된 그래프와 계산 결과가 실제 시스템 또는 계측 결과와 다를 수 있습니다. 프로그램의 결과를 100% 정확하거나 절대적인 값으로 간주하지 말고 설계·검토를 위한 참고 자료로 사용해 주십시오. 중요한 판단은 원본 데이터와 신뢰할 수 있는 계측 또는 별도의 분석 결과를 통해 다시 확인하시기 바랍니다.

## 주요 기능

- Touchstone 파일 및 `.siproject` 프로젝트 열기
- Single-ended / Differential 채널 매핑
- Return Loss (RL / S11 / Sdd11)
- Insertion Loss (IL / S21 / Sdd21)
- NEXT / FEXT 분석
- Quick TDR 표시
- 히트맵, ILD, ICN 및 NRZ Eye 시뮬레이션
- 결과표 확인 및 내보내기 워크플로

Quick TDR은 제한된 주파수 대역을 이용한 추정값이며 계측기 TDR 측정을 대체하는 값으로 해석하면 안 됩니다.

## 첫 실행

처음 실행하면 영어로 표시됩니다. **Language → Korean**을 선택하면 즉시 한국어로 바뀌고 다음 실행에도 유지됩니다. 영어로 돌아가려면 **Language → English**를 선택하세요.

[한국어 사용자 설명서](docs/USER_GUIDE_KO.md) · [그래프 커서와 마진 계산](docs/037_graph_readout.md)

Windows는 CPU에 맞는 ZIP을 풀고 SParamView.exe를 실행하세요. Apple Silicon Mac(macOS 15 이상)은 DMG 안의 앱을 응용 프로그램 폴더에 복사합니다. 먼저 SHA256SUMS.txt와 대조하세요.

**Open Sample → Channel Mapping → QUICK ANALYSIS** 순으로 진행합니다. 실제 파일을 열 때는 커넥터 양쪽 포트 번호와 차동 극성을 확인하세요.

![결과표에서 마진 비교](docs/images/13_Results.png)

**결과표 읽기** — 첫 행의 DATA2 반사 마진은 −0.721 dB입니다. 같은 채널이라도 삽입 손실은 +0.126 dB로 통과합니다. 분석 항목과 주파수를 함께 확인하세요.

## 테마와 출력

보기 → 테마에서 Light, Graphite, Navy, Forest를 선택하세요. 기본 INI를 복사해 수정한 다음 가져옵니다. 앱에 저장된 사본을 편집한 뒤 현재 테마 다시 읽기를 선택하면 바로 반영됩니다.

PNG는 밝은 배경이 기본입니다. 보기 → PNG에 현재 테마 사용을 켜면 이번 실행 동안 화면 색상을 사용합니다. Excel 삽입 그림은 밝은 배경을 유지합니다.

## 개발 환경과 라이선스

C++20, CMake, Qt 6.12.1 공유 라이브러리를 사용합니다. 수정된 Qt 대응 소스는 공식 릴리즈에서 받을 수 있습니다.

[MIT](LICENSE) · [Qt / LGPL](third_party/NOTICE.txt) · sparamview@gmail.com
