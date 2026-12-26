# SParamView v1.5.1 · 분석 그래프 커서 정보

그래프 안에서 마우스를 움직이면 숫자가 바로 표시됩니다. 드래그하거나 그래프를 벗어나면 정보창이 사라집니다.

| 그래프 | 읽는 방법 |
|---|---|
| RL, IL, NEXT, FEXT | 커서 주파수에서 세로로 가장 가까운 표시 곡선을 선택합니다. 표시 데이터 사이에서는 선형 보간합니다. 제한선이 있으면 해당 범위에서 IL은 값 − 제한값, 나머지는 제한값 − 값으로 마진을 표시합니다. |
| TDR | 표시점 사이를 선형 보간하여 시간과 임피던스 또는 반사계수 ρ를 표시합니다. 임피던스 모드의 ΔZ는 표시값에서 목표 임피던스를 뺀 값입니다. |
| 히트맵 | 해당 행과 셀의 최악값 또는 최악 마진입니다. 셀 안의 한 주파수에서 측정한 값으로 해석하지 마세요. |
| ILD | 가장 가까운 주파수 샘플의 번호(1부터 시작), IL, 적합 곡선, ILD를 표시합니다. |
| ICN | 가장 가까운 주파수 샘플을 선택합니다. 패널에 따라 NEXT와 FEXT 전력 합산값, 가중 전력 스펙트럼 밀도 또는 누적 RMS를 표시합니다. 누적 RMS 패널에는 전체 RMS도 표시합니다. |
| Eye | SIM은 시뮬레이션 결과입니다. 가장 가까운 위상에서 중첩 파형의 최솟값과 최댓값, 판정 임계값을 표시합니다. 최댓값과 최솟값의 차이는 Eye Height가 아닙니다. 시간 파형에서는 TX와 RX 전압, 응답 그래프에서는 임펄스와 단위 펄스의 상대 진폭을 표시합니다. |

표시용 보간 마진은 원본 전체 데이터로 계산한 최종 판정과 다를 수 있습니다. 커서 정보창은 분석 데이터와 PNG 저장 결과에 포함되지 않습니다.

## 마진과 양방향 편차 계산 예시

아래 수치는 설명용입니다. 제한선을 켜면 적용 구간에서 마진이 표시됩니다. 양수는 여유, 0은 경계, 음수는 초과를 뜻합니다.

- IL이 −2.4 dB이고 하한이 −3 dB이면 마진은 (−2.4) − (−3) = **+0.6 dB**입니다.
- RL이 −9 dB이고 상한이 −10 dB이면 마진은 (−10) − (−9) = **−1 dB**입니다.
- 양방향 보기에서 같은 채널의 반대 방향 값도 유효하면 ΔIL 또는 ΔRL은 두 방향 값의 차이의 절댓값입니다. 같은 주파수에서 IL이 N→F 방향 −2.4 dB, F→N 방향 −2.7 dB이면 **ΔIL은 0.3 dB**입니다. 이 값만으로 제한선 충족 여부를 판단할 수 없습니다.

## Live graph readouts

Move the pointer inside a plot. Dragging or leaving the plot hides the readout. PNG exports omit it.

| Plot | How to interpret the readout |
|---|---|
| RL, IL, NEXT, FEXT | At the pointer frequency, the nearest trace vertically is selected. Values are linearly interpolated between displayed points. An enabled limit supplies a margin within its applicable range. Use the full analysis for pass/fail decisions. |
| TDR | Read time and interpolated impedance or reflection coefficient ρ. In impedance mode, ΔZ equals the displayed impedance minus the positive target impedance Z₀. |
| Heatmap | The cell reports the worst value or margin in its bin. It summarizes a range of frequencies. |
| ILD | The nearest frequency sample shows its one-based index, IL, fitted value and ILD in dB. |
| ICN | At the nearest frequency sample, read NEXT and FEXT power sums (dB), weighted densities (mV²/GHz) or cumulative RMS (mV). The RMS panel also shows the combined cumulative RMS. |
| Eye | The simulated overlay shows the minimum, maximum and threshold in mV at the nearest phase. The range does not measure Eye Height. The waveform shows TX and RX in mV. The response plot shows dimensionless impulse and unit-pulse amplitudes. |

Positive margin means headroom, zero is the boundary and negative margin indicates a violation. The following numbers are illustrative.

- IL uses value minus lower limit. At −2.4 dB with a −3 dB limit, the margin is **+0.6 dB**.
- RL, NEXT and FEXT use upper limit minus value. At −9 dB with a −10 dB limit, the RL margin is **−1 dB**.
- In bidirectional mode, ΔIL or ΔRL gives the absolute difference when the matching reverse trace has a valid value at the same frequency. For IL of −2.4 dB N→F and −2.7 dB F→N, **ΔIL is 0.3 dB**. This difference alone cannot establish compliance with a limit.

## 화면 예시 / Worked example

![Sdd11 zoom and full-band verdict](images/03_RL_Analysis_Graph.png)

표시 구간의 곡선은 −10 dB 아래이지만 전체 대역 판정은 NG입니다. **Fit All**로 돌아가 전체 분석 범위와 최악 주파수를 대조하세요. 커서가 가리키는 한 점만으로 전체 대역의 합격 여부를 결정할 수 없습니다.

The visible curve stays below −10 dB. The legend still reports NG because the analysis includes frequencies outside the zoom. Use **Fit All** to locate the worst point before reading a local value.
