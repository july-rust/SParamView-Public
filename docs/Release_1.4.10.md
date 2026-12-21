# SParamView v1.4.10 — Live graph readouts

- [Packages and SHA-256 checksums for this source](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.10)
- [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest)
- [Previous release v1.4.9](Release_1.4.9.md)
- [English user guide](USER_GUIDE_EN.md) · [한국어 사용자 설명서](USER_GUIDE_KO.md)

## Live graph readouts

Move the pointer over a graph to read values without clicking. RL, IL, NEXT and FEXT show the nearest visible trace and its margin where a limit applies. TDR shows time and impedance or reflection coefficient. Heatmap, ILD, ICN and Eye panels show values specific to each plot.

RL, IL, NEXT, FEXT and TDR use linear interpolation between displayed points. ILD and ICN show the nearest frequency sample. See [plot readouts and margin examples](037_graph_readout.md#live-graph-readouts). Positive margin means headroom. A heatmap cell reports its worst value or margin. Eye SIM extrema at the nearest phase do not measure Eye Height. Use the full analysis for pass/fail decisions. Dragging or leaving the plot hides the readout. PNG exports omit it.

## Qualification

The candidate and publication workflows require RSS regression tests, including macOS process termination checks. A zero-byte reading cannot count as a valid sample. Packaging checks cover Windows x64, Windows ARM64 and macOS Apple Silicon, native startup, Qt source, regression evidence and predecessor assets.

## Interpretation and support limits

The simulated NRZ Eye is an engineering reference, not measured BER or PHY compliance. GUI responsiveness measurements are automated event-loop and dispatch proxies, not physical input-to-display measurements. The 200 ms responsiveness target is not an overall calculation or startup time limit. Private measured-channel qualification and exhaustive device/display/storage configurations are not established. macOS packages are ad-hoc signed, not notarized. Check the [cache policy](Temporary_Cache_Cleanup.md) and [revision history](Revision_History.md) for existing behavior.

## 한국어 안내

그래프 위로 마우스를 옮기면 클릭 없이 수치를 확인할 수 있습니다. RL·IL·NEXT·FEXT는 가장 가까운 표시 곡선의 값과 제한선이 있는 구간의 마진을 보여 줍니다. TDR은 시간과 임피던스 또는 반사계수를 표시합니다. 히트맵·ILD·ICN·Eye에서도 각 그래프에 맞는 수치를 확인할 수 있습니다.

표시점 사이에서 선형 보간한 마진과 전체 데이터 판정은 다를 수 있습니다. 히트맵은 셀의 최악값 또는 최악 마진을 표시합니다. Eye SIM의 위상별 최댓값과 최솟값의 차이는 Eye Height가 아닙니다. 드래그하거나 그래프를 벗어나면 정보창이 사라지며 PNG에는 포함되지 않습니다. [그래프별 상세 설명](037_graph_readout.md)
