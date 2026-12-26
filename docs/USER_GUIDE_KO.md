# SParamView 사용자 설명서

**적용 기준:** SParamView **v1.5.1**
**릴리즈 안내:** [v1.5.1 다운로드 및 체크섬](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [최신 공식 릴리즈](https://github.com/july-rust/SParamView-Public/releases/latest) · [릴리즈 노트](Release_1.5.1.md) (공식 발행 후 태그 링크 활성화)

v1.5.1 — 보기 → 테마에서 Light(기본값), Graphite, Navy, Forest 중 하나를 선택하세요. 열린 그래프에 즉시 적용되며 다시 실행해도 선택한 테마가 유지됩니다.

어두운 PNG가 필요하면 어두운 테마를 선택하고 보기 → PNG에 현재 테마 사용을 켠 뒤 저장하세요. 이 옵션은 앱을 다시 실행하면 꺼집니다. PNG 기본 출력과 Excel 삽입 그림에는 밝은 보고서용 색상을 사용합니다. 테마를 변경해도 CSV와 Excel의 수치는 그대로 유지됩니다.

**v1.4.10 새 기능** — 그래프에 마우스를 올리면 해당 위치의 수치를 확인할 수 있습니다. [그래프별 표시값과 마진 계산 예시](037_graph_readout.md)를 참고하세요.

**지원 플랫폼:** Windows x64 / Windows ARM64 / macOS Apple Silicon (arm64)

v1.4.5부터 macOS는 릴리즈 시점 기준 최근 3년 이내 최초 정식 출시된 주요 버전을 지원 대상으로 합니다(2026-12-12 기준 macOS 15 이상, Apple Silicon). 실제 검증 OS 버전은 릴리즈 검증 결과에 별도로 기록합니다. 기존 v1.4.7 및 이전 배포 파일은 변경하지 않습니다.
**문서 갱신:** 2026-12-21 (KST). 버전별 출처가 명시된 화면, 상세 사용법, 구현 수식 및 계산 예시·해석 한계 반영.

[English User Guide](USER_GUIDE_EN.md) | [한국어 README](../README_KO.md) | [v1.5.1 Release Notes](Release_1.5.1.md) | [전체 문서 색인](README.md)

---

## 1. SParamView 소개

SParamView는 Touchstone S-parameter 데이터를 열어 채널 단위로 분석하고 시각화하는 데스크톱 도구입니다. 주요 분석 기능은 다음과 같습니다.

- Return Loss (RL / S11 / Sdd11)
- Insertion Loss (IL / S21 / Sdd21)
- NEXT (Near-End Crosstalk)
- FEXT (Far-End Crosstalk)
- Quick TDR
- 히트맵, ILD, ICN, NRZ Eye 시뮬레이션 및 그래프 커서 정보
- Single-ended / Differential 채널 매핑
- 사용자 Limit에 따른 OK / NG / N/A 판정
- Revision 비교
- `.siproject` 프로젝트 저장/불러오기
- Excel, PNG, CSV 및 Mapping CSV 내보내기

> **중요 안내**  
> SParamView는 제공된 Touchstone 데이터를 계산하고 시각화하는 **엔지니어링 참고 도구**입니다. 입력 데이터의 상태, 주파수 범위, 포트/채널 매핑, 보간·근사, 종단 조건 및 기타 분석 설정에 따라 표시 결과가 실제 시스템 또는 계측 결과와 다를 수 있습니다. 중요한 설계 판단은 원본 데이터와 신뢰할 수 있는 별도의 계측 또는 분석 결과로 다시 확인하십시오.

특히 **Quick TDR은 제한된 주파수 대역으로부터 계산한 추정값**이며 실제 TDR 계측기를 대체하지 않습니다.

### 1.1 최신 버전의 분석 기능

기존 RL / IL / NEXT / FEXT / Quick TDR 및 Revision 비교에 더해 Analysis 메뉴에서 ILD, ICN, Eye Diagram을 실행합니다. v1.4.3의 Auto-to-Manual 및 세 그래프 동시 표시와 계산 원리·수치 예시는 24장을 참조하십시오. 이전 버전 변경 사항은 부록과 [변경 이력](Revision_History.md)에 보존합니다.

## 2. 설치 및 처음 실행

### 2.1 릴리스 파일 선택

GitHub Releases에서 사용 중인 시스템에 맞는 패키지를 선택합니다.

| 시스템 | 권장 패키지 |
|---|---|
| Windows x64 | `SParamView_Windows_x64_v1.5.1.zip` |
| Windows ARM64 | `SParamView_Windows_ARM64_v1.5.1.zip` |
| macOS Apple Silicon | `SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg` |

같은 릴리스에서 `SHA256SUMS.txt`도 받으세요. 다운로드 무결성을 확인하려면 Windows PowerShell에서 `Get-FileHash <파일명> -Algorithm SHA256`, macOS Terminal에서 `shasum -a 256 <파일명>`을 실행한 뒤 `SHA256SUMS.txt`의 해당 파일명 옆 해시값과 비교할 수 있습니다.

### 2.2 Windows

ZIP 파일의 압축을 해제한 뒤 최상위 `SParamView.exe`를 실행합니다. CLI는 `tools/`에 있습니다. v1.5.1 릴리즈의 테스트 EXE와 검증 명령은 GitHub Actions의 내부 검증용 QA ZIP에 포함됩니다. 운영체제의 평판 또는 보안 경고가 표시될 수 있으므로, 다운로드 위치와 파일의 SHA-256을 확인한 뒤 조직의 보안 정책에 따라 실행 여부를 결정하십시오.

### 2.3 macOS Apple Silicon

현재 공개 macOS 패키지는 **ad-hoc 서명** 상태이며 Apple notarization은 적용되어 있지 않습니다. 따라서 Gatekeeper 경고가 표시될 수 있습니다. 공식 GitHub 릴리스에서 받은 파일인지 확인하고 SHA-256을 검증한 뒤, 신뢰할 수 있는 경우 macOS의 **System Settings > Privacy & Security**에서 실행 허용 절차를 사용할 수 있습니다.

> 보안 경고를 우회할지는 사용자의 시스템 및 조직 보안 정책에 따라 판단하십시오.

---

### 화면 테마와 INI 편집

**보기 → 테마**에서 Light(밝은 회색), Graphite(진회색), Navy(남색), Forest(녹색)를 선택합니다.

1. Windows x64·ARM64는 실행 파일 옆 `Themes`, macOS는 Finder에서 패키지 내용 보기를 열고 `SParamView.app/Contents/Resources/Themes`를 찾습니다. 네 가지 INI 중 하나를 작업 폴더에 복사하거나 **현재 테마 내보내기**로 새 파일을 만듭니다. 앱 내부 파일은 수정하지 마십시오.
2. UTF-8로 저장합니다(최대 65,536바이트). 섹션과 키는 대소문자를 구분합니다. 아래 예시는 Navy를 상속하고 그래프 배경과 첫 곡선만 바꿉니다. 전체 템플릿에서 편집할 때는 기존 키의 값을 바꾸십시오.

```ini
[Theme]
FormatVersion=1
Name=Evening
Base=Navy

[Graph]
Canvas=#0E1825

[Trace]
T01=#89E5DB
```

3. **INI 가져와 적용**을 누르면 사용자 폴더에 사본을 저장하고 바로 적용합니다. 원본은 이동하거나 삭제해도 됩니다. 원본의 변경을 반영하려면 다시 가져오십시오.
4. **사용자 테마** 이름 뒤 8자리로 사본을 구분합니다. **테마 폴더 열기**에서 해당 파일을 편집한 뒤 **현재 테마 다시 읽기**를 누릅니다. 오류가 있으면 기존 화면을 유지합니다. **사용자 테마 → 테마 오류 보기**에서 원인을 확인합니다.
5. 재시작하면 마지막 선택을 복원합니다. 사본이 없거나 손상되면 Light로 돌아갑니다. **현재 테마 삭제**를 확인하면 사본만 삭제하고 Light를 적용합니다.

PNG는 기본 보고서 색상을 유지합니다. 화면 색상을 사용하려면 **보기 → PNG에 현재 테마 사용**을 켜십시오.

## 3. 빠른 시작

처음 사용할 때는 아래 순서만 따르면 됩니다.

1. **+ Open Touchstone**으로 파일을 엽니다.
2. **Channel Mapping**에서 Near/Far 및 P/N을 확인하고 확정합니다.
3. 현재 Revision을 선택하고 분석할 Channel을 체크합니다. 화면에 표시되고 체크된 채널만 분석 요청에 포함되며, 다른 Revision의 대응 채널도 분석합니다.
4. 필요한 분석 항목을 선택한 뒤 **QUICK ANALYSIS**를 누릅니다.
5. 현재 Revision 및 표시 방향의 Plot과 Results를 확인합니다. 새 분석 요청이 실패하거나 취소되면 이전 결과를 현재 결과로 유지하지 않으며, 동일한 완료 요청은 결과를 재사용할 수 있습니다.
6. 필요하면 Limit 또는 분석 범위를 변경한 뒤 다시 분석합니다.
7. **Save Project**로 저장하거나 XLSX / PNG / CSV로 내보냅니다.

화면 하단 안내도 기본 흐름을 `Open file → Confirm mapping → Select channels → QUICK ANALYSIS` 순서로 안내합니다.

---

## 4. 메인 화면 구성

> **v1.4.5 배포 전 자동 검증 화면(최종 배포 패키지 검증 자료 아님)** — 메인 화면, Mapping, RL, ILD, ICN, Eye 및 TDR은 실제 Windows ARM64 Native offscreen QA 캡처이며 IL/NEXT/FEXT는 실제 Linux offscreen Export 검증 자료입니다. 후보 실행 파일의 버전 표시는 아직 1.4.4입니다. 모든 입력은 합성 데이터이며 OS, DPI와 창 크기에 따라 배치가 다를 수 있습니다. [이미지 출처](images/README.md).

![SParamView 후보 메인 화면 (표시 버전 1.4.4)](images/01_Main_Window.png)

### 4.1 상단 바로가기

v1.5.1에는 다음 상단 버튼이 유지됩니다. 위 이미지는 후보 QA 캡처이며, OS, DPI 및 창 크기에 따라 배치가 달라질 수 있습니다.

- **+ Open Touchstone**: Touchstone 파일 열기
- **Open Project**: `.siproject` 프로젝트 열기
- **Save Project**: 현재 프로젝트 저장
- **Open Sample**: 포함된 샘플 프로젝트 열기
- **Export XLSX**: 완료된 분석 결과를 Excel Workbook으로 내보내기

### 4.2 왼쪽 Channel 영역

- **REVISION / CHANNEL**: 현재 Revision 선택
- **All groups**: 채널 Group 필터
- **Search Channels...**: 채널 이름 검색
- **Select All / Clear Selection**: 표시된 채널 전체 체크 / 숨겨진 채널을 포함한 모든 채널 체크 해제
- **Channel Mapping...**: 포트와 논리 채널 매핑 확인/수정
- **Quick Analysis**: RL / IL / NEXT / FEXT / TDR 선택
- **QUICK ANALYSIS**: 체크된 항목을 실행

### 4.3 상단 Analysis / View 영역

- **Split / Plot / Results**: 화면 배치 전환
- **Advanced**: 고급 설정 표시
- **Freq**: 분석 주파수 범위(GHz)
- **Near → Far / Far → Near / Both**: 표시 방향 선택
- **Worst / Top 3 / Top 5 / Off**: 자동 마커 표시 수
- **Channels / Settings / Full Screen**: 패널 및 전체 화면 표시 제어

### 4.4 Plot 및 Results

Plot 영역은 현재 Revision 및 표시 방향에서 선택한 분석 항목의 Trace를 최대 64개 표시합니다. Results 행을 선택하면 일치하는 행이 있을 때 해당 Trace로 표시를 제한합니다. 이 표시 상한은 분석 Job의 제한이 아닙니다. Results 영역은 채널별 Worst 값, 위치, Margin, 방향 차이, 판정, Aggressor, Quality 등을 표로 표시합니다.

---

## 5. Touchstone 파일 열기

**+ Open Touchstone** 또는 **File > Open Touchstone...**을 사용합니다. 선택 창은 `*.s*p`, `*.ts` 및 All files를 제공합니다. 파싱에는 유효한 `.sNp` 포트 수 또는 Touchstone 2.x의 `[Number of Ports]` 선언이 필요합니다. Parser는 암시적 1.x 및 명시적 2.0/2.1 S-parameter 데이터(RI/MA/DB, Hz/kHz/MHz/GHz)를 지원하며 Y, Z, H, G 등 지원하지 않는 Parameter 옵션은 거부합니다. 2.x 필수 Keyword, Matrix Format, 2-port Data Order, Reference Impedance 및 Mixed-mode Descriptor가 유효해야 합니다. 파일을 선택할 수 있다고 모든 Touchstone 파일의 지원을 보장하는 것은 아닙니다.

여러 파일은 순차 파싱 및 매핑합니다. 일괄 선택 시 매핑을 확정하지 않은 파일은 건너뛰며, 단일 파일은 나중에 매핑을 확인하기 위해 열린 상태로 유지할 수 있습니다. 파싱 실패 시 해당 파일명을 표시하고 다음 일괄 항목을 처리하며, 진행 작업을 취소하면 남은 일괄 처리를 중단합니다. 중복 Revision 이름에는 숫자 접미사가 붙습니다.

파일을 연 뒤에는 **Channel Mapping을 반드시 확인**하십시오. 파일 파싱이 성공해도 포트 이름만으로 Near/Far 또는 P/N 관계를 확실히 판단할 수 없는 경우 자동 매핑이 확정되지 않을 수 있습니다.

SParamView는 원본 Touchstone 파일을 수정하지 않고 로컬에서 읽어 분석합니다.

---

## 6. Channel Mapping

아래 화면은 자동 매핑을 확정할 수 없는 입력을 검증하는 테스트에서 SParamView가 자동 생성한 Channel Mapping 창입니다. 이런 경우 포트 관계를 확인한 뒤 수동 매핑 또는 Mapping CSV로 확정할 수 있습니다.

![후보 Channel Mapping 화면](images/02_Channel_Mapping.png)

분석 정확도에서 가장 중요한 단계입니다. 잘못된 매핑은 계산 자체가 정상이어도 잘못된 RL/IL/NEXT/FEXT/TDR 결과를 만들 수 있습니다.

### 6.1 기본 규칙

- 포트 번호는 **1부터 시작**합니다.
- Single-ended 채널은 `Near−`, `Far−`를 비워 둡니다.
- Differential 채널은 Near P/N을 한 쌍으로 지정합니다.
- Far P/N을 사용하려면 두 포트를 모두 지정해야 합니다.
- Far 쪽을 비워 둔 채널은 reflection/TDR 중심으로 사용할 수 있습니다.
- Near/Far 및 P/N 방향은 실제 물리 연결과 반드시 대조하십시오. TX/RX Label은 Near/Far 이름의 근거로 사용할 수 있으나 실제 물리 방향을 보장하지 않습니다.
- Channel 이름(대소문자 구분 없음)과 Mapping ID는 각각 중복되지 않고 비어 있지 않아야 합니다. 포트는 유효 범위에 있어야 하며 전체 매핑에서 중복 할당할 수 없고 Reference Impedance는 유한한 양수여야 합니다. Differential Pair는 서로 호환되는 동일 Reference가 필요하며 임의 Renormalization은 수행하지 않습니다.

### 6.2 매핑 창의 주요 열

| 열 | 의미 |
|---|---|
| Channel | 논리 채널 이름 |
| Near+ / Near− | Near-end P/N 포트 |
| Far+ / Far− | Far-end P/N 포트 |
| Group | NEXT/FEXT Aggressor 자동 선택에 사용되는 그룹 |
| Alias | 사용자 별칭 |
| Mapping ID | Revision 사이에서 채널을 식별하기 위한 ID |

### 6.3 편집 기능

매핑 창에서는 행 추가/삭제, Label 기반 제안, Single-ended Half-Split 제안, Differential 채널 수동 생성, P/N 교환, Near/Far 교환을 사용할 수 있습니다. 또한 **Channel Mapping > Import Mapping CSV... / Export Mapping CSV...**로 매핑을 재사용할 수 있습니다.

자동 제안이 불확실하면 기존 데이터를 임의로 확정하지 않고 사용자 확인을 요구합니다. 매핑을 저장하면 해당 Revision의 기존 분석 결과는 무효화되므로 다시 분석해야 합니다.

### 6.4 100 Ω Differential과 50 Ω-to-GND의 차이

다음 두 조건은 명목 Differential Reference가 100 Ω이더라도 실제 부하의 동일한 표현이 아닌 서로 다른 Termination 구성입니다.

- **Differential P–N 100 Ω**: P와 N 사이의 100 Ω 부하
- **P–GND 50 Ω + N–GND 50 Ω**: P와 N이 각각 GND에 50 Ω로 연결

SParamView의 TDR termination 옵션에서도 두 조건을 별도로 구분합니다.

---

## 7. 분석 실행

### 7.1 Quick Analysis

왼쪽 **Quick Analysis**에서 필요한 항목을 체크한 뒤 **QUICK ANALYSIS**를 누릅니다. 기본 항목은 다음과 같습니다.

- RL
- IL
- NEXT
- FEXT
- TDR

적어도 하나의 분석 항목과 하나 이상의 채널이 선택되어 있어야 합니다. 또한 모든 Revision의 매핑이 확정되어 있어야 합니다.

### 7.2 개별 분석

상단 Settings 영역의 **RL / IL / NEXT / FEXT / TDR** 버튼을 누르면 해당 결과가 이미 현재 설정으로 계산되어 있을 경우 즉시 표시하고, 그렇지 않으면 해당 분석을 계산합니다.

### 7.3 방향 선택

방향 버튼은 다음 세 상태를 순환합니다.

1. **Near → Far**
2. **Far → Near**
3. **Both**

RL/IL의 경우 양 방향 결과가 존재하면 Results의 `Max ΔDir [dB]`, `Δ @ GHz`에서 최대 방향 차이를 확인할 수 있습니다.

---

## 8. RL / IL / NEXT / FEXT 해석

### 8.1 Return Loss

Quick RL은 일반적인 양수 Return Loss가 아니라 부호가 있는 S-parameter 크기의 dB 값을 표시합니다. Forward는 Victim Near 반사(S11/Sdd11), Reverse는 Victim Far 반사(S22/Sdd22)입니다. `-10 dB` 상한 Limit을 활성화하면 평가 지점에서 `-10 dB 이하`가 기준을 만족합니다. Near만 매핑된 반사 전용 채널은 Far 없이 Forward RL을 계산할 수 있습니다.

아래 자동 검증 그래프는 synthetic differential sample의 **Sdd11 Return Loss** 예시입니다. 붉은 점선은 활성 Limit이고, 각 trace의 Worst point와 OK/NG 상태를 함께 확인할 수 있습니다.

![후보 Sdd11 Return Loss 검증 그래프 (기존 이미지와 동일 바이트)](images/03_RL_Analysis_Graph.png)

### 8.2 Insertion Loss

![후보 Insertion Loss Export (합성 시험 Limit)](images/08_IL.png)


Quick IL은 부호가 있는 S-parameter 크기의 dB 값을 표시합니다. Forward는 S21/Sdd21(Near 입력, Far 응답), Reverse는 S12/Sdd12(Far 입력, Near 응답)입니다. 양쪽 Endpoint가 모두 매핑되어야 합니다. `-3 dB` 하한 Limit을 활성화하면 평가 지점에서 `-3 dB 이상`이 기준을 만족합니다.

### 8.3 NEXT

![후보 NEXT Export (합성 시험 Limit)](images/09_NEXT.png)


NEXT는 Aggressor에서 같은 쪽 Victim으로 전달되는 누화 응답입니다. Forward는 Near → Near, Reverse는 Far → Far입니다. 활성화된 Limit은 `≤` 조건입니다.

### 8.4 FEXT

![후보 FEXT Export (합성 시험 Limit)](images/10_FEXT.png)


FEXT는 Aggressor에서 반대쪽 Victim으로 전달되는 누화 응답입니다. Forward는 Near → Far, Reverse는 Far → Near입니다. 활성화된 Limit은 `≤` 조건입니다.

**AUTO (same group)**은 Victim과 같은 Group의 다른 유효 채널을 개별 Aggressor 경로로 평가하며 누화를 합산하지 않습니다. **Advanced > Aggressor**에서 특정 이름을 선택하면 해당 채널로 제한되며, 같은 Group 조건은 그대로 적용됩니다. Victim과 Aggressor는 서로 달라야 하고 둘 다 Single-ended이거나 둘 다 Differential이어야 하며, 해당 방향에 필요한 Endpoint가 매핑되어야 합니다. Quick 작업 선택에서 유효하지 않은 경로는 제외하고, 유효한 작업이 하나도 없으면 PASS trace 대신 오류를 표시합니다. 누락된 경로를 PASS로 해석하지 마십시오. 위 IL/NEXT/FEXT 그림은 합성 해석 검증 데이터를 사용한 실제 후보 Linux offscreen Export입니다. 1~8 GHz, IL 시험 Limit −10 dB 및 NEXT/FEXT 시험 Limit −30 dB는 프로그램 기본값이 아닙니다. 수평 또는 중첩 Trace는 의도된 합성 데이터 특성이며 방향과 OK/NG는 Legend를 확인하십시오.

---

## 9. Limit 및 OK / NG / N/A

Pass/Fail 판정은 사용자가 해당 Limit 체크박스를 활성화했을 때만 의미가 있습니다.

| 분석 | 기본 판정 관계 |
|---|---|
| RL | 측정/계산값 ≤ Limit |
| IL | 측정/계산값 ≥ Limit |
| NEXT | 측정/계산값 ≤ Limit |
| FEXT | 측정/계산값 ≤ Limit |
| TDR | Target Ω ± Tolerance % |

결과 상태는 다음과 같습니다.

- **OK**: 활성화된 Limit을 만족
- **NG**: 활성화된 Limit 위반 검출
- **N/A**: 해당 조건에서 판정을 만들 수 없음

> **N/A는 PASS가 아닙니다.** Limit이 비활성화되었거나, 정의된 주파수 Limit 범위 밖이거나, 판정 조건이 충족되지 않는 경우 N/A가 될 수 있습니다. 요청한 주파수/시간 범위를 입력 또는 계산 결과가 충분히 포함하지 못할 때에도, 검사한 부분에 위반이 없다는 이유만으로 전체를 OK로 판단하지 않습니다. 검사한 부분에서 위반을 찾으면 NG를 유지하며, 위반이 없지만 요청 범위가 불완전하면 N/A로 표시합니다. Results의 설명/툴팁을 함께 확인하십시오.

### 9.1 주파수별 Limit

**Limit > Edit Frequency Limits...** 또는 Advanced의 **Frequency Limit...**을 사용하면 `GHz, dB` 형식으로 여러 점을 입력할 수 있습니다.

```text
1, -10
3, -12
6, -15
```

주파수별 Limit은 음수가 아닌 주파수가 엄격하게 증가하는 유한한 점이 최소 두 개 필요합니다. 정의된 점 사이의 dB Limit을 선형 보간하며, 양 끝 범위를 벗어나면 외삽하지 않아 Limit을 사용할 수 없습니다. 활성 Limit을 위반한 평가 지점이 있으면 NG이며, 위반 없이 Limit 범위가 부족하면 N/A입니다. 텍스트를 비우면 constant limit 방식으로 돌아갑니다. 응답 평가 주파수의 구성은 24.3장을 참조하십시오.

Limit 설정은 JSON Preset으로 저장/불러올 수 있습니다.

---

## 10. Quick TDR

![후보 Quick TDR 확대 Navigation 화면 (Limit Off, Cursor Marker)](images/11_TDR.png)

이 그림은 Navigation 시험에서 100 Ω 차동 기준 및 Limit Off로 확대된 임피던스 그래프입니다. Cursor Marker는 Peak Marker 기능 또는 초기 표시 범위의 검증 증거가 아닙니다.


### 10.1 가장 중요한 주의사항

Quick TDR은 Touchstone의 유한한 주파수 대역 데이터를 시간 영역으로 변환해 보는 **빠른 추정 도구**입니다. 결과는 다음 요소의 영향을 받습니다.

- 사용 가능한 주파수 범위와 주파수 간격
- 저주파/DC 정보의 유무와 처리
- 보간/근사 및 windowing
- 채널 매핑
- 기준 임피던스
- 반대쪽 종단 조건

TDR은 사용 가능한 최저 입력 주파수부터 선택한 상한 주파수까지 사용합니다. 일반 주파수 Start 설정으로 TDR의 저주파 입력을 잘라내지 않습니다. 유한하고 엄격하게 증가하는 주파수 샘플이 최소 8개 필요하며, 최저 주파수가 사용 가능한 최고 주파수의 10%를 초과하면 계산하지 않습니다.

Uniform 경로에서는 DC가 없을 때 실수 DC 값을 외삽하고, 복소 스펙트럼을 재표본화하여 Kaiser Window(기본 beta 6)를 적용한 뒤 역변환한 Impulse Response를 적분합니다. 재표본화 오차(복소 반사계수 절대 오차)가 Preview 기준 0.05를 초과하면 Nonuniform 경로에서 원래 주파수 구간을 적분하며 별도의 DC 안정성, 수렴 및 보간 검사를 수행합니다. DC 부재, 재표본화 및 근사는 결과에 제한을 줄 수 있으며 수치 안전 조건을 충족하지 못하면 UNSUITABLE이 될 수 있습니다. 이 기준은 구현상의 안전 조건이며 계측 정확도나 표준 적합성 기준이 아닙니다.

따라서 실제 TDR 계측 결과와 동일하다고 해석하지 마십시오. PowerSI/VNA 상관 검증 및 완전한 물리적 검증은 아직 확립되지 않았습니다.

### 10.2 Target과 표시 스케일

`Auto Z₀` 사용 시 현재 UI는 Single-ended와 Differential TDR을 별도 스케일로 표시하며 명목상 Single-ended는 **50 Ω**, Differential은 **100 Ω**를 기준으로 사용합니다. 필요한 경우 양수의 Target Ω를 직접 지정할 수 있습니다. Auto는 명목상 50 Ω / 100 Ω의 **판정용 Target**을 사용하는 것이며 Touchstone 데이터를 Renormalization하지 않습니다. Impedance 변환에는 Target과 독립적으로 Trace의 Source Reference Impedance(Single-ended는 구동 P 포트의 기준 임피던스, Differential은 해당 값의 2배)를 사용합니다. Target만 변경해도 계산된 Impedance Trace 자체는 변하지 않습니다.

### 10.3 TDR Limit

기본 Tolerance는 ±10%이며 TDR Limit 체크박스는 초기 비활성화 상태입니다(저장된 설정에 따라 다를 수 있습니다). Impedance 모드에서 활성화하면 **Target ± Tolerance %** 기준으로 판정합니다. 허용 편차 = Target × Tolerance / 100이며 단위는 Ω입니다. 예를 들어 100 Ω, ±10%라면 양 끝값을 포함한 허용 범위는 90~110 Ω입니다. 각 계산 샘플의 Margin = 허용 편차 − |계산된 Impedance − Target|이며 단위는 Ω입니다. 음수 Margin은 NG입니다. 계산 범위가 불완전하더라도 위반이 확인되면 NG이고, 위반이 없더라도 범위가 불완전하거나 데이터가 유효하지 않으면 OK 대신 N/A입니다. Limit이 비활성화되어 있으면 N/A입니다.

### 10.4 Termination 옵션

TDR의 **Option** 버튼(이전 UI 그림에서는 톱니바퀴로 표시)에서 여러 조건을 동시에 선택해 Overlay할 수 있습니다.

- **Reference**: source reference impedance에 정합
- **Resistive**: SE 50 Ω / Differential P–N 100 Ω (floating)
- **Grounded**: SE 50 Ω / Differential P–GND 50 Ω + N–GND 50 Ω
- **Open**: SE open / Differential P와 N 모두 open
- **Short**: SE–GND short / Differential P–N short (floating)

Forward 분석에서는 Far 쪽, Reverse 분석에서는 Near 쪽에 선택한 termination을 적용하며 나머지 물리 포트는 source reference impedance에 정합됩니다. Single-ended의 두 50 Ω 조건은 등가이므로 한 번만 계산됩니다.

**Show Reflection Coefficient ρ**를 활성화하면 Open/Short 비교에 유용한 반사계수를 볼 수 있습니다. 변경된 설정을 적용한 뒤 TDR 또는 Quick Analysis를 다시 실행합니다.

실수이며 무차원인 시간 영역 Step Reflection Coefficient ρ(t)는 `Z(t) = Z₀ × (1 + ρ(t)) / (1 − ρ(t))`로 Impedance로 변환합니다. Z₀는 Trace의 기준 임피던스(Ω), Z(t)는 계산 임피던스(Ω)입니다. Z₀ = 50 Ω, ρ = 0.2이면 Z = 75 Ω입니다. |1 − ρ|가 10⁻⁸ 미만이거나 |ρ|가 1.0001을 초과하면 Impedance를 무효로 처리하며, 변환 결과가 유한하지 않은 경우도 무효입니다. 반사계수 샘플은 남아 있을 수 있습니다. Impedance Tolerance Limit은 ρ에 적용되지 않으므로 판정은 N/A입니다.

### 10.5 초기 표시 범위와 실제 분석 범위

일반적인 0 ns 기반 TDR 결과의 초기 X축은 약 **−0.1 ns~1.5 ns**입니다. 0 ns 왼쪽의 여유는 그래프를 보기 위한 공간이며 음의 시간 데이터를 새로 계산한다는 의미가 아닙니다. 첫 계산 시간이 0 ns에서 1 fs(0.000001 ns)를 초과하여 벗어난 경우에는 첫 계산 샘플보다 약 0.1 ns 앞에서 시작해 약 1.6 ns 폭을 먼저 표시합니다.

**초기 화면, Zoom/Pan, Axis Limits는 표시 범위**를 바꿉니다. 실제 TDR 계산·판정 범위를 바꾸려면 **Advanced > TDR time [ns]**의 Start/Stop을 수정한 뒤 분석을 다시 실행해야 합니다. Stop의 **Auto**는 사용 가능한 계산 범위에 따라 종료 시간을 정합니다. 계산되는 양의 시간 범위는 0.45 / Δf(Δf는 내부 변환 주파수 간격, 단위 Hz이며 시간 단위는 초)로 제한되며 변환 조건 및 데이터 유효성에 따라 더 제한될 수 있습니다. 명시적으로 요청한 시간 범위를 계산 샘플이 충분히 포함하지 못하면 해당 범위에 대해 OK로 판정할 수 없습니다.

- **Fit All** 또는 Plot에 포커스를 둔 상태에서 **Home**: 현재 계산 결과의 전체 시간 범위를 표시합니다.
- **Previous View** 또는 **Backspace**: 이전 표시 범위로 돌아갑니다.
- TDR 분석 버튼을 다시 누르거나 Single-ended / Differential TDR 보기를 전환하면 초기 표시 범위로 돌아갑니다.
- 같은 데이터 화면에서 Zoom/Pan한 범위는 그래프를 다시 그리거나 상세 데이터를 갱신할 때 유지됩니다.

종단 조건으로 생기는 큰 임피던스 값이 초기 Y축을 과도하게 넓히지 않도록 표시 범위를 조정할 수 있습니다. **자동 축 범위가 어떤 값을 화면 밖에 두더라도 그 값이 계산 결과나 판정에서 삭제된 것은 아닙니다.** 전체 계산 결과를 검토하려면 Fit All과 Results를 함께 확인하십시오.

### 10.6 Quality와 선택 범위 판정

`Quality`는 Quick TDR 계산 조건에 대한 정보이고 `Result`의 OK / NG / N/A와 구분됩니다. **GOOD이 곧 OK 또는 계측 정확도 보장을 의미하지 않습니다.**

| Quality | 해석 |
|---|---|
| GOOD | 계산 경로에서 제한 또는 부적합 조건으로 분류되지 않은 결과입니다. 입력 데이터와 매핑 검토는 여전히 필요합니다. |
| LIMITED | 근사·종단 조건 등으로 해석에 제한이 있는 결과입니다. Results의 설명/툴팁을 확인하십시오. |
| UNSUITABLE | 현재 입력·변환 조건에서 임피던스 평가에 부적합한 결과입니다. 파형을 계산할 수 없거나 무효 샘플이 있을 수 있습니다. |

Uniform FFT 경로는 **Advanced에서 선택한 시간 구간 안의 임피던스 샘플**을 기준으로 특이점 여부를 확인합니다. 구간 밖에 특이점이 있다는 이유만으로 정상 선택 구간을 부적합하게 만들지 않습니다. 구간 안에 특이점이 있으면 Reference 종단은 `UNSUITABLE`, 다른 종단 뷰는 기존과 같이 `LIMITED`로 처리될 수 있습니다. 이 수정은 다른 입력·변환·범위 오류까지 무시하는 기능이 아닙니다.

예를 들어 0~1 ns는 약 50 Ω이고 5~6 ns에 특이점이 있는 합성 시험 데이터에서, **TDR time을 0~1 ns로 설정하고 재분석**하면 뒤쪽 특이점 때문에 선택 구간이 부적합해지는 문제를 피할 수 있습니다. 그래프만 0~1 ns로 확대하는 것은 분석 범위를 바꾸지 않습니다. 이 예시는 회귀시험용 합성 데이터이며 모든 실제 입력에서 GOOD 또는 OK를 보장하지 않습니다.

---

## 11. Plot 사용법

Plot은 다음 조작을 지원합니다.

| 조작 | 기능 |
|---|---|
| Mouse Wheel | X축 확대/축소 |
| Ctrl + Wheel | Y축 확대/축소 |
| Drag | Pan |
| Shift + Drag | Box Zoom |
| `+` / `−` | 확대/축소 |
| Home | Fit All |
| Backspace | Previous View |
| Axis Limits | X/Y 범위 직접 지정 |
| Fit All | 전체 데이터 범위로 복귀 |

비-TDR 그래프에서 Heatmap 및 Margin 보기를 사용할 수 있으며 범주형 Heatmap의 Y축 행은 자동으로 유지됩니다. Plot 위 커서는 현재 위치의 주파수/시간과 표시 Trace 값을 보여줍니다(Heatmap Cell은 해당 구간의 Worst Value 또는 Margin을 표시). Shift + Wheel은 수치형 양 축을 확대/축소합니다. Plot 단축키는 Plot에 Focus가 있어야 합니다. Axis Limits에서는 Auto Y Range를 선택할 수 있습니다. Zoom, Pan 및 축 범위 설정은 표시 범위를 변경하며 실제 분석 구간이나 판정은 변경하지 않습니다. 비-TDR 그래프 내부를 더블클릭하면 수동 주파수 Marker를 추가하고 표시 분석 항목의 분석을 요청하며, TDR 내부에서는 X축을 확대합니다. 주파수는 GHz, 시간은 ns, Y축은 표시 항목에 따라 dB, Ω 또는 Reflection Coefficient를 사용합니다.

---

## 12. Results 표 읽기

주요 열은 다음과 같습니다.

- **Channel**: 논리 채널
- **Revision**: 소스 Revision
- **Analysis**: RL / IL / NEXT / FEXT / TDR
- **Parameter**: S11, S21, Sdd11 등 실제 표시 파라미터
- **Worst**: 분석 범위에서의 worst 값
- **GHz / ns**: worst 값 위치
- **Margin**: 활성 Limit 대비 margin
- **Max ΔDir [dB] / Δ @ GHz**: RL/IL 양 방향 최대 차이
- **Result**: OK / NG / N/A
- **Aggressor**: NEXT/FEXT aggressor
- **Quality**: 계산/preview 품질 정보
- **Termination / Unit**: TDR termination 및 Ω/ρ, 또는 dB

상단 Summary는 전체 결과의 OK / NG / N/A 개수를 보여줍니다. 정렬은 **Worst Margin / Worst Value / Channel / Result** 기준으로 바꿀 수 있습니다.

### 12.1 Worst Margin 정렬 읽기

같은 분석 항목 안에서 **Margin이 있는 결과를 먼저, Margin 값이 작은 순서로** 표시합니다. Margin이 없는 결과는 뒤쪽의 별도 그룹에 두고 Worst Value의 심각도 기준으로 정렬합니다. 유효 Margin이 같을 때도 Worst Value 기준을 적용합니다. Margin과 심각도까지 같으면 기존 순서를 유지하므로 채널 이름순까지 보장하는 정렬은 아닙니다.

| 같은 분석 항목의 결과 예 | Margin | Worst Margin 정렬 |
|---|---|---|
| 채널 C | −1 dB | 1번째 |
| 채널 A | 0 dB | 2번째 |
| 채널 B | 없음 | 3번째 |

Margin 없음은 여유가 충분하다는 뜻이 아닙니다. Limit 비활성화나 판정 불가 조건을 확인하십시오. **Worst Value**는 RL/NEXT/FEXT에서 값이 큰 쪽, IL에서 값이 더 작은 쪽, TDR에서 Target Ω로부터 편차가 큰 쪽을 우선합니다.

---

## 13. Revision 비교

여러 Touchstone 파일을 Revision으로 열면 동일 논리 채널을 비교할 수 있습니다.

- 최소 2개 Revision이 필요합니다.
- 모든 Revision의 매핑이 확정되어 있어야 합니다.
- 현재 Revision을 Baseline으로 선택하고 채널을 체크한 뒤 RL/IL/NEXT/FEXT 항목에서 Results 영역의 **Compare Revisions**를 사용합니다. 나머지 Revision이 Candidate가 됩니다. 매칭 우선순위는 ID, 대소문자를 구분하지 않는 이름, Alias 순서이며 모호하거나 1:1이 아닌 매칭은 거부합니다. 대응하지 않는 채널/Aggressor는 N/A 행이 될 수 있습니다.
- 비교에는 공통 주파수 대역과 호환되는 입력 및 응답 Reference Impedance가 필요합니다. 결과가 있으면 마지막 완료 분석 설정을, 없으면 메모리 내 설정을 사용합니다. 이 표에서 Both 방향은 Near → Far로 계산하므로 역방향은 Far → Near를 명시적으로 선택합니다. NEXT/FEXT 비교는 Quick Analysis의 수동 Aggressor 필터를 적용하는 대신 Baseline의 동일 Group Aggressor를 열거합니다.
- Raw Δ dB는 Candidate Worst에서 Baseline Worst를 뺀 값입니다. 양의 Improvement는 Candidate가 더 양호함을 뜻하며 RL/NEXT/FEXT는 부호를 반전합니다. Min pointwise improvement는 공통 대역 내 두 주파수 집합의 합집합에서 계산하는 별도 값입니다.
- TDR에는 dB Delta 비교 표가 없습니다. Compare 동작은 Plot을 안내하지만 메인 Plot은 현재 Revision으로 필터링하므로 같은 조건에서 Revision을 전환해 Trace를 확인합니다. 여러 Revision의 TDR 동시 Overlay가 구현되어 있다고 가정하지 마십시오.

Revision 간 비교를 신뢰하려면 같은 물리 신호가 동일한 논리 Channel/Mapping으로 대응되는지 먼저 확인하십시오.

---

## 14. Project 저장과 복원

### 14.1 저장

상단 **Save Project** 또는 **File > Save Project**를 사용합니다. 새 파일명으로 저장하려면 **File > Save Project As...**를 사용합니다.

Schema 1의 `.siproject` JSON 파일에는 분석 설정, Revision 이름, Channel Mapping과 후보, 확인/검토 상태, 선택 채널, 일부 UI 상태, 원본 Touchstone의 상대/절대 경로와 SHA-256 해시가 저장됩니다. 원본 S-parameter 샘플 행렬, 완료된 결과 표/Plot, 임시 바이너리 Cache는 저장하지 않습니다.

> **중요:** `.siproject`는 원본 Touchstone 데이터를 프로젝트 파일 안에 완전히 포함하는 포맷이 아닙니다. 프로젝트를 다른 PC로 옮길 때는 관련 Touchstone 파일도 함께 보관하는 것을 권장합니다.

### 14.2 불러오기

상단 **Open Project** 또는 **File > Open Project...**를 사용합니다. 저장 당시의 상대 경로에서 원본 파일을 찾지 못하면 절대 경로를 확인하고, 그래도 없으면 사용자에게 원본 Touchstone 위치를 다시 지정하도록 요청합니다.

모든 원본을 검증하고 임시 Workspace에 Import한 뒤 활성 프로젝트를 교체합니다. 원본 위치 지정 취소 또는 Import 실패 시 임시 프로젝트가 활성화되지 않습니다. 단, 저장되지 않은 변경 사항 확인에서 Save를 선택하면 이전 프로젝트가 저장될 수 있습니다. 저장된 SHA-256과 현재 원본이 다르거나 저장된 포트가 유효하지 않으면 기존 Mapping을 폐기하고 자동 검출을 다시 수행하며 확인/검토 상태를 해제합니다. 분석 전 Mapping을 다시 검토하고 확인하십시오. 저장된 해시가 없는 이전 프로젝트는 현재 원본을 검증하지만 과거 원본과 동일한지는 확인할 수 없습니다.

### 14.3 프로젝트 및 Limit Preset 크기 (v1.4.5)

프로젝트 JSON과 Limit Preset JSON(Rules > Save Preset... / Load Preset...)은 읽기와 저장에 16 MiB(16,777,216 bytes) 파일 크기 제한을 적용합니다. 정확히 제한 크기인 파일은 크기 검사에서 허용되지만 유효한 JSON 및 해당 형식/Schema 조건을 충족해야 합니다. 크기 초과 출력은 대상 파일을 열기 전에 거부하므로 기존 정상 파일은 보존되고 새로운 초과 크기 파일도 생성되지 않습니다. 읽기 시 크기를 확인하고 최대 제한 크기보다 1 byte 많은 양까지만 읽으며, 크기 초과·읽기 실패·잘못된 JSON 또는 객체가 아닌 JSON은 설정 적용 전에 거부합니다. Preset은 Limit, 목표 임피던스, TDR Limit 및 허용 오차를 저장하며 전체 프로젝트는 저장하지 않습니다. 자동 잘림을 기대하지 말고 저장할 설정/Mapping의 크기를 줄이십시오.

---

## 15. Export

### 15.1 Excel Workbook

**Export XLSX** 또는 **File > Export Excel Workbook...**을 사용합니다. 다음 항목을 선택할 수 있습니다.

- Summary
- Detailed results
- Graphs
- Raw trace data (large)

Raw trace data는 파일 크기가 크게 증가할 수 있습니다. Summary, Detailed results, Graphs는 초기 선택 상태이며 Raw trace data는 초기 미선택 상태입니다. 내보내기는 마지막 완료 분석의 결과/설정과 현재 Plot Snapshot을 사용하며 수정된 설정으로 새 분석을 수행하지 않습니다. XLSX 생성 및 자동 출력 시험만으로 모든 Microsoft Excel 또는 LibreOffice 버전의 호환성이 입증되지는 않습니다. 실제 스프레드시트 호환성은 전수 검증되지 않았습니다.

### 15.2 Plot PNG

**File > Export Plot as PNG...**으로 적합한 Plot 결과가 있을 때 현재 Plot Snapshot을 PNG로 렌더링합니다. ILD, ICN, Eye Diagram 창에서는 내보낼 수 있는 완료 결과에 대해 별도의 Export CSV 및 Export PNG 기능을 제공하며 메인 창 Raw trace 내보내기와 구분됩니다.

### 15.3 Raw CSV

Results에서 **정확히 한 행**을 선택한 뒤 **File > Export Selected Trace as CSV...**을 사용합니다. 사용 가능한 Trace 및 일치하는 완료 분석 Job이 필요합니다. 마지막 완료 분석 설정과 선택 방향 및 Termination으로 Trace를 다시 읽으므로 화면 표시용으로 축소된 데이터가 아닙니다.

- 주파수 영역 CSV: `Frequency_Hz,Real,Imaginary,LogMagnitude_dB,Phase_deg` (Hz, 무차원 복소 성분, dB, 각도), 분석 주파수 대역으로 제한됩니다.
- TDR CSV: `Time_s,Impedance_ohm,Reflection_rho,Termination` (초, Ω, 무차원 반사계수, Termination 이름), 설정된 Stop Frequency까지의 원본 Trace를 변환한 결과입니다.
- CLI `trace` CSV는 별도의 3열 헤더 `Frequency_Hz,Real,Imaginary`를 사용합니다.

Raw CSV는 대상 파일시스템에 독점 생성한 Staging 디렉터리에 기록하며 고정된 동명 `.tmp` 파일을 사용하지 않습니다. 기록과 최종 출력 경로 검사가 성공한 뒤에만 대상 파일을 교체합니다. 검증된 취소/쓰기 실패 조건에서는 기존 출력 파일을 보존합니다.

### 15.4 Mapping CSV

Channel Mapping 메뉴에서 Mapping CSV를 Import/Export할 수 있어 호환되는 포트 구조의 파일에 Mapping을 재사용할 수 있습니다. 신규 출력 형식은 `v3-text-percent`이며 Channel, Group, Alias, ID 텍스트 필드에 `text:` 접두사를 사용하고 공백 문자, 제어 바이트, `%`를 Percent Escape로 기록합니다. 포트 번호는 1부터 시작하는 정수이며 사용하지 않는 Endpoint는 빈 칸입니다. 접두사 및 Escape를 유지하고 Import 후 포트 Mapping을 검토하십시오. 버전 표시 없는 v1과 v2-text-escaped 입력도 읽을 수 있지만 v1.3.4는 v3를 읽지 못합니다. Mapping CSV는 Raw CSV와 동일한 전용 Staging 방식을 사용하므로 검증된 쓰기 실패 또는 최종 교체 실패 시 기존 대상 파일을 자르거나 삭제하지 않습니다.

---

## 16. Advanced 설정

**Advanced**를 펼치면 다음 항목을 사용할 수 있습니다.

- **Marker [GHz]**: 쉼표로 구분한 수동 주파수 마커
- **Performance**: Low / Normal / Maximum
- **Aggressor**: NEXT/FEXT aggressor 지정, 기본은 `AUTO (same group)`
- **TDR time [ns]**: TDR 표시/분석 시간 범위
- **Peak prominence**: 자동 peak 검출 민감도 관련 설정
- **Frequency Limit...**: 현재 dB 분석 항목의 주파수별 Limit

새 GUI/Workspace의 기본값(저장된 Project 또는 Preset을 불러오기 전)은 RL −10 dB, IL −3 dB, NEXT/FEXT −20 dB, TDR 허용 편차 ±10%, 다섯 Limit Check 모두 비활성화, Auto Z₀, TDR 0–3 ns, Quick Analysis 다섯 항목 모두 체크, Normal Performance, Top 3 Marker 및 Peak prominence 0.15입니다. Stop 입력값 0은 Auto를 뜻하며 초기 GUI TDR Stop 3 ns는 Core Settings 기본값과 구분됩니다. Limit는 사용자가 정하는 엔지니어링 기준이며 표준 규격의 합격 기준이 아닙니다.

계산 설정을 변경한 뒤에는 **다시 분석해야 변경값이 계산에 반영**됩니다. 표시 전용 탐색 및 방향 필터는 별개입니다. Export는 마지막으로 완료된 분석 설정을 사용합니다.

---

## 17. 유용한 메뉴

### File
Touchstone/Project 열기, Project 저장(Save Project As 포함), XLSX/PNG/CSV Export를 제공합니다. **New**는 저장하지 않은 변경사항을 확인한 뒤 분석 창을 닫고 Workspace를 비우고 분석 설정을 초기화하며 소유한 Cache를 정리 대상으로 전환합니다. Worker Handle 해제까지 정리가 지연될 수 있습니다. **Exit**는 미저장 변경을 확인하고 프로그램을 종료합니다. 작업 중에는 취소를 요청하며 작업이 끝난 뒤 다시 닫아야 합니다.

### Channel Mapping
매핑 편집/확정과 CSV Import/Export를 제공합니다.

### View
Split View, Maximize Plot, Maximize Results, Channel List, Analysis Settings, Full Screen, Reset Layout을 제공합니다. `Ctrl+1 / Ctrl+2 / Ctrl+3`으로 주요 workspace 모드를 전환하고 `F11`로 Full Screen을 전환할 수 있습니다.

### Analysis
유효한 Source Context에서 ILD, ICN 및 Eye Diagram을 별도 분석 창으로 엽니다. COM은 개발 보류 상태이며 PHY Profile은 현재 기능이 아닙니다.

### Language
메뉴와 선택 항목의 영어 명칭은 **Language**, **English**, **Korean**, **Japanese**로 유지됩니다. 선택은 화면 표시에 적용되고 Preferences에 기억되며 저장 데이터 값이나 숫자 Locale을 변경하지 않습니다. 사용자 설명서는 영문과 한글로 제공되며 Japanese UI 지원이 Japanese 설명서 제공을 뜻하지는 않습니다.

### Limit
Limit Preset 저장/불러오기와 주파수별 Limit 편집을 제공합니다.

### Tools
- **Open Sample Project**
- **Verify Source SHA-256**: 현재 원본 Touchstone이 분석 시점의 source hash와 일치하는지 확인

---

## 18. 문제 해결

| 증상 | 확인할 내용 |
|---|---|
| Touchstone은 열렸지만 채널 분석이 안 됨 | Channel Mapping이 확정되었는지 확인 |
| Channel Mapping이 자동으로 확정되지 않음 | Port label이 모호할 수 있으므로 수동 매핑 또는 Mapping CSV 사용 |
| QUICK ANALYSIS가 실행되지 않음 | 표시된 채널과 분석 항목을 각각 하나 이상 체크하고 모든 Revision의 매핑 확정 여부 확인 |
| 실패 또는 취소 후 현재 결과가 없음 | 표시된 입력/매핑/설정 오류를 해결하고 재분석; 이전 결과를 현재 결과로 해석하지 않음 |
| Source Hash 변경 또는 Cache 검증 실패 | 원본의 동일성을 확인한 후 다시 열기; 소유권/무결성 오류를 우회하지 않음 |
| NEXT/FEXT 결과가 없음 | Victim 외에 같은 Group의 유효한 Aggressor와 Near/Far 매핑이 있는지 확인 |
| Result가 N/A | Limit 활성화 여부, 주파수 Limit 범위, 판정 가능 조건 확인 |
| 설정을 바꿨는데 결과가 그대로임 | 설정 변경 후 분석을 다시 실행 |
| TDR 초기 화면에서 뒤쪽 구간이 안 보임 | **Fit All**로 전체 계산 구간 표시; 실제 분석 범위를 바꾸려면 **TDR time [ns]** 수정 후 재분석 |
| 정상처럼 보이는 TDR 구간이 N/A | Quality, Limit, 실제 선택 시간 범위와 계산 가능 범위 확인; 그래프 확대만으로 분석 범위는 바뀌지 않음 |
| Margin 없는 행이 표 아래에 표시됨 | v1.2.1 Worst Margin의 정상 정렬 규칙; Margin 없음과 OK는 별개 |
| TDR가 예상과 크게 다름 | 주파수 span/spacing, mapping, target Z₀, termination, source 품질 확인 |
| Project가 원본 파일을 찾지 못함 | Touchstone 위치를 다시 지정; 파일이 변경되었다면 mapping 재확인 |
| CSV Export가 안 됨 | Results에서 정확히 한 행 선택 |
| XLSX Export가 안 됨 | 먼저 분석을 완료했는지 확인 |
| macOS에서 실행 경고 | 공식 릴리스/SHA-256 확인 후 macOS Privacy & Security 정책 확인 |

문제가 재현된다면 사용한 SParamView 버전, 운영체제/아키텍처, Touchstone 포트 수, 문제 재현 순서와 오류 메시지를 함께 기록하면 원인 분석에 도움이 됩니다.

---

## 19. 샘플 데이터

저장소의 `examples/`에는 UI 및 회귀시험을 위한 synthetic demonstration fixture가 포함되어 있습니다. 실제 제품의 측정 데이터가 아닙니다. **Open Sample** 또는 **Tools > Open Sample Project**로 기본 사용 흐름을 시험할 수 있습니다.

---

## 20. 데이터 및 개인정보

SParamView의 분석 처리는 로컬에서 수행되며 원본 Touchstone 파일은 읽기 전용으로 사용됩니다. Project와 Export 파일은 사용자가 지정한 로컬 경로에 저장됩니다.

---

## 21. 지원 및 라이선스

SParamView 소스는 MIT License로 배포됩니다. Third-party component와 font는 각각의 라이선스를 유지합니다. 자세한 내용은 저장소의 `LICENSE`, `COPYRIGHT.txt`, `third_party/`를 확인하십시오.

문의: **sparamview@gmail.com**

---

## 22. 문서 검증 근거

v1.2.1에서 도입된 과거 기능은 [v1.2.1 릴리스 노트](Release_1.2.1.md)와 다음 소스 자료를 참고했습니다. 이 버전은 [v1.5.1 릴리즈 노트](Release_1.5.1.md), [임시 캐시 정리](Temporary_Cache_Cleanup.md), [변경 이력](Revision_History.md) 및 [v1.5.1 소스](https://github.com/july-rust/SParamView-Public/tree/v1.5.1)를 참고하십시오. 이전 v1.2.4a 검증 기록은 [이전 릴리스 노트](Release_1.2.4a.md)에 보존되어 있습니다.

- [TDR 초기 축 범위 및 자동 스케일](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/plot.cpp)
- [그래프 조작 및 초기 화면 복귀](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/navigation.cpp)
- [TDR 선택 구간 적합성](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/tdr.cpp)
- [결과 정렬](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/jobs.cpp)
- [범위 포함 여부 및 OK/NG/N/A 판정](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/analysis.cpp)
- [정렬 및 TDR 범위 회귀시험](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/tests/v121_regression_tests.cpp)

---

### 문서 버전

현재 그림은 이미지 출처 파일에 명시된 정확한 후보 소스의 실제 QA 캡처이며, 릴리즈 버전 변경 전이라 화면에는 1.4.4로 표시됩니다. 기존 v1.4.3 자료는 역사적 참고 기록으로 유지합니다: [최종 검증 기록](Final_Release_1.4.3.md), [실제 v1.4.3 Native ARM64 검증 자료](https://github.com/july-rust/SParamView-Public/actions/runs/46136603711/artifacts/15259804829). Actions 자료는 보관 기간이 제한됩니다. 현재 설명서 그림은 합성 데이터를 사용하며 실제 제품 측정이나 정식 v1.4.5 패키지 검증 자료가 아닙니다.




## 23. v1.4.0 주요 기능과 사용법

- Analysis 메뉴에서 ILD, Generic ICN, Eye Diagram 독립 창을 실행합니다. 매핑된 피해 채널과 경로를 선택하고 Auto Analysis/Auto Preview로 초기 조건을 설정하거나 Run Manual로 실제 조건을 입력합니다. 적용 조건, 품질 경고를 확인하고 CSV/PNG를 내보냅니다.
- ILD는 측정 삽입 손실·적합 곡선·편차를 표시합니다. ICN은 매핑된 NEXT/FEXT 경로, 신호/필터 및 독립 경로 RSS 가정에 따른 누화 적분입니다. Eye Diagram은 대역 제한 NRZ 시뮬레이션이며 측정 BER이 아닙니다. 자동 설정은 실제 PHY 설정의 보증이 아닌 참고용 가정입니다.
- Eye Diagram의 DC 누락 시 시작 주파수 10 kHz 이하는 주파수 기준 확인 없이, 10 kHz 초과~100 kHz 미만은 확인 후 실행하며 100 kHz 이상은 차단합니다. 다른 품질 조건은 계속 적용합니다. AC-like 단일 Pole 외삽은 실제 토폴로지나 장시간 패턴을 보증하지 않습니다.
- Language 메뉴와 선택 항목 명칭은 영어로 유지되며 English/Korean/Japanese를 재시작 없이 전환합니다. New는 미저장 변경을 확인하고 작업 공간을 초기화합니다. 복수 Touchstone 파일은 개별 매핑과 순차 처리, 마지막 폴더 및 메인 창 상태 복원을 지원합니다. 분석 창은 화면에 적응하며 설명은 스크롤하고 그래프 영역을 유지합니다. 테이블·Overlay·렌더링을 최적화했습니다.
- 기본 Limit: RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, TDR ±10%; 기본 체크 해제. 규격이 아닌 변경 가능한 예시입니다.
- Windows 사용자 ZIP과 검증용 전체 QA ZIP을 분리했습니다.

**적용 범위:** 엔지니어링 참고용입니다. COM은 개발 보류되어 메뉴에 없으며 IEEE/SNIA/MIPI 적합성, 측정 BER, 모든 물리 장치/HiDPI 검증을 보증하지 않습니다.

[Release notes](Final_Release_1.4.3.md) · [ILD](Channel_Analysis_ILD_012_05.md) · [ICN](Channel_Analysis_ICN_012_06.md) · [Eye Diagram](Channel_Analysis_Eye_012_07.md) · [AC/Auto](qualification/012_54_AC_Auto_Analysis.md).


## v1.4.3 — Auto-to-Manual / Eye Diagram

Auto Analysis/Auto Preview 성공 시 실제 계산에 사용한 설정값을 Manual 영역에 반영합니다. 다른 항목을 수정해도 수정하지 않은 주파수 및 ICN 수치 설정은 계산 정밀도를 유지합니다. 가정값을 검토한 후 실제 조건을 입력하십시오. PHY Profile은 제거되었으며 Eye overlay 세로축 범위에는 비교 기준인 TX incident 전압 레벨을 포함하며 RX 파형을 추가하는 것은 아닙니다. Eye overlay는 전체 주기적 Frame에서 최대 64개의 실제 2 UI 파형을 선택하며, 존재하는 인접 비트 조합 및 Height를 결정하는 두 파형을 포함합니다. 수치 계산은 전체 Frame을 사용합니다. COM은 개발 보류 상태입니다.

## v1.4.2 — Eye Diagram Multi View

Eye Diagram에 기존 개별 표시와 함께 **그래프 3개 모두** 옵션을 추가했습니다. Eye overlay (2 UI), TX/RX 파형, Impulse/Unit pulse를 같은 분석 결과에서 표시하며, 독립 축·확대·이동 및 선택한 화면의 PNG Export를 지원합니다. 좁은 화면에서는 세로 배치와 스크롤을 사용합니다. 기존 시뮬레이션 한계는 변경하지 않습니다.

## v1.4.1 — 창 및 작업 공간 동작

- **v1.4.1:** 파일 > 새로 만들기는 저장 확인 후 ILD·ICN·Eye Diagram 창을 닫으며 취소 또는 저장 실패 시 기존 작업을 유지합니다. 파일 > 종료는 기존 저장·캐시 정리 절차를 사용합니다. 창을 현재 모니터의 논리 작업 영역에 맞추며 사용자 정의 대화상자는 본문 스크롤과 하단 고정 버튼을 사용합니다. 파일 선택은 공통 Qt 대화상자를 사용합니다.
고해상도 배율 적용 시 물리 픽셀이 아닌 논리 픽셀을 기준으로 동작합니다. 지나치게 작은 작업 영역은 플랫폼·위젯의 최소 크기 제한을 받을 수 있으며 모든 실제 모니터와 배율 조합에 대한 검증을 의미하지 않습니다.

## 24. 분석 기능별 계산 원리 및 실무 사용법 (v1.4.3)

이 장은 v1.4.3 수치 계산 설명을 유지하면서 명시된 범위의 v1.4.5 수정 사항(ICN 적분, Eye 검증 등)을 설명합니다. 실제 구현된 C++ 동작에 대한 설명이며 IEEE 적합성 시험 방법이 아닙니다. 계산 예시는 수식 이해를 위한 가상 수치이며 아래 화면의 측정 결과가 아닙니다. 화면은 합성 QA 데이터로 생성하며 [이미지 출처](images/README.md)를 참고하십시오. 과거 Tag 소스 링크는 v1.4.4를 포함하여 해당 공식 배포 버전을 가리킵니다. 실제 화면 캡처 버전은 별도로 명시합니다. 25장에 유지보수 변경 사항을 설명합니다. 내부 연산은 Hz, s, V, Ω를 사용하고 GUI에서는 GHz, ns/ps, mV, dB 등으로 표시합니다.

### 24.1 Touchstone 데이터와 Channel Mapping

1. 지원되는 SNP 또는 2.x Touchstone 파일을 엽니다(Parser 조건은 5장 참조). 주파수 범위, Reference Impedance, Port 이름과 물리적 방향을 확인합니다. RI, MA, DB 형식은 같은 복소수를 나타냅니다. 각각 $S=x+jy$, $S=M e^{j\theta}$, $S=10^{D/20}e^{j\theta}$입니다. 지수의 위상은 radian이며 Touchstone 파일의 위상은 degree입니다.
2. Revision마다 Single-ended 또는 Differential Channel Mapping을 확인합니다. Differential은 Near P/N과 Far P/N의 극성을 확인합니다. 이름이 비슷하다는 이유로 물리 Pair를 확정하면 안 됩니다.
3. Victim, 필요한 Aggressor, 방향, 주파수/시간 범위를 선택합니다. Quick Analysis 또는 개별 분석을 실행합니다. ILD, ICN, Eye Diagram은 별도의 Analysis 메뉴를 이용합니다.
4. 결과의 Status, Quality, Worst point 및 전체 그래프를 검토하고 Export합니다. Revision 비교는 매핑·방향·종단·기준 임피던스·Limit를 일치시킵니다. 결과가 없는 경우 PASS로 해석하지 않습니다.

동일한 호환 Reference를 갖는 물리 P/N Pair에 대해 Differential power-wave의 단위벡터는 $u=(1,-1)^T/\sqrt{2}$입니다. 실제 계산되는 차동 응답은 다음과 같습니다.

$$S_{dd}=u_r^T S_{\mathrm{physical}}u_s=\tfrac12(S_{r_p s_p}-S_{r_p s_n}-S_{r_n s_p}+S_{r_n s_n}).$$

$r$은 응답, $s$는 입력 Endpoint입니다. S-parameter의 행은 응답 Port, 열은 입력 Port입니다. Single-ended의 벡터 가중치는 1입니다. 위 식은 실제 구현된 Projection이며 서로 다른 기준 임피던스의 임의 Renormalization이 아닙니다. 물리 Port가 각각 50 Ω이면 차동 Reference는 100 Ω입니다. Quick 분석은 SE와 Differential 간 Cross-mode 누화를 계산하지 않습니다.

측정 주파수 사이의 복소 보간은 $S(f)=(1-a)S_i+aS_{i+1}$, $a=(f-f_i)/(f_{i+1}-f_i)$입니다. dB 값만 보간하는 것이 아니며, 측정 범위를 넘어서는 분석 조건이 새로운 측정값을 만들어내지는 않습니다.

구현 근거: [Trace 및 방향](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/trace.cpp), [Endpoint 및 종단](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp), [IBIS Touchstone 2.1 규격](https://ibis.org/touchstone_ver2.1/touchstone_ver2_1.pdf).

### 24.2 Return Loss / Insertion Loss / NEXT / FEXT

네 가지 Quick 주파수 분석은 선택된 복소 S-parameter $H(f)$에 대해 $D(f)=20\log_{10}|H(f)|$ dB를 표시합니다. 크기가 0이면 음의 무한대입니다. 일반적으로 양수로 정의하는 Return Loss 및 Insertion Loss는 $-D$입니다. **프로그램의 Quick 그래프는 부호가 있는 S-parameter dB**를 사용합니다.

| 분석 | Forward (Near → Far) | Reverse (Far → Near) | 양호한 경향 |
|---|---|---|---|
| RL | Victim Near 반사: S11/Sdd11 | Victim Far 반사: S22/Sdd22 | 더 음수 |
| IL | Victim Near 입력 → Far 출력: S21/Sdd21 | S12/Sdd12 | 수동 Through 경로에서 0 dB에 가까울수록 |
| NEXT | Aggressor Near 입력 → Victim Near 응답 | Aggressor Far → Victim Far | 더 음수 |
| FEXT | Aggressor Near 입력 → Victim Far 응답 | Aggressor Far → Victim Near | 더 음수 |

예를 들어 $|S_{11}|=0.1$이면 -20 dB (양수 Return Loss 20 dB)이며 반사 power-wave 전력 비율은 $|S_{11}|^2=1\%$입니다. $|S_{21}|=0.5$이면 약 -6.02 dB이며 호환되는 power-wave 기준에서 전달 전력 비율은 25%입니다. 누화 응답 크기 0.01은 -40 dB, 전력 비율 0.01%입니다. 이는 Wave 비율이며 임피던스 부정합 회로의 실제 부하 전압 또는 소비 전력과 동일하다고 단정하면 안 됩니다.

Both 방향을 선택했을 때 RL/IL의 방향 차이는 공통 주파수 범위에서 복소 보간을 적용한 $\max_f|D_{\rm forward}(f)-D_{\rm reverse}(f)|$입니다. 차이가 크면 비대칭이나 매핑 이상을 확인할 수 있으나 독립적인 적합성 판정 기준은 아닙니다. 호환되는 정규화 조건에서 상호적인 회로의 전달 응답은 같을 수 있지만 양단 반사는 다를 수 있습니다.

Quick 주파수 분석에서는 P/N 극성과 물리적 Near/Far 매핑을 각각 확인합니다. 물리 Port의 기준 임피던스는 유한한 양수여야 하며 각 Pair 내 P와 N의 Reference는 상대 허용 오차 1e-10 이내에서 일치해야 합니다. 다르면 매핑을 거부하며 임의의 불일치 Pair Renormalization을 수행하지 않습니다. 각 차동 Endpoint의 Reference는 P-port Reference의 두 배이며, 입력과 응답 Reference는 서로 다를 수 있습니다. 24.1장의 물리적 Projection은 +1/sqrt(2), -1/sqrt(2) 가중치를 사용하고 Single-ended Endpoint는 1을 사용합니다. 지원되는 Mixed-mode 입력은 Cache에서 물리적 Endpoint 벡터를 선언된 Basis로 Projection하며 Mixed-mode Order만으로 Near/Far 방향을 확정하지 않습니다. Quick NEXT/FEXT는 SE/Differential 간 경로를 제외합니다. 다른 Port가 원본 Reference에 정합된 조건의 산란파 비율이며 실제 부하 회로의 전압 전달비는 아닙니다.

구현 근거: [trace.cpp](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/trace.cpp).

### 24.3 Limit 및 Worst Margin 계산

기본 예시 값은 RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, TDR 허용 오차 10%입니다. 체크박스는 처음에 해제되어 있습니다. 실제 인터페이스 규격에 맞는 Limit를 직접 입력해야 합니다.

계산된 $D(f)$와 Limit $L(f)$로부터 Margin은

$$m(f)=\begin{cases}D(f)-L(f),&\text{IL}\\ L(f)-D(f),&\text{RL, NEXT, FEXT}\end{cases}$$

이며 Worst Margin은 평가된 Margin의 최솟값입니다. 주파수별 Limit는 입력된 dB 값 사이를 선형 보간하며 정의된 범위를 벗어나면 외삽하지 않습니다. TDR Margin은 Ω 단위의 $m(t)=Z_{\rm target}p/100-|Z(t)-Z_{\rm target}|$입니다 ($p$: 허용 오차 %).

예시: RL -14 dB, Limit -10 dB이면 +4 dB입니다. IL -4 dB, Limit -3 dB이면 -1 dB입니다. TDR Target 100 Ω, 허용 오차 10%이면 범위는 90~110 Ω이며 112 Ω 지점의 Margin은 -2 Ω입니다. 위반이 검출되면 다른 결과 일부가 없더라도 NG이고, 위반이 없지만 데이터 부족·유효하지 않은 값·범위 부족 등이 있으면 N/A입니다. OK는 설정된 공학적 Limit를 만족했다는 뜻이지 표준 인증을 의미하지 않습니다.

Quick 주파수 분석에서 Start = 0은 원본의 첫 주파수부터 사용한다는 의미이며 측정 DC를 요구하지 않습니다. 자동/무제한 Stop은 원본의 마지막 주파수를 사용합니다. 요청한 양수 Start 또는 유한 Stop이 원본 범위를 벗어나면(주파수 비교 허용 오차 적용) 범위 부족이며, 겹치는 범위가 없으면 오류입니다. 측정 범위 안의 분석 양 끝점은 복소 선형 보간합니다. 판정 주파수는 분석 범위 내 원본 샘플과 양 끝점에 더하여, Limit 활성 시 분석 구간 내부에 있는 주파수 Limit의 처음/마지막 경계 및 실제 기울기 변화점을 포함합니다. 구현 허용 오차 안의 중복 직선상 Limit 점은 응답 샘플을 추가하지 않습니다. 응답은 복소수로, Limit은 dB로 보간합니다. 원본 주파수 사이의 Manual Marker는 복소 보간을 이용한 표시 전용이며 Pass/Fail을 변경하지 않습니다. 샘플/보간 기반 판정이 연속 주파수 전체의 규격 충족을 보장하지는 않으며 성긴 측정 간격은 좁은 Notch를 놓칠 수 있습니다.

Worst Value는 RL/NEXT/FEXT에서 평가된 부호 있는 dB의 최댓값, IL에서 최솟값입니다. Worst Margin은 사용 가능한 평가 Margin의 최솟값이며 다른 주파수에서 발생할 수 있습니다. 유한 dB Margin이 8 * double Machine Epsilon * max(1, |D|, |L|) 이내에서 0에 가까우면 비교 시에만 0으로 정규화하며 표시 자릿수 반올림으로 판정하지 않습니다. 정확히 크기가 0이면 음의 무한대 dB로, 해당 지점에서 유한한 RL/NEXT/FEXT 상한은 만족하고 유한한 IL 하한은 위반합니다. 이는 데이터 누락이 아닙니다. 유효하지 않은 Trace 입력은 거부하며 개별 경로 계산 오류는 오류 설명과 함께 N/A로 처리합니다. 활성 Limit에서는 NG가 미확인 샘플이나 요청 범위 부족보다 우선합니다. 위반이 없더라도 필수 범위 부족 또는 Margin을 사용할 수 없는 조건은 OK를 허용하지 않습니다. 요청 구간 일부의 평가 Margin이 표시될 수 있지만 전체 구간 PASS로 해석하면 안 됩니다.

구현 근거: [analysis.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/analysis.cpp), [Limit 보간](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp).

### 24.4 Quick TDR — 반사 응답으로 임피던스 계산

TDR을 선택한 후 Reference 또는 반대쪽 종단 조건, Target 임피던스, 실제 분석 시간 범위를 설정합니다. 화면의 확대 범위와 분석 범위는 구분합니다. Quality를 확인한 후 임피던스를 해석합니다. Reference 종단은 나머지 물리 Port가 Reference에 정합된 원본 S-parameter를 유지합니다. 다른 종단은 매핑된 반대쪽 Endpoint에 적용합니다.

기준 임피던스 $Z_0$, 계산된 실수 Step Reflection $\rho(t)$에 대해

$$Z(t)=Z_0\frac{1+\rho(t)}{1-\rho(t)}.$$

예를 들어 100 Ω Reference에서 $\rho=+0.1$이면 122.22 Ω, $\rho=-0.1$이면 81.82 Ω입니다. 반사 Step이 양수이면 추정 임피던스가 증가하고 음수이면 감소합니다. Open 부근의 특이점은 유효한 유한 임피던스가 아닙니다.

구현에서는 균일 주파수 Grid에 복소 보간 후 Kaiser Window $W(u)=I_0(\beta\sqrt{1-u^2})/I_0(\beta)$ ($u=f/f_{\max}$, $I_0$: 수정 Bessel 함수, $\beta$: Window Taper 계수)를 적용합니다. Hermitian 대칭으로 음수 주파수를 구성하고 IFFT, 시간 원점 이동, Impulse 누적 사다리꼴 적분을 수행합니다. 시간 샘플 간격은 $\Delta t=1/(2f_{\max})$, 주기적 FFT 시간 범위는 $1/\Delta f$입니다. 실제 선택 가능한 양의 시간 구간은 $0.45/\Delta f$까지 제한합니다. 샘플 간격이 계측기의 분해능을 의미하는 것은 아닙니다. DC가 누락된 경우 첫 두 실수 반사 샘플로 선형 DC 외삽을 수행하고 DC는 실수로 강제합니다. 저주파 Gap이 상한 주파수의 10%를 초과하거나 DC 값이 비정상인 경우 차단합니다.

균일 Grid의 절대 복소 S 오차가 0.05를 초과하면 원래 주파수 구간을 사용하는 비균일 Step 적분으로 전환합니다.

$$\rho(t)=\frac{\Re S(0)}{2}+\int_0^{f_{\max}}\frac{W(f)[\Re S(f)\sin(2\pi ft)+\Im S(f)\cos(2\pi ft)]}{\pi f}\,df.$$

적분 차수와 보간 민감도를 비교하며 수치 조건을 만족하지 않는 경우 결과 품질을 제한합니다. 이는 계측기 정확도 규격이 아닌 Preview 수치 기준입니다. 고주파 대역이 넓을수록 짧은 구조를 분리하는 데 유리하지만 DC 누락, 주파수 간격, Noise 및 Window의 영향을 받습니다. 전파 속도 $v_p$를 별도로 알고 있을 때 반사 왕복 시간으로부터 거리 $d=v_p t/2$를 추정할 수 있습니다. 이는 공학적 거리 환산 예시이며 프로그램이 유전율이나 실제 거리를 자동 측정한다는 뜻이 아닙니다.

반대편 물리 종단은 구동 Port 및 종단 Port로 S 행렬을 분할한 후 $a_L=\Gamma_L b_L$ 경계조건으로 $(I-\Gamma_L S_{LL})a_L=\Gamma_L S_{LN}a_N$을 풀고 $b_N=S_{NN}a_N+S_{NL}a_L$을 계산합니다. 비특이 조건의 등가 반사식은

$$S_{\rm eff}=S_{NN}+S_{NL}(I-\Gamma_L S_{LL})^{-1}\Gamma_L S_{LN}.$$

단일 저항 종단은 $\Gamma_L=(R-Z_0)/(R+Z_0)$이며 Open은 +1, Short는 -1입니다. Floating P–N 100 Ω과 P/N 각각 50 Ω-to-GND는 Common-mode 경계조건이 다르므로 동일 종단으로 취급하지 않습니다. 해가 일치하지 않거나 입력 응답이 유일하지 않은 경우 차단합니다.

구현 근거: [tdr.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/tdr.cpp), [termination.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp).

### 24.5 ILD (Insertion Loss Deviation)

**Analysis → ILD**에서 소스 Revision, 확인된 Port Mapping의 Victim(전송 채널 하나), Direction(Forward 또는 Reverse)을 선택합니다. Worker는 원본 SHA-256과 Mapping을 검증한 뒤 복소 전송 특성 $H(f)$를 추출합니다. Single-ended는 S21/S12, Differential은 Sdd21/Sdd12(고정 물리 Port 번호가 아닌 논리적 채널 이름)입니다. Aggressor는 필요하지 않습니다. 별도로 임피던스를 재정규화한 전압 Gain이 아닌 추출된 S-parameter의 Magnitude를 사용합니다.

![후보 ILD 분석 화면](images/04_ILD.png)

**Loss 및 모델.** 부호 있는 Quick IL과 달리 ILD는 Loss 부호 규칙 $A(f)=-20\log_{10}|H(f)|$ (dB)를 사용합니다. Magnitude 0.5는 +6.0206 dB, Magnitude 2는 -6.0206 dB입니다(Gain을 제한하지 않음). $F>0$는 선택된 측정 데이터의 마지막 주파수(Hz)이며 $x=f/F$로 정규화합니다. $x$는 무차원이고 계수 단위는 dB입니다. Fit model은 Linear, Root + linear, Root + linear + quadratic입니다.

$$\widehat A=a_0+a_1x,\qquad \widehat A=a_0+a_1\sqrt{x}+a_2x,\qquad \widehat A=a_0+a_1\sqrt{x}+a_2x+a_3x^2.$$

기본 모델은 Root-linear입니다. 이는 매끄러운 손실을 근사하기 위한 공학적 모델로, 계수 자체를 동박·유전체의 직접 측정값으로 해석하면 안 됩니다. 실제 측정 대역폭 $B=f_{\rm last}-f_{\rm first}$ (Hz)로 정규화한 사다리꼴 Cell 가중치 $w_i=(\Delta f_{\rm left}+\Delta f_{\rm right})/(2B)$를 사용하여 $\sum_i w_i[A_i-\widehat A_i]^2$를 최소화합니다. 양쪽 끝에서 없는 구간은 0이며 가중치 합은 1로, 비균일 간격을 반영합니다. 직접 역행렬 대신 두 번 재직교화한 Modified Gram–Schmidt QR로 계산합니다. 요청 범위 양 끝을 포함하여 실제 측정 Bin만 이용하며 경계 보간 Bin 생성, 균일 Resampling 또는 외삽은 하지 않습니다.

**Peak 및 RMS.** 편차 $e_i=A_i-\widehat A_i$는 부호 있는 dB이고 최대 절대 편차는 $\max_i|e_i|$입니다(Peak-to-Peak이나 최대 양의 편차가 아님). 해당 절댓값에 처음 도달한 측정 Bin의 주파수를 표시하며 편차가 모두 정확히 0이면 첫 Bin을 선택합니다. RMS는 선형 연결된 편차를 제곱하여 대역폭 전체에 대해 정확히 적분합니다.

$$e_{\rm RMS}=\sqrt{\frac1B\sum_i\frac{f_{i+1}-f_i}{3}(e_i^2+e_ie_{i+1}+e_{i+1}^2)}.$$

예시: +0.5 dB 편차는 Loss가 Fit보다 0.5 dB 크고, -0.5 dB 편차는 작습니다. 한 구간의 편차가 -1에서 +1 dB로 선형 변화하면 구간 RMS는 $1/\sqrt3\approx0.577$ dB이며 1 dB가 아닙니다. RMS는 대역 적분으로 단순 Sample RMS 또는 양 끝 편차 제곱을 사다리꼴 적분한 값의 제곱근과 다릅니다.

**Auto 및 Manual.** Auto Analysis는 Root + linear 및 측정 시작/종료 주파수를 선택합니다. 관측 모델의 경험적 판단으로 AC-like Pole을 검출하면 요청 시작은 측정 시작과 Pole 주파수의 10배 중 큰 값으로 설정되며 제외된 대역은 평가하지 않습니다. 실제 회로 구조를 확정하는 것은 아닙니다. Auto Analysis 성공 시 결정된 요청 시작/종료 주파수(실제 포함된 첫/마지막 Bin과 다를 수 있음) 및 모델을 Manual에 전달합니다. Run Manual은 전달된 값 또는 편집된 값을 사용합니다. 주파수 입력 단위는 GHz이고 초기 Manual 값은 0과 30 GHz입니다. 분석 입력을 변경하면 결과가 무효화되므로 Export 전에 다시 실행합니다.

**결과 읽는 방법.** 상단은 원본 Loss(파란색)와 Fitted Loss(주황색), 하단은 부호 있는 ILD, 0 기준선 및 Peak 점선을 표시합니다. X축은 GHz, Y축은 dB입니다. Summary는 Band RMS, Peak Absolute와 해당 주파수, Sample 수 및 실제 측정 대역을 표시합니다. Detail Y range는 보기만 변경합니다. CSV에는 요청/실제 범위, 정규화, 계수, 가중치, RMS 정의, Peak 주파수, 소스 식별 정보 및 Bin별 값(주파수 열 GHz, 범위 Metadata Hz)을 기록하며 PNG는 그래프를 Export합니다. 같은 모델과 실제 대역에서 비교하십시오. 작은 편차는 해당 추세 대비 매끄러운 손실을 의미하지만 절대 IL이 작다는 보장은 아닙니다.

**유효 조건과 제한.** 주파수는 유한하고 0 이상이며 엄격하게 증가해야 하고, 복소 데이터는 유한하며 기준 임피던스는 유한한 양수여야 합니다. Fit 계수보다 많은 Bin(모델별 최소 3, 4, 5개, 최대 1,048,576개)이 필요합니다. 잘못된 범위/가중치, Fit 범위의 Zero Magnitude, Rank 부족 또는 수치적으로 불안정한 Fit, 비유한 계수/편차/RMS는 거부합니다. DC는 필수가 아닙니다. 실패하거나 무효화된 분석은 이전 결과를 Export할 수 없습니다. IEEE weighted FOM_ILD나 IEEE/MIPI 규격 검증이 아닌 Generic ILD이며 VALID는 계산 상태로 표준 PASS/FAIL이 아닙니다. 그림은 합성 ILD 데이터를 사용한 실제 후보 QA 캡처입니다. VALID는 계산 상태이며 규격 합격을 의미하지 않습니다.

구현 근거: [ild.cpp](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/channel_analysis/ild.cpp), [ILD 수치 검증 기록(012_44 수정사항 참조; 기존 012_05의 비가중 계산 및 기본 모델 설명은 과거 기록)](Channel_Analysis_ILD_012_05.md).

### 24.6 ICN (Integrated Crosstalk Noise)

**Analysis → ICN**에서 SHA 검증된 하나의 Source Revision과 확인된 Victim Mapping을 선택합니다. 방향 및 동일 Group/Single-ended·Differential Mode의 서로 다른 (Aggressor ID, NEXT/FEXT 유형) 경로 1~32개를 선택합니다. Forward는 Near, Reverse는 Far에서 인가하며 NEXT는 Victim의 인가측, FEXT는 반대측 응답입니다. Auto는 호환되는 다른 Channel마다 두 유형을 선택하며 0개 또는 32개 초과 시 임의로 자르지 않고 거부합니다. Auto Analysis는 참고용 조건을 사용합니다. 실제 Baud, TX Vpp, Rise Time(10~90%), RX 대역폭과 적분 범위를 알고 있으면 Run Manual을 사용합니다. 다중 경로는 Independent-path RSS 체크(초기 활성)가 필요합니다. 동일 Aggressor의 두 경로라도 독립성은 측정 결과가 아니라 가정입니다. **All three graphs**에서 Power Sum, Weighted Noise PSD, Cumulative RMS를 함께 확인할 수 있습니다. 초기 화면은 Total 포함 Cumulative RMS입니다.

![후보 ICN Cumulative RMS 화면](images/05_ICN.png)

합성 데이터를 사용한 실제 후보 Cumulative RMS 화면입니다. 이 그림은 세 가지 그래프의 동시 표시를 보여주지는 않습니다.

동일 확률의 독립적인 평균 0 NRZ Symbol에 대해 $T=1/R_s$, $\sigma_V=V_{pp}/2$, $\sigma_t=t_{10-90}/2.5631031310892007$, $\mathrm{sinc}(x)=\sin(x)/x$로 정의합니다. $R_s$는 Symbol Rate(baud, 이진 NRZ Bit Rate), $V_{pp}$는 선택한 Mode의 절대 Peak-to-Peak 전압, $t_{10-90}$은 Gaussian Rise Time(s), $f_{\rm RX}$는 1차 RX 전압 −3 dB 대역폭(Hz)입니다. 실제 구현된 단측 Weighted PSD(V²/Hz)는

$$P(f)=2\sigma_V^2 T\mathrm{sinc}^2(\pi fT)\exp[-(2\pi f\sigma_t)^2]\frac1{1+(f/f_{\rm RX})^2}.$$

NRZ PSD, Gaussian Edge Power Weighting 및 RX Power Response를 곱하며 0 Hz 이상의 주파수만 적분하고 계수 2를 중복 적용하지 않습니다. 각 경로의 전달 응답 $H_k(f)$에 대해 출력 PSD는 $P_k(f)=|H_k(f)|^2P(f)$입니다. Power Sum은 가중 전의 $10\log_{10}\sum_k|H_k|^2$이며 −300 dB는 화면과 CSV Power dB Curve의 하한일 뿐 Noise에 더하는 값이 아닙니다. PSD 그래프는 mV²/GHz 단위이며 1 V²/Hz = $10^{15}$ mV²/GHz입니다. v1.4.5는 과거 끝점 사다리꼴 적분 대신 연속 Weighted PSD를 적응형 Gauss–Legendre 적분합니다. H의 실수부와 허수부를 각각 선형 보간한 뒤 크기를 제곱합니다. Symbol Rate, RX 및 0이 아닌 Gaussian Edge 스케일로 초기 분할하고 $|q_8-q_4|\le 2\times10^{-11}\max(q_8,q_4)$이면 수용, 아니면 이분합니다. 최대 깊이 20, 전체 Panel 4,194,304개 제한을 적용합니다. 다중 경로 PSD Sample 공유(최대 65,536 구간)는 경로별 전달함수와 Refinement 판정을 유지합니다. 수렴 실패 또는 계산량 초과는 오류이며 국소 수렴 기준은 전체 물리 오차 한계가 아니고 관측되지 않은 응답은 복원하지 않습니다.

$V_k(f_j)=\sqrt{\int_{f_{\rm start}}^{f_j}|H_k(f)|^2P(f)\,df},\quad V_{\rm total}=\sqrt{V_{\rm NEXT}^2+V_{\rm FEXT}^2}.$

각 Group RMS는 경로 분산 합의 제곱근입니다. 각 경로 기여율은 Total이 0이 아닐 때 $100(V_k/V_{\rm total})^2$이며 Total이 0이면 0입니다. 예를 들어 독립 NEXT 3 mV RMS, FEXT 4 mV RMS이면 Total은 7 mV가 아니라 5 mV이며 각각의 전력 기여율은 36%, 64%입니다. 상관된 Aggressor를 단순 RSS로 계산할 수는 없습니다.

Auto 조건은 요청 시작 = 0 Hz; Cap=min(10 GHz, 측정 최대 주파수), Symbol Rate=min(4.5 GBd, Cap/1.5), TX 400 mVpp, Rise Time 30 ps, RX Bandwidth=Cap입니다. 실제 회로의 TX 조건을 자동 추출한 값이 아닙니다. Auto 성공 시 실제 설정 및 경로를 Manual 영역에 반영하며 수정하지 않은 수치의 계산 정밀도를 유지합니다. Manual 입력 단위는 GBd, mVpp, ps, 주파수/RX GHz입니다. 요청/측정 대역 교집합을 적분하고 경계점을 보간합니다. 대역이 잘리거나 실제 시작 >0 Hz이면 WARNING / Band-limited이며 누락 DC 및 대역 밖 Noise는 외삽하지 않습니다. 양의 폭 교집합 부재, 중복/비호환 경로, 비유한 입력, Grid 불일치, Stimulus/Response Reference 불일치(상대 차이 >1e-9)는 거부합니다. Baud, Vpp, RX Bandwidth는 양수, Rise Time은 0 이상입니다. Source 262,144개 주파수 및 경로×Bin 2,097,152개 제한입니다. 입력 변경 시 기존 결과와 Export는 무효화되므로 재실행합니다. 같은 조건에서는 결과가 낮을수록 유리하지만 보편적인 ICN 합격 Limit 또는 IEEE/SNIA 적합성을 의미하지 않습니다.

**그래프 및 Export.** 주파수 축은 GHz입니다. Power Sum은 가중 전 NEXT/FEXT Group, Weighted PSD는 Group과 경로별 mV²/GHz, Cumulative RMS는 Group/Total/경로별 mV입니다. Cumulative RMS는 실제 시작에서 0, 감소하지 않으며 마지막 점은 보고 RMS와 동일합니다. 급증 대역의 기여를 확인합니다. Mapping, 방향, Reference, 실제 대역, TX/RX, 경로 집합을 동일하게 비교합니다. VALID/WARNING 결과만 Export 가능하며 CSV에는 SHA, Revision, Mapping/Settings Identity, Algorithm/Version, Mode, 방향, 요청/실제 대역과 전기 조건(Hz, baud, V, s), 경로 ID/유형/Parameter/RMS/기여율이 포함됩니다. 데이터 열은 Frequency_GHz, NEXT/FEXT_Power_dB, NEXT/FEXT_PSD_V2_per_Hz, NEXT/FEXT/Total_Cumulative_RMS_mV 및 경로별 PSD V²/Hz / RMS mV입니다. 그래프와 CSV의 PSD 단위가 다릅니다. PNG는 선택된 Metadata와 현재 그래프 기록이며 전체 수치 자료가 아닙니다. 두 형식은 Protected Save를 사용합니다. Generic IID NRZ/RSS는 상관된 Coherent Crosstalk, PAM4, 실제 PHY별 Filter/Equalization, COM 및 측정 BER을 모델링하지 않습니다. v1.4.4 부록의 ADV-01 미해결 상태는 과거 기록이며 v1.4.5는 수정 적분을 적용하고 합성 검증 범위만 보증합니다.

구현 근거: [icn.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/channel_analysis/icn.cpp), [ICN 수치 검증 기록](Channel_Analysis_ICN_012_06.md).

### 24.7 Eye Diagram — NRZ 시뮬레이션

**Analysis → Eye Diagram**에서 Source, 물리 Mapping, 방향을 확인합니다. Auto Preview로 빠르게 분석하거나 Manual 설정의 Bit Rate, Analysis Cap, Pattern, FFT Length, Samples/UI, TX/RX 전기 조건을 확인하고 Run Manual을 실행합니다. 가정과 DC 상태, RX 입력 범위, Eye Height, Eye Width 및 경고를 함께 봅니다.

- **Eye overlay (2 UI)**: RX 파형을 위상 정렬하여 중첩합니다. Threshold와 High/Low Envelope 또는 Sampling Marker를 확인합니다. 동일 조건에서 Eye가 높고 유효 위상 구간이 넓을수록 유리한 경향입니다.
- **TX / RX waveform**: 원래 입력 대비 수신 진폭, 지연, Ringing, ISI(Inter-Symbol Interference)를 확인합니다.
- **Impulse / Unit pulse**: 정규화된 Impulse와 1 UI 높이 1 Pulse의 채널 응답입니다. 응답 Tail로 이전 Symbol이 뒤 Symbol에 미치는 영향을 파악합니다.
- **All three graphs**: 위 세 그래프가 하나의 동일한 분석 결과를 공유합니다. 표시 모드를 바꿔도 재분석하지 않습니다. 넓은 화면에서는 보조 그래프를 나란히 배치하고 좁은 화면에서는 세로로 쌓아 스크롤합니다. 각 그래프의 마우스 Wheel 확대, Drag 이동, Double Click 초기화는 독립적입니다. PNG Export는 선택된 개별 또는 전체 View를 저장하며 CSV는 원본 수치 데이터를 유지합니다.

![후보 Eye Diagram Multi View 화면](images/06_Eye_Multi_View.png)

![후보 실제 Eye Diagram 전체 PNG Export](images/07_Eye_Multi_Plot.png)


NRZ Bit Rate $R_b$, Samples/UI $M$, FFT Length $N$에 대해

$$UI=1/R_b,\quad f_{\rm ref}=R_b/2,\quad f_s=MR_b,\quad \Delta t=1/f_s,\quad \Delta f=f_s/N.$$

정방향/역방향은 확인된 Mapping의 S21/S12(Single-ended) 또는 Sdd21/Sdd12(Differential) 복소 전달값을 사용하며 dB 크기만 사용하지 않습니다. TX Low/High는 Reference Plane의 Incident Wave 전압이며 비정합 드라이버 출력 전압이 아닙니다. 동일한 실수 TX/RX Reference Impedance와 정합 조건이 필요합니다. Manual에서 TX High는 Low보다 커야 하고 RX Minimum < Threshold < Maximum이어야 합니다. 유한하지 않은 입력 또는 선언한 RX 선형 범위를 벗어나는 파형은 차단합니다.

FFT Length는 1024~65536의 2의 거듭제곱, Samples/UI는 8~128의 2의 거듭제곱이며 N/M은 32 이상의 정수여야 합니다. Cap은 Reference Frequency와 첫 양의 측정 주파수 이상, 측정 최대 주파수와 시뮬레이션 Nyquist 이하(경계 포함)여야 합니다. Analysis Cap은 Reference Frequency와 독립적이며 측정 데이터 및 시뮬레이션 Nyquist 범위 안에 있어야 합니다. v1.4.7 소스는 엄격한 선형 위상 검증(격자 밖 Cap의 상단 보간 샘플 포함)을 통과하면 위상을 제거한 뒤 보간하고 복원합니다. 그 외에는 복소 선형 보간을 사용하며 Cap이 이산 Nyquist를 포함할 때도 Fallback합니다. DC 조건화와 Hermitian Spectrum은 유지하고 Cap을 초과하는 FFT Bin은 0으로 둡니다. Cap과 일치하는 Bin은 유지합니다. Forward FFT는 스케일링하지 않고 IFFT는 N으로 나눕니다. 이는 실제 대역 밖 측정값이 아니라 이상적인 대역 제한 **시뮬레이션 가정**입니다. 구성한 전달 함수 $H[k]$로부터

$$h[n]=\mathrm{IFFT}\{H[k]\},\quad y[n]=\Re\{\mathrm{IFFT}(\mathrm{FFT}(x[n])H[k])\}.$$

입력 $x$는 $N/M$ Bit의 유한 NRZ Frame을 반복합니다. Alternating은 0부터 시작하고 PRBS7은 0x7f Register에서 시작한 127 Bit 수열을 Frame 길이에서 절단합니다. CustomBits는 16~N/M개의 0/1 Bit를 반복합니다. 최종 Frame에 High/Low가 각각 8개 이상 있어야 합니다. Frame 길이가 Pattern 주기의 정수배가 아니어도 Frame 자체를 원형 반복합니다. Unit Pulse는 첫 $M$개 샘플이 1, 이후가 0인 신호를 동일 전달 함수에 통과시킵니다. Impulse 에너지 최대 샘플 Index $d$에 대한 $d\Delta t$는 원형 Frame 정렬 지연입니다. v1.4.5는 Cap 이내의 원본 측정 샘플이 9개 이상이며 크기 및 근사 선형 주 위상 증분 조건(증분 절댓값 0.8 pi 이하)을 만족할 때만 별도의 조건부 위상 기울기 지연을 표시하되 절대 전파 지연을 인증하지 않습니다. 미측정 DC 및 저주파 Pole은 확인할 수 없습니다. 식별 가능한 선형 위상 지연이 Frame 길이의 1/4을 초과하면 차단합니다. 표본 사이 위상 랩으로 절대 지연을 식별할 수 없는 경우에는 인증하지 않습니다. 이는 유한 주기 Convolution이며 긴 무작위 패턴이나 측정 Jitter 분포가 아닙니다.

각 위상 $p=0,\ldots,M-1$에서 High Bit의 최소 수신값 $H_{\min}(p)=\min_{b_i=1}y[(iM+d+p)\bmod N]$, Low Bit의 최대 수신값 $L_{\max}(p)=\max_{b_i=0}y[(iM+d+p)\bmod N]$를 계산합니다.

$$\text{Eye Height}=\max_p[H_{\min}(p)-L_{\max}(p)],$$

v1.4.7 소스의 Width는 주기적 RX 파형을 Fourier 보간한 세밀 격자에서 계산합니다. $N\le32768$이면 $K=32$, $N=65536$이면 $K=16$입니다. 고정된 Bit 대응 관계를 유지하는 비순환 3 UI 위상 구간에서 $\tilde y_i(q)$는 Bit $i$의 위상 인덱스 $q$에 대한 보간 RX 값입니다.

$$g(q)=\min\left(\min_{b_i=1}(\tilde y_i(q)-V_{\rm th}),\ \min_{b_i=0}(V_{\rm th}-\tilde y_i(q))\right),\qquad
\text{Eye Width}_{UI}=\min\left(1,\max\left(0,\frac{q_R-q_L}{MK}\right)\right).$$

$q_L,q_R$은 중앙 UI와 겹치는 완전한 양의 Margin 구간 중 가장 긴 구간의 선형 보간 임계값 교차점입니다. 전체 구간이 Open이면 1 UI, 유효한 개구가 없으면 0 UI입니다. 기존 샘플 기반 Height는 변경하지 않습니다.

Eye Width(sec)는 Eye Width(UI)에 UI를 곱한 값입니다. Height는 부호를 유지하며 최대값이 동일한 위상 중 첫 샘플을 선택합니다. Minimum High와 Maximum Low는 해당 위상의 극값이지 전체 Frame 극값이 아닙니다. Threshold와 동일한 값은 Closed입니다. 최대 Height 위상이 Threshold를 만족하지 않지만 다른 위상이 Open이면 별도 경고하며 Height가 0 이하 또는 Width가 0이면 Closed Eye를 표시합니다. 유효 결과도 SIMULATED_ONLY / Warning이며 적합성 PASS가 아닙니다. Overlay는 주기적 Frame 전체에서 최대 64개의 실제 Segment를 선택하며, 존재하는 00/01/10/11 인접 비트 조합과 최대 Height 위상을 결정하는 High/Low 파형 및 가장 긴 동일 비트 구간의 전환 대표 파형을 포함합니다. 수치 계산은 유한 Frame 전체를 사용하며 Overlay는 전체 Eye Envelope가 아닙니다. Width는 시뮬레이션 파형의 결정론적 서브 샘플 추정값이며 BER Contour가 아닙니다. 진단 정보는 실제 적용된 위상 보간과 Brick-wall Cap을 표시하며 절대 물리적 정확도를 보증하지 않습니다.

계산 예시: 4.5 Gbps에서 UI=222.22 ps, Reference=2.25 GHz입니다. $M=32$, $N=8192$이면 샘플 간격 6.944 ps, Sample Rate 144 GHz, 주파수 Bin 간격 17.578125 MHz, Frame은 256 Bit(56.889 ns)입니다. 가상 High 최소 +120 mV, Low 최대 -80 mV이면 해당 위상의 높이 차이는 200 mV입니다. 보간된 임계값 교차점 사이가 0.75 UI이면 Eye Width는 166.67 ps입니다.

Auto Preview는 Mapping에 따른 Mode, 기본 FFT Length 8192 및 32 Samples/UI를 사용합니다. PRBS7, TX -200/+200 mV(400 mVpp Incident Wave), 동일한 실수 Reference 정합, Threshold 0 mV, RX 선형 범위 -1000/+1000 mV를 가정합니다. Cap=min(10 GHz, 측정 최대), Bit Rate=min(4.5 Gbps, Cap/1.5)입니다. Manual은 실제 Low/High 전압, 정합 TX/RX Reference, RX 선형 범위 및 Threshold를 입력해야 합니다. 서로 다른 Reference의 Renormalization은 이 엔진에서 지원하지 않습니다. PHY Profile을 선택하거나 추정하지 않으며 PHY 적합성 시험이 아닙니다. Auto Preview는 실제 계산에 사용된 설정값을 Manual 영역에 반영합니다. 수정하지 않고 Run Manual을 실행하면 동일한 수치 설정을 사용합니다. Limited DC 확인이 필요한 경우 다시 확인을 요청합니다. 수치 입력, Mapping 또는 Source가 바뀌면 기존 결과를 무효화하고 이전 결과의 Export를 차단합니다. Eye overlay 세로축 범위에는 비교 기준인 TX incident 전압 레벨을 포함하며 RX 파형을 추가하는 것은 아닙니다.

CSV에는 Source SHA/Revision, Mapping, 실제 설정, 경고 및 검증 상태, 전체 Frame의 Time_ps, TX_mV, RX_mV, Impulse_Unit, Unit_Pulse와 선택된 Overlay_Index, Phase_UI, Received_mV를 기록합니다. Impulse와 Unit Pulse는 무차원 값입니다. PNG는 현재 View를 화면 크기와 독립적으로 렌더링합니다(폭 1200 pixel, Panel당 높이 420 pixel, 간격 및 Provenance Footer 추가). 원본 수치 데이터는 아닙니다. View 변경은 수치를 재계산하지 않지만 확대/이동 상태를 초기화합니다. 위 그림은 실제 후보 QA 캡처입니다. 분석 창의 하단 Panel은 스크롤로 확인하며 전체 PNG에는 세 Panel과 Provenance Footer가 포함됩니다. 실측이 아닌 시뮬레이션 결과입니다.

구현 근거: [eye.cpp](https://github.com/july-rust/SParamView-Public/blob/d554c618c6923226186c154c168b51d426bcacc4/src/channel_analysis/eye.cpp), [Eye GUI 및 Export](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/gui/analysis/analysis_windows.cpp).

### 24.8 Eye Diagram의 DC Extrapolation과 AC Coupling

DC가 없는 Touchstone 파일에 대한 주파수 기준은 다음과 같습니다.

| 원래 시작 주파수 | 처리 |
|---|---|
| 10 kHz 이하 | 주파수 기준 확인 없이 진행, 다른 품질 검사는 유지 |
| 10 kHz 초과~100 kHz 미만 | 제한된 외삽 경고 및 명시적 확인 필요 |
| 100 kHz 이상 | 실행 차단 |

0 Hz 값이 있다고 항상 신뢰할 수 있는 것은 아닙니다. DC 일관성과 근접 데이터의 품질을 평가하며 희소 DC는 별도 취급합니다. 지원되는 국소 Even-real Fit와 Constant/대체 Fit 비교로 DC를 조건화하고, 관측된 AC-like Pole을 검증한 경우 $H_{\rm RC}(f)=G(jf/f_p)/(1+jf/f_p)$를 첫 측정점에 맞추어 사용할 수 있습니다. 원본 복소 측정 샘플 자체는 유지합니다. DC Conditioning은 Eye 전용이며 Touchstone이나 TDR을 변경하지 않습니다. 비실수 Original DC는 국소 모델이 검증된 경우에만 보정할 수 있고, 서로 충돌하는 실수 DC는 임의로 덮어쓰지 않습니다. 첫 양의 측정 주파수가 100 kHz 이상이라도 희소한 실수 Original DC가 검사 조건을 만족하면 제한된 품질로 유지될 수 있습니다. Missing DC 차단 기준을 Original DC가 있는 모든 파일에 적용하지 않습니다. Local Model Spread는 Constant/Linear/Alternate Even-real 추정과 허수 절편을 비교합니다(안정 기준 0.001). 물리적 오차 한계는 아닙니다. AC Fit은 교대 샘플 추정과 측정 범위, Pole 일관성 및 Residual(절댓값 0.001 이하 및 상대값 2% 이하)을 검사하며 Residual은 Local Model Spread와 구분합니다. 이 모델은 물리적인 AC Coupling Capacitor 토폴로지를 증명하지 않습니다.

이상적 Pole의 Time Constant $\tau=1/(2\pi f_p)$, 시간 $t$의 Step 감소 비율은 $1-e^{-t/\tau}$입니다. $n$ Bit 연속 구간의 경우 $t=n\,UI$입니다. 최장 동일 Bit 구간은 Frame 경계를 포함하며 5 tau 구간은 정수 Bit 수로 올림합니다. 별도 Isolated Long-step 모델은 느린 Pole과 대역 제한 Residual을 분리해 1, 3, 5 tau에서 평가합니다. 두 FFT Grid(N 및 2N, 최대 N에서는 N/2)의 차이가 0.001 V/V 이하여야 GRID_AGREEMENT로 표시하지만 실제 긴 패턴의 Baseline Wander를 보증하지 않습니다. 따라서 짧은 Frame에서 Eye가 열려 있다는 이유만으로 AC Coupled 채널을 합격 처리할 수 없습니다. 1 kHz 시작은 첫 정책 범위에 속하지만 정확도를 보장하는 것은 아닙니다.

구현 근거: [eye.cpp의 DC/Long-run 모델](https://github.com/july-rust/SParamView-Public/blob/d554c618c6923226186c154c168b51d426bcacc4/src/channel_analysis/eye.cpp), [DC 검증](qualification/012_52_Eye_DC_Qualification.md), [AC/Auto 검증](qualification/012_54_AC_Auto_Analysis.md).

### 24.9 SI 실무 판단 체크리스트

- 비교 조건은 원본 Source, Reference, Mapping, 방향, 대역, Fit, TX/RX 조건, Limit를 동일하게 유지합니다. 시간 영역 분석은 특히 복소 위상 및 Reference가 중요합니다.
- Eye가 크고 ILD 잔차 또는 ICN 적분값이 작다는 비교는 동일한 가정에서만 의미가 있습니다. 절대 IL, RL, TDR을 함께 확인합니다. 이러한 일반 지표는 해당 PHY의 Mask, RX Model, 측정 BER 또는 표준 규격 시험을 대체하지 않습니다.
- 가능한 경우 전체 수치 CSV/Excel 및 Source SHA-256, 분석 조건을 보관합니다. PNG는 시각적 기록이며 전체 수치 자료가 아닙니다. Source/Mapping 변경은 관련 결과를 무효화합니다.
- COM은 연구 코드만 보존한 개발 보류 기능이며 운영 메뉴에서 제공하지 않습니다. ILD, ICN, Eye 결과로 COM을 임의 추정하지 않습니다.
- 공식 v1.4.2 [3개 플랫폼 릴리즈 CI](https://github.com/july-rust/SParamView-Public/actions/runs/46093773220) 및 [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46093773213)은 통과했습니다. 모든 실제 모니터/DPI 조합, 물리 PCB, 장시간 패턴, 계측기 등가 정확도에 대한 인증은 아닙니다.

## 부록 A. 이전 버전별 주요 변경 기록

### v1.2.1에서 알아둘 변경사항

| 항목 | 사용 시 달라진 점 |
|---|---|
| 입력 검증 | 잘못된 숫자·범위와 모호한 입력 조건을 안전하게 거부합니다. 오류가 나면 입력과 설정을 확인하십시오. |
| TDR 초기 화면 | 일반적인 0 ns 기반 결과는 약 −0.1~1.5 ns를 먼저 보여줍니다. 전체 계산 구간은 **Fit All**로 확인합니다. |
| TDR 선택 범위 | Uniform FFT 경로에서 선택 시간 범위 밖의 임피던스 특이점이 정상 선택 구간까지 `UNSUITABLE`로 만들던 문제를 수정했습니다. |
| Worst Margin 정렬 | 같은 분석 항목 안에서 Margin이 있는 결과를 먼저 표시하고, Margin이 없는 결과는 별도 그룹으로 정렬합니다. |

v1.2.0의 기능별 소스 분할은 내부 코드 구조 변경입니다. 사용자가 파일을 나누거나 별도로 설정할 필요는 없습니다. 세부 변경 이력은 [v1.1.6](Release_1.1.6.md), [v1.1.7](Release_1.1.7.md), [v1.2.0](Release_1.2.0.md), [v1.2.1](Release_1.2.1.md)을 참고하십시오.

---

### v1.2.4a 사용 흐름 변경

- 안내가 나오면 Channel Mapping 전에 **Signal Type Detection**을 검토합니다. Single-ended를 선택하면 **Suggest from Labels**에서도 이름 기반 P/N 추론이 꺼진 상태를 유지합니다. 명시적 `.DiffChannels`와 Mixed-Mode descriptor는 별도 근거입니다. 필요한 경우 Near/Far를 직접 확인하고 대화상자의 미매핑 포트 수도 확인하십시오.
- 분석 버튼은 현재 선택 채널·필터·Aggressor에 맞춰 계산합니다. 완료된 동일 요청은 재사용합니다. Metric 선택은 기존 결과의 조회만 변경하며 새 분석을 실행하지 않습니다. Direction 버튼은 계산된 방향의 표시를 전환합니다.
- 프로젝트를 열 때 현재 원본 전체 SHA-256을 검증합니다. 원본 변경 시 기존 확정 매핑을 해제하고 현재 원본에서 생성한 후보를 다시 검토합니다. 매핑 오류만으로 유효한 원본을 버리지 않습니다.
- 설정·마커·채널 선택·검색·Aggressor 변경은 저장 상태에 반영됩니다. 프로젝트 전환에서 Save / Discard / Cancel을 선택할 수 있으며 저장 취소·실패 시 현재 프로젝트를 유지합니다.
- Excel Configuration에는 신호 종류·신뢰도·근거·매핑 출처 및 확인 상태, 원본 SHA-256 및 검증 상태, 분석 완료 시각·보고서 생성 시각, 실제 분석 설정 스냅샷을 기록합니다. 분석 후 바꾼 설정을 기존 결과의 계산 조건으로 표시하지 않습니다.
- 첫 번째 이후 Touchstone 옵션 줄은 진단을 남기고 무시합니다. 첫 옵션의 해석을 유지하며 대칭 Lower/Upper mixed-mode 행렬을 지원합니다.
- 당시 화면 검증 자료는 v1.2.1 기준이었으며 v1.2.2부터 적용한 설정 영역 높이는 74 px였습니다. 현재 화면 출처는 별도로 기록합니다.

**2026-10-13 릴리즈 후 검증:** 공식 v1.2.4a 실행 파일은 그대로 유지했습니다. GCC Release와 Clang ASan/UBSan, macOS Cocoa GUI, GitHub CLI 다운로드로 CI를 개선했으며, [공식 main 검증](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009)에서 컴파일러·Qt 시험 환경·다운로드 경고 0건 및 Windows ARM64 수동 매핑 시험 10/10 PASS를 확인했습니다. 이는 사용자 기능의 추가가 아닌 검증 환경 개선입니다.

### v1.2.5 종료 시 임시데이터 자동 정리

- GUI는 실행 인스턴스마다 독립된 캐시 디렉터리를 생성하여 `.sicache`, `.sicache.tmp` 및 Excel 보고서 중간파일을 저장합니다. 정상 종료 시 작업 스레드와 열려 있는 캐시 핸들을 모두 닫은 후 해당 캐시 디렉터리를 삭제합니다.
- 다른 실행 중인 SParamView 인스턴스의 캐시는 잠금 파일로 보호합니다. 프로그램이 비정상 종료된 경우 다음 실행에서 소유권 마커와 활성 잠금을 검증한 세션 폴더만 정리합니다.
- CLI에서 캐시 경로를 따로 지정하지 않은 경우 실행 중에 만든 캐시를 명령 종료 때 삭제합니다. 사용자가 지정한 CLI 캐시 경로는 자동 삭제하지 않습니다.
- 022 미릴리즈 후보의 CLI 포트 인수는 1부터 시작하는 완전한 십진 정수여야 하며, `channel`의 선택적 NearN/FarP/FarN 미연결 값으로만 `0`을 허용합니다. 소수, 뒤에 문자가 붙은 값, 부호·정수 범위 오류 및 불필요한 인수는 오류로 종료하며 기존 CSV를 보존합니다.
- 원본 Touchstone, 저장된 `.siproject`, XLSX/CSV/PNG 출력, 사용자 설정과 매핑 프리셋은 보존합니다. **이전 버전이 생성한 공유 캐시 파일은 오래된 실행 인스턴스 보호를 위해 삭제하지 않습니다.**
- 캐시 삭제 후에는 다음 실행에서 원본을 다시 변환해야 하므로 첫 로딩 시간이 늘어날 수 있습니다.

상세 내용: [임시 캐시 정리 설명](Temporary_Cache_Cleanup.md) 및 [v1.2.5 변경사항](Release_1.2.5.md).

### v1.3.5 Mapping CSV 및 GUI·캐시 초기화 안정성

- Mapping CSV v3(`v3-text-percent`)는 네 텍스트 열에 `text:` 접두어를 붙이고 공백·제어 문자·%를 퍼센트 인코딩합니다. 예: `00123` → `text:00123`, 줄바꿈 → `%0A`, `%` → `%25`. 포트 번호는 정수입니다. CSV를 직접 편집할 때 접두어와 인코딩을 유지하고, 일반 편집은 Channel Mapping 창을 사용하십시오. 구형 v1/v2 CSV는 읽을 수 있지만 **v1.3.4는 새 v3 CSV를 읽을 수 없습니다**. Linux LibreOffice GUI 왕복에서 확인한 범위와 Excel·플랫폼별 미검증 제한은 [검증 범위](Final_Qualification_1.3.5.md)를 참고하십시오.
- GUI 초기화 예외를 안내하고 자동화·헤드리스 실행에서는 비정상 종료 코드로 보고합니다. 캐시 세션 초기화 실패 시 임시 자원을 안전하게 정리합니다.
- 전기적 계산 및 프로젝트 스키마는 변경하지 않았습니다. [v1.3.5 릴리스 노트](Release_1.3.5.md), [2단계 검증](V133_Stage2_CSV_Validation.md), [3단계 검증](V133_Stage3_Startup_Validation.md)을 참고하십시오.

### v1.3.3 Touchstone 포트 파싱 안정성

- PowerSI `.DiffChannels` 포트 인덱스는 0부터 시작하는 부호 없는 10진 정수입니다. 소수, 부호, 오버플로 또는 범위를 벗어난 인덱스는 확정하지 않고 진단 및 수동 매핑 검토 대상으로 처리합니다.
- Mixed-Mode `S<n>`, `D<n>,<n>`, `C<n>,<n>` 번호는 완전한 양의 정수여야 하며 실제 선언된 포트 범위 내에 있어야 합니다.
- 기존 `! Port N = NAME`, `! PortN_COMPONENT_PIN::NET`, Near/Far 및 P/N 접미사 인식은 재귀 정규식 대신 선형 파싱으로 처리합니다. UTF-8 레이블과 정상적인 기존 차동 매핑 규칙은 보존합니다.
- 프로젝트 스키마, 임시 캐시 정책, RL/IL/NEXT/FEXT/TDR 수치 연산, 다중 실행 격리 정책에는 변경을 의도하지 않았습니다. 자세한 내용은 [v1.3.3 릴리스 노트](Release_1.3.3.md)를 참고하십시오.

### v1.3.2 프로젝트 교체 및 Touchstone 파일명 표시

- **Open Project**에서는 새 프로젝트 원본을 찾아 SHA-256 검증과 새 캐시 디렉터리 입력을 완료한 후 기존 작업공간을 교체합니다. 오류·취소·파일 누락 시 기존 프로젝트를 유지하며 미저장 작업에 대한 Save/Discard/Cancel 보호도 유지합니다.
- 프로젝트 교체 성공 시 오래된 분석 결과, 비교 테이블, 그래프 확대/축/이력, 선택 채널과 이전 프로젝트 캐시를 정리합니다. 해당 캐시를 참조하는 작업이 종료되도록 처리한 후 기존 핸들을 해제하며 다른 실행 프로그램 캐시는 삭제하지 않습니다.
- **+ Open Touchstone**으로 파일을 추가하는 동작은 기존처럼 **Revision 추가**입니다. 여러 Touchstone을 비교하는 기능을 유지합니다.
- 타이틀바에는 현재 선택한 Touchstone의 **원본 파일명과 확장자**가 표시되며 Revision 선택을 바꾸면 함께 갱신됩니다. 선택 창의 툴팁에는 **전체 원본 경로**를 표시합니다. 운영체제가 허용하는 타이틀바 폭이 좁으면 육안으로 보이는 부분은 잘릴 수 있습니다.
- `.siproject` 저장 시 오래된 임시 `cache` 절대 경로를 기록하지 않습니다. 이 필드가 남아 있는 기존 schema-1 프로젝트도 계속 불러올 수 있습니다.
- 상세 내용은 [v1.3.2 릴리스 노트](Release_1.3.2.md), [이슈 #15](https://github.com/july-rust/SParamView-Public/issues/15), [임시 캐시 정리 정책](Temporary_Cache_Cleanup.md)을 참고하십시오.

### v1.3.1 다중 실행 캐시 안정화

- SParamView를 두 개 이상 실행하고 **같은 Touchstone 파일을 동시에 열더라도**, 각 실행 인스턴스는 서로 다른 `session-XXXXXX` 디렉터리에 캐시를 작성합니다.
- 정상 종료 시 삭제와 다른 실행 프로그램의 잔여 캐시 검사를 같은 레지스트리 잠금으로 보호합니다. 잠금 또는 열린 파일 때문에 삭제가 불가능할 경우 다른 프로그램의 캐시를 강제로 삭제하지 않고 다음 실행에서 안전하게 재시도합니다.
- **한 창 내부에서** 새로운 Touchstone을 여는 동작은 기존과 같이 Revision을 추가합니다. 서로 다른 프로젝트를 열 때 이전 캐시·그래프를 초기화하는 기능은 v1.3.2에서 추가했습니다.
- 세부 정책은 [캐시 정리 문서](Temporary_Cache_Cleanup.md)와 [v1.3.1 릴리스 노트](Release_1.3.1.md)를 확인하십시오.

### v1.3.0 Touchstone 입력 및 Windows 배포 변경

- **지원 버전:** Touchstone 1.0·1.1(`[Version]` 생략) 및 2.0·2.1(명시적인 `[Version]`과 필수 2.x 키워드) **S-파라미터** 파일을 처리합니다. Y/Z/H/G 네트워크 파라미터를 S-파라미터로 임의 변환하지 않으며 미지원 형식으로 안내합니다. `1.9`는 공식 Touchstone 버전이 아닙니다.
- **수치 데이터 형식:** Hz/kHz/MHz/GHz, RI/MA/DB, Full/Lower/Upper 행렬, 포트 기준 임피던스, 2포트 순서 및 Mixed-Mode 순서 중 구현된 S-파라미터 범위를 지원합니다. P/N 및 Near/Far의 물리적 연결은 원본과 비교해 확인해야 합니다.
- **포트 이름:** `! Port 1 = J1-A1 NET_P` 및 제조사 확장 `! Port1_J1_A1::NET_P` 주석을 읽습니다. `!.DiffChannels`는 공식 Touchstone 키워드가 아닌 제조사 주석으로, `[Mixed-Mode Order]`와 구별합니다. 포트 인덱스·NET·컴포넌트/핀·극성이 불일치하면 자동 확정하지 않고 수동 확인을 요구합니다.
- **캐시:** v1.3.0에서 캐시 메타데이터 형식을 변경하여 이전 버전의 빈 포트 이름이 재사용되지 않도록 했습니다. 종료 시 임시 캐시를 안전하게 정리하는 v1.2.5 정책은 유지합니다.
- **Windows 압축 배포본:** 최상위 EXE는 `SParamView.exe` 하나이며 Qt와 필수 MSVC DLL은 실행파일 옆에 둡니다. CLI는 `tools/si_cli.exe`에 유지합니다. 2장에서 설명한 v1.5.1 릴리즈의 테스트 실행파일(`tests/si_*.exe`)과 `Run_Windows_Verification.cmd`는 GitHub Actions의 내부 검증용 QA ZIP에 포함하며 일반 사용자 ZIP에는 포함하지 않습니다.

규격 출처: [IBIS Touchstone v2.1 공식 문서](https://ibis.org/touchstone_ver2.1/touchstone_ver2_1.pdf). [v1.3.0 CI 검증](https://github.com/july-rust/SParamView-Public/actions/runs/40807027224).


## 25. v1.4.4 / v1.4.5 — 파일 무결성, 포함 경계 및 Fail-Closed 동작

- **원본 검증:** 파일 크기와 수정 시각이 같아도 모든 명시적 Import 및 프로젝트 복원에서 전체 SHA-256을 확인합니다. 이전에 열린 Revision은 기존 데이터 Snapshot입니다. 변경분을 분석하려면 원본을 다시 열고 Mapping을 확인하십시오.
- **Cache v8:** 열기 시 헤더·메타데이터·전체 Payload를 검증하고 사용 직전 Trace Slice를 확인합니다. 기존 버전 또는 손상 캐시는 검증된 원본으로 재생성하며 원본이 없거나 읽을 수 없으면 Import를 차단합니다. 체크섬은 우발적 손상 검출용이며 체크섬을 다시 계산하는 고의적 변조의 인증 수단은 아닙니다. 프로젝트 형식 및 캐시 소유권은 유지합니다.
- **Margin:** RL/NEXT/FEXT는 $M=L-D$, IL은 $M=D-L$입니다. $D=20\log_{10}|S|$, $L$은 Limit입니다. 유한 dB의 반올림 허용 범위는 $8\epsilon\max(1,|D|,|L|)$로 double Machine Epsilon을 이용합니다. 이 범위 안의 Margin만 0으로 정규화합니다. RL -1 dB 및 IL -6 dB가 각각 Limit과 같으면 OK, 0.00000001 dB의 실제 위반은 NG입니다. 화면 표시 자릿수로 반올림한 값을 판정에 사용하지 않습니다. 0 Transfer의 -무한대 dB는 IL에서 NG, RL/Coupling 상한 조건에서는 OK가 될 수 있습니다.
- **실패한 요청:** 새 Quick Analysis 재계산 전에 이전 결과를 제거합니다(동일한 완료 요청은 결과 재사용 가능). 고급 분석의 Invalid/Error/Stale/Cancelled 상태는 이전 결과를 제거하고 정상 Export를 비활성화합니다. 메인 창에서 설정만 바꾼 경우 마지막 완료 분석 조건을 참조하므로 새 분석 결과로 해석하지 마십시오. N/A는 PASS가 아니며 파일 읽기/저장 오류는 작업 실패로 전기적 Limit 판정과 다릅니다. CLI 오류는 0이 아닌 종료 코드를 반환합니다.
- **파일 보호:** CLI `channel`은 별도의 `.csv` 출력이 필요하며 입력/출력 경로가 같으면 오류 종료하고 원본 Touchstone을 보존합니다. 보호 경로 검사는 최종 경로 구성 요소가 Symbolic Link인 경우(끊어진 링크 포함), 일반 파일이 아닌 대상, 정규화된 동일 경로 및 기존 동일 파일(Hard Link 포함)을 차단합니다. Windows는 대소문자를 무시한 경로 비교도 수행합니다. Raw/Mapping CSV는 대상 파일시스템의 전용 Staging을 사용합니다. 프로젝트 및 Preset 저장은 직접 쓰기 Fallback을 사용하지 않는 보호된 QSaveFile을 사용합니다. 검증된 취소, Short Write 및 최종 교체 실패 시 이전 파일과 별도의 `.tmp` 파일을 보존합니다. 모든 동시 파일시스템 변경, 하드웨어 장애 또는 전원 손실까지 보장하는 것은 아닙니다.
- **성능 및 한계:** 전체 원본·Cache 검증에 따른 Import/Reopen 시간이 증가할 수 있습니다. GUI Cache는 독립 잠금으로 보호되는 전용 Session에 속합니다. 확인된 Workspace 전환 또는 정상 종료 시 Worker Handle을 해제한 뒤 소유 Cache를 정리하며 다음 실행으로 정리가 지연될 수 있습니다. 원본, 저장 프로젝트, Preset 및 출력은 임시 Session 외부에 보관하십시오. 명시적으로 지정한 CLI Cache 디렉터리는 사용자 관리 대상으로 명령 종료 시 삭제하지 않습니다. [021 검증 기록](021_Source_Cache_Integrity.md)을 참조하십시오. ADV-01(ICN 희소 적분), EYE-01(Aliasing) 미해결 설명은 과거 v1.4.4 릴리즈의 상태이며 v1.4.5의 범위별 수정 상태를 뜻하지 않습니다. PHY 적합성, 계측 BER, 실제 제품 S36P 계측 상관성 및 모든 장애 검증을 인증하지 않으며 [v1.4.5 릴리즈 노트](Release_1.4.5.md)에 명시된 승인 범위에서 정식 릴리즈 검증을 완료했습니다.

[릴리즈 노트](Release_1.4.5.md) · [캐시 정책](Temporary_Cache_Cleanup.md).

## 26. v1.4.6 — UI 및 실행 안정성 개선

CheckBox는 18 논리 픽셀 크기로 선택, 미선택, 부분 선택, 비활성 상태를 명확히 표시합니다. 대화형 실행은 메인 창 표시 이후 소유권을 확인하며 이전 Cache를 정리하고, 정상 종료는 Cache Worker가 끝난 뒤 자체 Session을 정리합니다. 시작 지연 가능성을 줄이는 수정이며 모든 UI 미표시 사례의 원인을 확정한 것은 아닙니다. [릴리즈 노트](Release_1.4.6.md) 및 [캐시 정책](Temporary_Cache_Cleanup.md)을 참고하십시오.


## 27. v1.4.7 — Eye 수치 정확도 및 진단 개선

v1.4.7은 주기적인 수신 파형을 제한된 Fourier 보간 격자에서 평가하여 Eye Width를 계산합니다. Eye FFT가 32768 포인트 이하일 때 보간 배수는 32x이며, 최대 65536 포인트에서는 16x를 사용하여 기존 임시 FFT 자원 한계를 지킵니다. 비순환 3 UI 위상 구간에서 Bit 대응 관계를 고정하고, 세밀한 격자 사이의 양쪽 임계값 교차점을 선형 보정합니다.

측정 위상이 엄격한 선형 위상 검증을 통과하면 검증된 지연을 제거한 뒤 보간하고 위상을 복원할 수 있습니다. Analysis Cap이 측정 주파수 사이에 있을 때 상단 보간 샘플도 검증합니다. Cap이 이산 Nyquist를 포함하면 위상 인지 경로를 비활성화하며 기존 복소 선형 보간을 Fallback으로 사용합니다. 기존 샘플 격자 기반 Eye Height, DC 조건화 및 Analysis Cap 동작은 변경하지 않았습니다.

진단 화면은 Sub-sample Width 계산 방법과 위상 인지 보간의 실제 사용 여부를 표시하고 FFT/UI, Brick-wall Analysis Cap 및 대역 제한 시뮬레이션 가정을 설명합니다. 결과는 NRZ 시뮬레이션 기반 엔지니어링 참고 자료이며 측정 BER이나 PHY 적합성 인증이 아닙니다. [v1.4.7 릴리즈 노트](Release_1.4.7.md)와 [독립 수치 검증](qualification/031_02_Eye_Accuracy_Qualification.md)을 참고하십시오.


## 28. v1.4.8 — RX 범위 및 Export 무결성

Eye 결과를 승인하기 전에 원본 및 Fourier 보간 RX 파형의 선형 범위를 모두 검증하고, CSV/PNG 계산 메타데이터를 일치시키며, Width/Height 계산식을 변경하지 않고 Eye CSV 직렬화 및 PNG 렌더링·저장을 비동기 처리하여 저장 중 GUI 응답성을 개선합니다. 원본 샘플이 정상이어도 Fourier 보간 파형이 범위를 벗어나면 결과를 무효 처리합니다. 기존 NRZ 시뮬레이션 가정과 자원 한계는 유지합니다.

Eye CSV 직렬화와 PNG 렌더링·인코딩은 내보낼 수 있는 결과를 확보한 후 백그라운드 작업으로 실행합니다. 저장 중 중복 요청을 막고 Cancel로 취소를 요청할 수 있습니다. Workspace/Context 변경 또는 Eye 창 종료 시 진행 중인 저장을 취소합니다. 보호된 원본 경로에는 덮어쓸 수 없으며 원자적 저장으로 불완전한 결과가 기존 출력 파일을 대체하지 않도록 합니다. 전체 완료 시간은 데이터, 렌더링 및 저장장치에 따라 달라집니다.

Eye CSV 및 PNG Export는 Core의 `EyeData` 계산 결과를 메타데이터의 기준으로 사용합니다. 두 형식은 Application Version, Algorithm Name/Version, FFT 길이, 원본 Samples/UI와 샘플 간격, Core가 실제 사용한 Fourier 보간 배수, 보간 Samples/UI, 원본/보간 격자 간격, Width 및 교차점 계산 방법, 위상 인지 보간 적용 여부와 지연, 복소 선형 Fallback, 분석 주파수 상한, 원본/보간 RX 최대·최소값, RX 범위 검증 상태 및 기존 Source/Mapping/Revision/Settings Identity를 동일한 공통 키로 기록합니다. 기존 CSV의 `width_resolution_ui`는 이제 **Fourier 보간 격자 간격**을 나타냅니다. 원본 \(1/M\) 격자 간격은 `original_grid_interval_ui`에 별도로 기록하며 기존 `samples_per_ui` 키도 유지합니다.

v1.5.1의 Application Version은 `1.5.1`, Algorithm Name은 `Phase-preserving deterministic NRZ Eye`, Algorithm Version은 `031_02-sub-sample-phase-aware-v1`입니다. Algorithm Version은 수치 Eye 계산 경로를 식별하며 Application Version과는 별개입니다.

원본 Samples/UI를 \(M\), Core에서 실제 사용한 보간 배수를 \(K\), Bit Rate를 \(R_b\)라고 하면 다음과 같습니다.

\[
\Delta t_{\mathrm{original}}=\frac{1}{R_b M},\qquad
\Delta UI_{\mathrm{original}}=\frac{1}{M},\qquad
\Delta UI_{\mathrm{interpolated}}=\frac{1}{M K},\qquad
\Delta t_{\mathrm{interpolated}}=\frac{1}{R_b M K}.
\]

Core는 FFT 길이 32768 이하에서 \(K=32\), FFT 길이 65536에서 \(K=16\)을 사용합니다. 예를 들어 5 Gb/s, 32 Samples/UI 조건에서 원본 격자는 0.03125 UI이고 원본 샘플 간격은 6.25 ps입니다. FFT 8192 또는 32768에서는 보간 격자가 0.0009765625 UI / 0.1953125 ps이며, FFT 65536에서는 0.001953125 UI / 0.390625 ps입니다.

**보간 격자 간격은 최종 Eye Width의 오차 또는 정확도 한계가 아닙니다.** 인접한 세밀 격자에서 계산된 부호 있는 임계값 여유 사이에 선형 보간을 적용해 각 교차점을 추가 보정하므로, 최종 Width가 격자 간격의 정수배로만 제한되지 않습니다. Export에는 실제 계산 경로를 식별할 수 있는 알고리즘 식별자를 기록합니다.

`actual_interpolation_delay_ps`는 위상 인지 보간이 실제 적용된 경우에만 숫자로 기록합니다. 적용된 지연이 0인 경우 숫자 0이며, 적용되지 않은 경우에는 `NOT_APPLIED`로 구분합니다. 검증된 위상 기울기 추정값이 없으면 `phase_slope_delay_ps`는 `NOT_AVAILABLE`입니다. `complex_linear_fallback_used`는 복소 선형 Fallback 사용 여부를 명시합니다. `rx_linear_range_validation_status=PASS`는 원본 RX 파형과 Fourier 보간 RX 파형이 모두 Core 범위 검증을 통과한 경우에만 기록합니다. 이번 메타데이터 추가는 기존 Project 파일 형식이나 기존 수치 데이터 행을 변경하지 않습니다.

## 29. v1.4.9

macOS에서 여러 파일을 열거나 새 프로젝트를 만들 때 저장 확인창의 응답성을 개선했습니다. ILD PNG 내보내기 작업을 백그라운드로 옮기고 캐시 접근 검사와 보간 연산의 오버플로 방지를 강화했습니다. COM은 보관 처리하여 빌드와 계산에서 제외했습니다.

## 30. 그래프 커서 정보 (v1.4.10)

그래프 위로 마우스를 옮기면 클릭 없이 수치를 확인할 수 있습니다. RL·IL·NEXT·FEXT는 가장 가까운 표시 곡선의 값과 제한선이 있는 구간의 마진을 보여 줍니다. TDR은 시간과 임피던스 또는 반사계수를 표시합니다. 히트맵·ILD·ICN·Eye에서도 각 그래프에 맞는 수치를 확인할 수 있습니다.

RL·IL·NEXT·FEXT와 TDR은 표시점 사이를 선형 보간합니다. ILD와 ICN은 가장 가까운 주파수 샘플을 표시합니다. 커서에서 읽은 마진은 전체 데이터로 계산한 최종 판정과 다를 수 있습니다. 히트맵은 셀의 최악값 또는 최악 마진을 표시합니다. Eye SIM의 위상별 최댓값과 최솟값의 차이는 Eye Height가 아닙니다. 드래그하거나 그래프를 벗어나면 정보창이 사라지며 PNG에는 포함되지 않습니다. [그래프별 상세 설명](037_graph_readout.md)
