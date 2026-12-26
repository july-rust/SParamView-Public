# SParamView v1.5.1

[v1.5.1 다운로드](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [v1.5.1 릴리즈 노트](docs/Release_1.5.1.md) · [최신 공식 릴리즈](https://github.com/july-rust/SParamView-Public/releases/latest) · [전체 문서](docs/README.md) (공식 발행 후 태그 링크 활성화)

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

## 사용설명서

- [전체 문서 색인 — 현재 문서 및 역사적 개발 기록](docs/README.md)
- [한국어 사용자 설명서](docs/USER_GUIDE_KO.md)
- [English User Guide](docs/USER_GUIDE_EN.md)
- [전체 변경 이력](docs/Revision_History.md)
- [개발 이력 (COM 보관)](docs/Channel_Analysis_Development_Plan.md) · [COM 보관 내역](archive/com/README.md)
- [v1.4.0 개발 이력 및 012_62 마무리](docs/Development_Plan_012_v1.4.0.md)

### v1.5.1 변경 사항

- 보기 → 테마에서 Light(기본값), Graphite, Navy, Forest 중 하나를 선택하세요. 열린 그래프에 즉시 적용되며 다시 실행해도 선택한 테마가 유지됩니다.
- 기본 INI를 복사해 색상을 편집한 뒤 가져오세요. 앱이 사용자 폴더에 사본을 저장합니다. 사본을 수정하면 현재 테마 다시 읽기로 적용할 수 있습니다.
- 어두운 PNG가 필요하면 어두운 테마를 선택하고 보기 → PNG에 현재 테마 사용을 켠 뒤 저장하세요. 이 옵션은 앱을 다시 실행하면 꺼집니다. PNG 기본 출력과 Excel 삽입 그림에는 밝은 보고서용 색상을 사용합니다. 테마를 변경해도 CSV와 Excel의 수치는 그대로 유지됩니다.
- [Release notes](docs/Release_1.5.1.md)

### v1.5.0 변경 사항

- 세 플랫폼의 공유 라이브러리를 Qt 6.8.5에서 Qt 6.12.1로 전환합니다. 대응 소스에 보안 패치 3개와 오프라인 복원 절차를 포함합니다.
- [Release notes](docs/Release_1.5.0.md)

### v1.4.10 변경 사항

- 그래프 위로 마우스를 옮기면 클릭 없이 수치를 확인할 수 있습니다. RL·IL·NEXT·FEXT는 가장 가까운 표시 곡선의 값과 제한선이 있는 구간의 마진을 보여 줍니다. TDR은 시간과 임피던스 또는 반사계수를 표시합니다. 히트맵·ILD·ICN·Eye에서도 각 그래프에 맞는 수치를 확인할 수 있습니다.
- [릴리즈 노트](docs/Release_1.4.10.md).

### v1.4.9 변경 사항

- macOS에서 여러 파일을 열거나 새 프로젝트를 만들 때 저장 확인창의 응답성을 개선했습니다. ILD PNG 내보내기를 백그라운드로 옮기고 캐시 접근 검사와 보간 연산의 오버플로 방지를 강화했습니다. COM은 보관 처리하여 빌드와 계산에서 제외했습니다.
- [릴리즈 노트](docs/Release_1.4.9.md).

### v1.4.8 변경 사항

- Eye 결과를 승인하기 전에 원본 및 Fourier 보간 RX 파형의 선형 범위를 모두 검증하고, CSV/PNG 계산 메타데이터를 일치시키며, Width/Height 계산식을 변경하지 않고 Eye CSV 직렬화 및 PNG 렌더링·저장을 비동기 처리하여 저장 중 GUI 응답성을 개선합니다.
- [릴리즈 노트](docs/Release_1.4.8.md).

### v1.4.7 변경 사항

- 제한된 Fourier Sub-sample 보간과 임계값 교차점 보정을 통해 NRZ Eye Width 계산 정밀도를 개선합니다. 선형 위상이 엄격히 검증된 경우 위상 인지 보간을 사용하고, 조건을 충족하지 않으면 복소 선형 보간으로 Fallback합니다.
- Eye 진단에 실제 위상 보간 사용 여부, FFT/UI 및 Brick-wall 시뮬레이션 한계를 명확히 표시하고 EN/KR/JP 표현을 정리했습니다.
- 숨겨진 TDR Reflection CheckBox의 Qt 소유권 결함을 수정했습니다. 기존 Eye Height, TDR, ILD 및 ICN 수치 동작은 유지합니다.
- [릴리즈 노트](docs/Release_1.4.7.md) · [독립 Eye 수치 검증](docs/qualification/031_02_Eye_Accuracy_Qualification.md).

### v1.4.6 변경 사항

- CheckBox 대비를 개선하고 이전 실행에서 남은 Cache 정리를 대화형 창 생성 이후로 분리합니다. 계산 알고리즘, 기본 설정 및 파일 형식은 변경하지 않습니다.
- [릴리즈 노트](docs/Release_1.4.6.md) · [Hotfix PR #147](https://github.com/july-rust/SParamView-Public/pull/147).

### v1.4.5 변경 사항

- 파일 및 Export 보호, 프로젝트/Preset 크기 제한, Cache 소유권과 무결성 강화, Touchstone/Mapping·ICN 적분·Eye 검증 범위별 수정.
- 보안 Backport를 적용한 Qt 6.8.5 Runtime 및 Windows x64/ARM64, Apple Silicon macOS 15 이상 배포. COM은 개발 보류.
- [정식 릴리즈 노트](docs/Release_1.4.5.md) · [최종 검증](https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7534585221) · [Release CI](https://github.com/july-rust/SParamView-Public/actions/runs/48199002037).

### v1.4.4 변경 사항 — 020 / 021

- 원본 Touchstone 및 기존 CSV를 보호하며 잘못된 출력 경로와 저장 실패를 차단합니다.
- 명시적 파일 열기마다 전체 SHA-256을 검증하고 Cache v8 헤더·메타데이터·Payload·Trace Slice를 검사합니다. 손상 또는 이전 버전 캐시는 재생성합니다.
- dB 포함 경계의 반올림 오차를 보정하고 분석 실패 시 이전 결과의 정상 Export를 차단합니다. ICN/Eye 별도 수치 감사 후속 항목은 남아 있으며 COM은 보류합니다.
- [릴리스 노트](docs/Release_1.4.4.md) · [021 검증](docs/021_Source_Cache_Integrity.md).

### v1.4.3 변경 사항

- Auto Analysis/Auto Preview 성공 시 실제 계산에 사용한 설정값을 Manual 영역에 반영합니다. 다른 항목을 수정해도 수정하지 않은 주파수 및 ICN 수치 설정은 계산 정밀도를 유지합니다. 가정값을 검토한 후 실제 조건을 입력하십시오. PHY Profile은 제거되었으며 Eye overlay 세로축에는 TX incident 전압 범위를 포함합니다. Eye overlay는 전체 주기적 Frame에서 최대 64개의 실제 2 UI 파형을 선택하며, 존재하는 인접 비트 조합 및 Height를 결정하는 두 파형을 포함합니다. 수치 계산은 전체 Frame을 사용합니다. COM은 개발 보류 상태입니다.

### v1.4.2 변경 사항

- Eye Diagram에 기존 개별 표시와 함께 **그래프 3개 모두** 옵션을 추가했습니다. Eye overlay (2 UI), TX/RX 파형, Impulse/Unit pulse를 같은 분석 결과에서 표시하며, 독립 축·확대·이동 및 선택한 화면의 PNG Export를 지원합니다. 좁은 화면에서는 세로 배치와 스크롤을 사용합니다. 기존 시뮬레이션 한계는 변경하지 않습니다.

### v1.4.1 변경 사항

- **v1.4.1:** 파일 > 새로 만들기는 저장 확인 후 ILD·ICN·Eye Diagram 창을 닫으며 취소 또는 저장 실패 시 기존 작업을 유지합니다. 파일 > 종료는 기존 저장·캐시 정리 절차를 사용합니다. 창을 현재 모니터의 논리 작업 영역에 맞추며 사용자 정의 대화상자는 본문 스크롤과 하단 고정 버튼을 사용합니다. 파일 선택은 공통 Qt 대화상자를 사용합니다.

### v1.4.0 주요 기능과 사용법

- Analysis 메뉴에서 ILD, Generic ICN, Eye Diagram 독립 창을 실행합니다. 매핑된 피해 채널과 경로를 선택하고 Auto Analysis/Auto Preview로 초기 조건을 설정하거나 Run Manual로 실제 조건을 입력합니다. 적용 조건, 품질 경고를 확인하고 CSV/PNG를 내보냅니다.
- ILD는 측정 삽입 손실·적합 곡선·편차를 표시합니다. ICN은 매핑된 NEXT/FEXT 경로, 신호/필터 및 독립 경로 RSS 가정에 따른 누화 적분입니다. Eye Diagram은 대역 제한 NRZ 시뮬레이션이며 측정 BER이 아닙니다. 자동 설정은 실제 PHY 설정의 보증이 아닌 참고용 가정입니다.
- Eye Diagram의 DC 누락 시 시작 주파수 10 kHz 이하는 주파수 기준 확인 없이, 10 kHz 초과~100 kHz 미만은 확인 후 실행하며 100 kHz 이상은 차단합니다. 다른 품질 조건은 계속 적용합니다. AC-like 단일 Pole 외삽은 실제 토폴로지나 장시간 패턴을 보증하지 않습니다.
- Language 메뉴에서 English/Korean/Japanese를 재시작 없이 전환합니다. New는 미저장 변경을 확인하고 작업 공간을 초기화합니다. 복수 Touchstone 파일은 개별 매핑과 순차 처리, 마지막 폴더 및 메인 창 상태 복원을 지원합니다. 분석 창은 화면에 적응하며 설명은 스크롤하고 그래프 영역을 유지합니다. 테이블·Overlay·렌더링을 최적화했습니다.
- 기본 Limit: RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, TDR ±10%; 기본 체크 해제. 규격이 아닌 변경 가능한 예시입니다.
- Windows 사용자 ZIP과 검증용 전체 QA ZIP을 분리했습니다.

**적용 범위:** 엔지니어링 참고용입니다. [COM은 보관 처리](archive/com/README.md)되어 빌드와 계산에서 제외되며 IEEE/SNIA/MIPI 적합성, 측정 BER, 모든 물리 장치/HiDPI 검증을 보증하지 않습니다.

## 이 소스의 배포 버전 — v1.5.1

[**v1.5.1 다운로드 및 체크섬**](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [릴리즈 노트](docs/Release_1.5.1.md) · [최신 공식 릴리즈](https://github.com/july-rust/SParamView-Public/releases/latest) (공식 발행 후 태그 링크 활성화)

### 이전 버전의 주요 변경 사항

- **v1.3.5:** Mapping CSV v3로 스프레드시트 재저장 시 텍스트 손실을 수정하고 가져오기 성공 안내를 갱신합니다. 별도 프로세스의 시작 오류·치명적 종료·캐시 복구 및 네이티브 GUI 시험을 추가했습니다. v1.3.4의 시작·캐시 보호는 유지합니다.
- **v1.3.3:** PowerSI 포트 인덱스와 Mixed-Mode 포트 번호를 엄격히 정수 검증하고, Touchstone 포트명과 채널 레이블의 정규식 기반 처리를 선형 파싱으로 변경했습니다. 기존 정상 포트명과 차동 매핑 정책을 유지합니다.
- **v1.3.2:** 프로젝트를 교체하면 이전 프로젝트 캐시·비교 테이블·그래프 확대 상태를 정리합니다. 일반 Touchstone 열기는 기존처럼 Revision을 추가합니다. 타이틀바에 현재 선택한 원본 Touchstone 파일명과 확장자를 표시하고 Revision 툴팁에 전체 원본 경로를 표시합니다. 기존 프로젝트 형식은 유지합니다.
- **v1.3.1 (이전 버전):** 여러 프로그램이 실행되어도 독립 캐시를 유지하며 종료 시 안전한 삭제를 수행합니다.
- **v1.3.0:** Touchstone **1.0/1.1**(암시적 버전) 및 **2.0/2.1**(`[Version]` 선언) **S-파라미터** 입력을 지원합니다. `1.9`는 공식 Touchstone 버전이 아닙니다.
- 제조사 확장 `! PortN_COMPONENT_PIN::NET`에서 물리 포트 이름을 인식하며, `!.DiffChannels` 포트 인덱스·NET·물리 핀·P/N 극성을 대조합니다.
- 이전 파서에서 잘못 생성된 포트 이름 캐시의 재사용을 막습니다.
- Windows 배포본 최상위에는 **`SParamView.exe`만 EXE**로 남기고 필수 Qt·런타임 DLL은 그대로 둡니다. CLI는 `tools/si_cli.exe`에 유지하며 v1.4.0의 보조 테스트 EXE와 검증 명령은 별도 전체 QA ZIP으로 분리합니다.
- Y/Z/H/G 네트워크 파라미터는 S-파라미터로 잘못 해석하지 않고 **미지원 형식**으로 거부합니다.

## 이전 기록 — v1.2.5 주요 변경사항

- GUI 실행별 임시 캐시 폴더를 분리하고 정상 종료 시 변환 캐시 및 Excel 임시파일을 자동 삭제합니다.
- 비정상 종료로 남은 프로그램 소유 폴더는 다음 실행 때 소유권 및 실행 중 잠금을 검사한 후 안전하게 정리합니다.
- 기본 CLI 캐시도 명령 종료 시 삭제하며, 명시적으로 지정한 캐시 폴더는 보존합니다.
- 원본 Touchstone, 프로젝트, 보고서, 매핑 파일, UI 설정을 삭제하지 않습니다.
- 오래된 버전의 공유 캐시는 실행 중인 이전 버전에 영향을 주지 않도록 자동 삭제 대상에서 제외합니다.

[1.2.5 공식 릴리스 노트](docs/Release_1.2.5.md) 및 [임시 캐시 정리 설계](docs/Temporary_Cache_Cleanup.md)를 참고하십시오.

## 이전 v1.2.4a 변경사항

- 선택 채널·Aggressor·매핑 등 실제 분석 요청이 일치할 때만 결과를 재사용합니다.
- Single-ended 선택을 매핑 재검토와 프로젝트 복원 후에도 유지합니다.
- 명시적 파일 열기 및 프로젝트 복원 시 원본 전체 SHA-256을 검증하고 변경 시 후보를 다시 생성합니다.
- 저장 대상 설정의 변경 상태와 프로젝트 전환 시 저장·취소 처리를 보강했습니다.
- Touchstone 2.1의 추가 옵션 줄 무시 규칙과 대칭 mixed-mode 삼각 행렬을 지원합니다.
- Excel에 분석 시점의 신호·매핑·원본 근거를 기록하고 검증된 패키지만 공식 공개합니다.
- v1.2.2의 간결한 설정 UI와 v1.2.3의 신호 감지 개선을 포함합니다.

**기존 v1.2.4a의 2026-10-13 검증 유지보수:** GCC Release와 Clang ASan/UBSan 검증, macOS Cocoa GUI 시험, Windows ARM64 매핑 보존 반복시험(10/10 PASS)을 적용했습니다. [공식 Actions](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009)에서 컴파일러·Qt 테스트 환경·다운로드 관련 경고 0건을 확인했습니다. 분석 엔진 및 [기존 v1.2.4a 배포 파일](https://github.com/july-rust/SParamView-Public/releases/tag/v1.2.4a)은 교체하지 않았으며 SHA-256도 그대로입니다.

과거 변경 범위는 [v1.2.4a Release Notes](docs/Release_1.2.4a.md)를 확인하세요. 이전 변경사항: [v1.1.6](docs/Release_1.1.6.md), [v1.1.7](docs/Release_1.1.7.md), [v1.2.0](docs/Release_1.2.0.md).

## 지원 릴리스 플랫폼

- Windows x64
- Windows ARM64
- macOS Apple Silicon (arm64)

v1.4.5부터 macOS는 릴리즈 시점 기준 최근 3년 이내 최초 정식 출시된 주요 버전을 지원 대상으로 합니다(2026-12-12 기준 macOS 15 이상, Apple Silicon). 실제 검증 OS 버전은 릴리즈 검증 결과에 별도로 기록합니다. 기존 v1.4.7 및 이전 배포 파일은 변경하지 않습니다.

릴리스 CI는 빌드 전에 Core header, CMake metadata, Windows VERSIONINFO의 버전 일치를 확인합니다. Windows ARM64는 cross-build 후 native ARM64 runner에서 실행 검증하고, macOS는 Apple Silicon runner에서 빌드와 테스트를 수행합니다.

현재 macOS 패키지는 ad-hoc 서명 상태이며 notarization은 적용하지 않았습니다.

## 빌드

필요 항목:

- C++20 compiler
- CMake
- Qt 6 개발 패키지: Core, Gui, Widgets, Concurrent

v1.5.1 릴리즈 CI는 보안 패치를 적용한 Qt 6.12.1 SDK를 재사용합니다.

일반적인 CMake 빌드 흐름:

```text
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

플랫폼별 배포와 검증 절차는 `.github/workflows/`와 `scripts/`에 정의되어 있습니다.

## 분석 결과 해석

- RL/IL은 가능한 경우 S11/Sdd11, S21/Sdd21 표기를 함께 사용합니다.
- NEXT는 Near-end aggressor가 Near-end victim에 미치는 응답입니다.
- FEXT는 Near-end aggressor가 Far-end victim에 미치는 응답입니다.
- OK는 활성화된 Limit 기준을 통과했다는 의미이고, NG는 위반이 검출되었다는 의미입니다. N/A는 PASS가 아닙니다.
- Differential P-N 100 ohm 종단과 P-GND/N-GND 각각 50 ohm 종단은 서로 다른 구성입니다.

## 예제 데이터

`examples/` 아래 파일은 회귀시험과 UI 확인을 위해 생성한 synthetic demonstration fixture입니다. 실제 제품의 측정 데이터가 아닙니다.

## 라이선스

SParamView 프로그램 소스는 MIT License를 사용합니다. Third-party component, runtime notice, font는 각각의 라이선스를 유지합니다. `LICENSE`, `COPYRIGHT.txt`, `third_party/`를 확인하세요.

### Mapping CSV v3 compatibility

Mapping CSV v3(`v3-text-percent`)는 네 텍스트 열에 `text:` 접두어를 붙이고 공백·제어 문자·%를 퍼센트 인코딩합니다. 예: `00123` → `text:00123`, 줄바꿈 → `%0A`, `%` → `%25`. 포트 번호는 정수입니다. CSV를 직접 편집할 때 접두어와 인코딩을 유지하고, 일반 편집은 Channel Mapping 창을 사용하십시오. 구형 v1/v2 CSV는 읽을 수 있지만 **v1.3.4는 새 v3 CSV를 읽을 수 없습니다**. Linux LibreOffice GUI 왕복에서 확인한 범위와 Excel·플랫폼별 미검증 제한은 [검증 범위](docs/Final_Qualification_1.3.5.md)를 참고하십시오.


[v1.4.7 Eye 수치 정확도 검증](docs/qualification/031_02_Eye_Accuracy_Qualification.md)
