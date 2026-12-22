# 040_02 · SParamView 화면 색상과 판독 기준

2026-12-23 KST · [17단계 계획 및 감사 원장](040_Development_Plan.md) · 기준 [main 6c47bd7](https://github.com/july-rust/SParamView-Public/tree/6c47bd70383bb7ea2953e7134aea7f0544d936a2)

설계 결정은 아래 표의 불투명 sRGB 값으로 고정한다. Light는 기존 밝은 외관, Graphite는 중성 회색, Navy는 청색, Forest는 녹색 바탕이다. 어두운 화면에서는 큰 면을 캔버스보다 조금 밝게 나누고 순백색 본문을 피한다. 판정과 계열의 의미는 테마에 따라 바꾸지 않는다.

![네 테마의 IL 곡선, 12색 순서, 선택 및 판정 예시](040_02_Themes.svg)

색상 비교용 모형이다. 곡선과 판정 칸은 서로 독립된 예시이며 측정 데이터나 Qt 캡처가 아니다. 아래 막대는 T01부터 T12 순서다.

## 화면 색상 원본

| 역할 | Light | Graphite | Navy | Forest |
|---|---|---|---|---|
| window | `#F1F5F9` | `#222428` | `#152438` | `#172922` |
| base | `#FFFFFF` | `#292C31` | `#1B3047` | `#20362E` |
| alt | `#EDF2F7` | `#303338` | `#20354C` | `#263B33` |
| hover | `#E0F1F1` | `#343940` | `#253D56` | `#284337` |
| ink | `#20374F` | `#E9EBEE` | `#E4EFFF` | `#E4F3EB` |
| muted | `#526579` | `#B9BEC7` | `#B6CCE1` | `#B7D3C5` |
| edge | `#607286` | `#9099A6` | `#86A6C5` | `#88AD9E` |
| divider | `#C2CEDA` | `#454951` | `#354D67` | `#39554B` |
| accent | `#006C70` | `#B9C7DA` | `#8ACAFF` | `#87DFB5` |
| onAccent | `#FFFFFF` | `#191C21` | `#102236` | `#102A20` |
| ngRow | `#FFF0F1` | `#422B32` | `#422838` | `#402D32` |
| ok | `#006451` | `#81DBB6` | `#74E0CB` | `#85E6BD` |
| ng | `#AC253C` | `#FFADB6` | `#FFB0BD` | `#FFB2B4` |
| warning | `#814500` | `#F6C477` | `#FFC681` | `#FFC681` |
| canvas | `#FFFFFF` | `#1B1D21` | `#101E30` | `#10241D` |
| grid | `#F4F7FA` | `#303339` | `#20344A` | `#233B31` |
| readout | `#142C40` | `#30343B` | `#223B54` | `#274438` |
| missing | `#E9EEF4` | `#424750` | `#374B60` | `#385248` |
| T01 | `#00696C` | `#60D6D2` | `#55DDD7` | `#53DCE3` |
| T02 | `#6844CB` | `#C5B1FF` | `#C2AAFF` | `#C5AFFF` |
| T03 | `#A4410D` | `#FFAB71` | `#FFB775` | `#FFB97D` |
| T04 | `#225DA6` | `#80BAFF` | `#85BFFF` | `#89C1FF` |
| T05 | `#B32C55` | `#FFA3BC` | `#FF99B5` | `#FF9FBA` |
| T06 | `#5C620B` | `#D1D970` | `#DBDF78` | `#E0DF77` |
| T07 | `#096B47` | `#76D79C` | `#78E2A1` | `#87E3A0` |
| T08 | `#8A4097` | `#E2A1ED` | `#E7A8F1` | `#E9A8EF` |
| T09 | `#884326` | `#E2AE91` | `#EAB598` | `#EFB996` |
| T10 | `#44546A` | `#BCC7D6` | `#C0D0E2` | `#C4D5DE` |
| T11 | `#952663` | `#FFA5DC` | `#F89ED1` | `#FCA5D6` |
| T12 | `#30603B` | `#A3CE86` | `#B1DC93` | `#B7DF93` |

## GUI 조합 규칙 · 03–07

- Active와 Inactive의 Window는 window, Base·Button·ToolTipBase·Light는 base, AlternateBase·Midlight는 alt다. WindowText·Text·ButtonText·ToolTipText·Shadow는 ink, PlaceholderText는 muted다. Highlight·Link는 accent, HighlightedText는 onAccent, Mid는 divider, Dark는 edge다. Disabled의 일반 글자와 아이콘은 muted, 바탕은 alt다. 포커스와 호버를 제거하고 체크 상태와 문구는 보존한다.
- 창·설정 구획은 window, 메뉴·팝업·툴팁·상태줄·입력·버튼·현재 탭은 base, 헤더·비선택 탭·교차 행·진행 트랙은 alt다. 브랜드·본문·수치·단위는 ink, 보조 설명은 muted다. divider는 장식 구분선 전용이다. 입력 외곽·화살표·스크롤 손잡이·분할 손잡이·툴팁 경계는 edge, 링크와 진행 막대는 accent다. 진행률 문구는 막대 밖에 둔다.
- 비선택 호버는 hover/ink, 선택·누름·체크·주요 버튼은 accent/onAccent(바탕/전경)다. 메뉴와 팝업, 파일 탐색 아이콘도 전경을 함께 바꾼다. 키보드 포커스는 2 논리 px accent 외곽과 1 px base 간격을 쓴다. 선택 안쪽 표식은 onAccent다. 체크 해제는 base/edge, 부분·전체 선택은 가로획·체크로 구별한다. 비활성은 alt/muted다. Light SVG 예외는 아래와 같다.
- OK는 일반 행에 ok, NG는 ngRow에 ng, 기타는 muted, 경고는 warning이다. NG 행의 다른 열은 ink다. 선택이 최우선이며 모든 열에 onAccent와 판정 문자열을 쓴다. 다음은 NG 행, 호버, 교차 행 순이다. 해제 시 기존 브러시를 복원한다. 언어·확대 창·매핑 대화상자에도 같은 규칙을 쓴다.

## 그래프 조합 규칙 · 08–12

1. canvas 위에 grid, 드래그 채움(accent, 알파 35/255), 데이터와 주석 순으로 그린다. 정적 캐시 위에 채움을 덮으면 아래 검산이 성립하지 않는다. 그 경우 드래그 중에는 채움 없이 accent 파선 테두리만 쓴다. 축·눈금선은 edge, 제목·눈금값·범례 문자는 ink, 보조 단위는 muted다. grid는 보조선이다. 영점은 muted 파선, 제한선은 ng 일점쇄선과 수치 라벨, 분석 불가 문구는 warning이다.
2. RL·IL·NEXT·FEXT·TDR은 기존 논리 키 인덱스 modulo 12에 1을 더해 T 번호를 정한다. 역방향은 같은 색 파선, 정방향은 실선이다. 폭은 기본 1.7, 강조 3.2, 범례 3/4 논리 px를 유지한다. 같은 색이 반복되면 채널명·방향·범례와 단독 강조로 추적한다. 선끼리의 대비나 색각별 구분을 보장하지 않는다.
3. 마커는 전역 채움과 로컬 canvas 속 빈 원으로 구별한다. 선택 마커는 원색 불투명 테두리와 canvas 후광을 쓴다. 십자선은 ink 점선에 canvas 외곽을 둔다. 읽기창은 불투명 readout/ink와 edge 테두리다. Light만 흰 글자와 #7994AA 테두리다. 곡선 위에 작은 문자를 직접 놓지 않는다.
4. 히트맵은 src/plot.cpp 436–447의 정규화와 IL 반전을 유지한다. 일반 HSV는 H=0.48(1−z), S=0.55, V=0.93을 유지한다. 마진 음수는 ng에 사선, 0 이상은 RGB(0.25, 0.60+0.30×clamp(v/10,0,1), 0.60)이다. 결측은 missing에 교차 무늬를 쓴다. 부호·값·단위·결측 표시는 셀 밖의 범례와 읽기창에 둔다. 행 이름은 canvas 위에 둔다. 연속 채움에는 선 대비 기준을 적용하지 않는다.
5. ILD 원본·피팅·편차는 T04·T03·T02, 경고는 ng다. ICN NEXT·FEXT·합계는 T04·T03·ink다. 개별 경로는 기존 경로 순서대로 T01–T12를 순환하고 경로명과 얇은 선으로 합계와 구분한다. 기존 임의 HSV 경로색은 기본 출력에만 남긴다. EN/KO/JA 범례의 파랑·주황·전경색과 대조한다.
6. Eye 중첩은 T04 알파 95/255, 송신·단위 펄스는 T03, 수신·임펄스는 T04다. 임계는 ng 일점쇄선, 상하 기준은 T01 파선, 샘플 위상은 warning 점선이다. 조밀한 중첩 위 기준선은 canvas 후광을 깔고 수치를 별도 표시한다. 캐시와 비동기 완료 시 테마와 출력 대상이 일치해야 한다.

## Light 호환 범위 · 03–13

기본·복구는 Light다. src/theme.cpp의 흰 Base와 선택색 쌍, assets/checkbox의 여섯 SVG와 tests/qt_tests.cpp 301–371의 픽셀 계약을 유지한다. 비활성 SVG의 #8B9AAB 외곽은 장식으로만 취급하고 비활성 설명을 함께 둔다. src/window_results.cpp의 원본 브러시 #00856C·#C6374A·#6D7F94 및 #FFF0F1은 tests/navigation_tests.cpp 161–165에 맞게 유지한다. 화면 delegate에서만 판정 전경을 위 표로 바꾼다. 선택될 때도 저장 데이터를 덮어쓰지 않는다.

화면 Light에는 입력 경계·계열·격자·판정·보조 글자 보정을 적용한다. 13단계 기본 PNG 및 XLSX 삽입 그림은 v1.5.0 원장의 기존 출력 색상과 보간·알파를 유지한다. ‘현재 테마’ PNG는 Light 선택 시에도 **화면** 표를 쓴다. 출력 대상은 별도 인자로 고정하며 다섯 번째 사용자 테마를 만들지 않는다. XLSX 서식·CSV·분석식·판정값은 그대로 둔다.

## 대비 검산

040_01의 프로젝트 목표를 적용한다. sRGB 채널을 선형화해 상대 휘도 L을 구하고 (밝은 L+0.05)/(어두운 L+0.05)를 계산한다. 아래는 각 조합의 최솟값을 소수 둘째 자리까지 버린 결과다. 선택 문구는 4.5 기준이며 Light의 6.21은 본문 목표 7에 미달하므로 선택 해제 상태에서도 원래 수치를 읽을 수 있게 한다.

| 테마 | 본문 ≥7 | 읽기창 ≥7 | 보조·상태 ≥4.5 | 선택 ≥4.5 | 경계 ≥3 | 읽기창 경계 ≥3 | 12색·격자·드래그 ≥4.5 | 12색·바탕만 ≥4.5 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Light | 9.31 | 14.34 | 4.58 | 6.21 | 3.77 | 3.16 | 4.70 | 6.16 |
| Graphite | 7.80 | 10.46 | 4.99 | 9.95 | 3.23 | 4.34 | 4.60 | 8.34 |
| Navy | 8.02 | 9.93 | 5.31 | 9.18 | 3.67 | 4.54 | 4.64 | 8.37 |
| Forest | 7.57 | 9.29 | 5.07 | 9.64 | 3.52 | 4.32 | 4.51 | 8.45 |

반투명 표시는 정보 보조용이다. 아래는 같은 위치에 같은 색을 1·4·8번 합성한 경우의 canvas·grid 중 최소 대비(반올림)다. 비강조는 12색 최솟값이다. 한 번 그린 선은 모두 4.5 미만이다. 비강조는 범례 글자를 흐리지 않고 선택하면 불투명하게 복구한다. Eye는 중첩 밀도 표시와 불투명 기준선·수치 판독을 분리한다. 저밀도 파형의 단독 판독이 필요하면 불투명 T04로 표시한다.

| 테마 | 비강조 85 | Eye 95 |
|---|---|---|
| Light | 1.65 / 3.97 / 5.37 | 1.77 / 4.40 / 5.81 |
| Graphite | 1.96 / 4.61 / 5.93 | 2.12 / 4.95 / 6.06 |
| Navy | 1.92 / 4.62 / 5.97 | 2.20 / 5.17 / 6.33 |
| Forest | 1.91 / 4.59 / 5.90 | 2.17 / 5.04 / 6.18 |

8비트 sRGB 소스 오버 합성 모델이다. 교차하는 이색 곡선, 안티앨리어싱, 실제 글꼴·모니터·DPR은 14–15단계 실측 대상이다. 특히 Forest는 여유가 0.01 수준이므로 선택 영역과 가는 선을 우선 확인한다. 이번 단계는 설계 검증으로 한정한다.

### 재현

다음 블록을 check.py로 저장하고 저장소 루트에서 `python3 check.py docs/plans/040_02_Theme_Design.md`로 실행한다. 표의 열 순서대로 출력한다.

```python
import re, sys, math
from pathlib import Path
rows = re.findall(r'^\| (\w+) \| ((?:`#[0-9A-F]{6}` \| ?){4})$', Path(sys.argv[1]).read_text(encoding='utf8'), re.M)
assert len(rows) == len(dict(rows)) == 30
def lum(c):
    def linear(x):
        x /= 255
        return x / 12.92 if x <= .04045 else ((x+.055)/1.055)**2.4
    return sum(w*linear(x) for w,x in zip((.2126,.7152,.0722),c))
def ratio(a,b):
    x,y = sorted((lum(a),lum(b)))
    return (y+.05)/(x+.05)
def over(a,b,k):
    return bytes((x*k+y*(255-k)+127)//255 for x,y in zip(a,b))
for i,name in enumerate(('Light','Graphite','Navy','Forest')):
    p = {k:bytes.fromhex(re.findall('#([0-9A-F]{6})',v)[i]) for k,v in rows}
    ui = 'window base alt hover ngRow'.split()
    chart = ['canvas','grid']
    for b in chart[:]:
        p[b+'Drag'] = over(p['accent'],p[b],35)
        chart.append(b+'Drag')
    traces = ['T%02d'%j for j in range(1,13)]
    def check(fg,bg,minimum):
        v,f,b = min((ratio(p[f],p[b]),f,b) for f in fg for b in bg)
        assert v >= minimum,(name,f,b,v)
        return '%.2f'%(math.floor(v*100)/100)
    p['tipInk'] = p['base'] if i==0 else p['ink']
    p['tipEdge'] = bytes.fromhex('7994AA') if i==0 else p['edge']
    print(name,check(['ink'],ui+chart,7),check(['tipInk'],['readout'],7),
          check(['muted','ok','ng','warning','accent'],ui+chart,4.5),
          check(['onAccent'],['accent'],4.5),
          check(['edge'],ui+chart,3),check(['tipEdge'],['readout','canvas'],3),
          check(traces,chart,4.5),check(traces,['canvas'],4.5))
    for alpha,series in [(85,traces),(95,['T04'])]:
        vals = []
        for f in series:
            for b in ('canvas','grid'):
                c = p[b]
                for n in range(1,9):
                    c = over(p[f],c,alpha)
                    if n in (1,4,8):
                        vals.append((n,ratio(c,p[b])))
        print(alpha,[round(min(x for j,x in vals if j==n),2) for n in (1,4,8)])
```
