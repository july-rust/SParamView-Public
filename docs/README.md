# SParamView documentation / 문서 색인

**v1.5.1 release notes / 릴리즈 노트:** [v1.5.1](Release_1.5.1.md).

**Version documented / 문서 적용 버전:** [v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1). [Latest published release / 최신 공식 릴리즈](https://github.com/july-rust/SParamView-Public/releases/latest). Previous tags and original release assets remain immutable. (Version link active upon publication.)

## Current user documentation / 현재 사용자 문서

- [English User Guide](USER_GUIDE_EN.md) · [한국어 사용자 설명서](USER_GUIDE_KO.md)
- [그래프 커서 정보와 마진 계산 예시](037_graph_readout.md) · [Live graph readouts and margin examples](037_graph_readout.md#live-graph-readouts)
- [English README](../README_EN.md) · [한국어 README](../README_KO.md)
- [v1.5.1 release notes](Release_1.5.1.md) · [v1.5.0 release notes](Release_1.5.0.md) · [v1.4.10 release notes](Release_1.4.10.md) · [v1.4.9 release notes](Release_1.4.9.md) · [v1.4.8 release notes](Release_1.4.8.md) · [v1.4.7 release notes](Release_1.4.7.md) · [v1.4.6 release notes](Release_1.4.6.md) · [v1.4.5 release notes](Release_1.4.5.md) · [v1.4.4 historical notes](Release_1.4.4.md) · [021 qualification](021_Source_Cache_Integrity.md) · [Revision History](Revision_History.md)
- [v1.4.3 final record](Final_Release_1.4.3.md) (historical)
- [Temporary cache policy](Temporary_Cache_Cleanup.md) · [Screenshot provenance](images/README.md)
- [Examples and synthetic fixture provenance](../examples/README.txt)
- [License](../LICENSE) · [Copyright and third-party notices](../COPYRIGHT.txt)

## Qualification and implementation reference / 구현·검증 근거

- [Final v1.4.5 release CI](https://github.com/july-rust/SParamView-Public/actions/runs/48199002037) · [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/48199002053) · [Published evidence](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.5) · [Qualification receipt](qualification/022_Final_Release_Receipt.json).
- [Final v1.4.3 release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46145949787) · [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46145949874) · [Published validation evidence](https://github.com/july-rust/SParamView-Public/releases/tag/v1.4.3) (all release gates passed; tagged commit `36494ea64edd60e4541fc7194ca0ec6e46e3ac7e`).
- [016 pre-release candidate CI](https://github.com/july-rust/SParamView-Public/actions/runs/46120571235) (earlier candidate; not final v1.4.3 evidence)

- [Final v1.4.2 release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46093773220) · [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46093773213)
- [ILD](Channel_Analysis_ILD_012_05.md) · [Generic ICN](Channel_Analysis_ICN_012_06.md)
- [Eye numerical contract](Channel_Analysis_Eye_012_07.md) · [Eye GUI integration](Channel_Analysis_Eye_GUI_012_08.md) · [DC and AC/Auto qualification](qualification/012_54_AC_Auto_Analysis.md)
- [Workspace/file workflow](File_Workflow_Qualification_012_48.md) · [Native platform qualification](Native_Platform_Package_Qualification_012_50.md)

These records establish the scope and evidence of their stated development stages. Current product claims are governed by the current release notes, published validation evidence and actual source. Exhaustive physical LCD/DPI and native interactive performance comparison have not been established.

## Historical archive / 과거 기록

- [v1.4.0 development closeout and historical plan](Development_Plan_012_v1.4.0.md)
- [Channel analysis architecture and historical planning](Channel_Analysis_Development_Plan.md)
- [COM freeze and release scope](Release_Scope_Stabilization_012_43.md) · [COM research](Channel_Analysis_COM_012_09.md)
- [Frozen v1.4.3 candidate-era release text](Release_1.4.3.md) — historical snapshot used for publication; final status is recorded in [Final_Release_1.4.3.md](Final_Release_1.4.3.md).
- [Prior release notes and development timeline](Revision_History.md)

Numbered development plans, prior release notes, COM research, raw qualification logs and historical screenshots are preserved for reproducibility. They do not constitute active work orders, current validation evidence or new release claims. [COM is archived](../archive/com/README.md) and excluded from builds and tests. The program is an engineering-reference tool, not a standards compliance or measured BER instrument.

## Repository maintenance / 저장소 관리

- [CI 자원 효율화 통합 감사](CI_Audit_035_08.md) · [Qt SDK](Qt_SDK_035_02.md) · [Release promotion](Release_Promotion_035_03.md)
- [CI regression checks](CI_Resources_035_04.md) · [LibreOffice](CI_Calc_035_05.md) · [CodeQL](CI_CodeQL_035_06.md) · [C++ extraction](CI_CodeQL_035_07.md)

Keep source, tests, fixtures, licensing and reproducibility evidence. Remove only demonstrably redundant working references or temporary CI outputs after checking their status and dependencies. Do not delete official release tags or assets, rewrite history or remove research evidence merely because it is old. The retired v1.2.1 document refresh tooling was removed via [PR #133](https://github.com/july-rust/SParamView-Public/pull/133).
