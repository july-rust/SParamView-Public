# 024_12 — Native Screenshot & Visual Documentation Qualification

**Status: prepared local document patch; remote integration / final CI and limited visual subchecks not complete.** No release receipt.

- PR #142 / issue #143, branch `fix/022-audit-remediation`. Base `4da190133a1c7a14551dbc3054cad0f0d48cfd6e`, tree `69356f87cceedfe3a28faae4178d39cc05969f33`, actual CI checkout `916c70594f3497774c6111d92e44fbe91fecfbd5`. main `7c67adf4dd8e124ae27b109a91ba4338c111be7f` preserved.
- Exact source archive independently extracted and reconstructed using Git: 535 tracked blobs; `git write-tree` reproduces the base tree byte-for-byte.
- All 11 old hashes/dimensions matched original declaration. All 11 replacement candidates were directly opened/visually inspected and fully decoded. 10 changed, RL identical. No PNG was modified.
- Eight captures are from Windows ARM64 native architecture, three from Linux x86_64. Both used Qt offscreen, not a physical desktop recording. No new local runtime execution.
- The previous exact-head workflow logs explicitly checked out the above merge commit. Native QA bundle receipt and all listed runtime module bytes checked. Linux actual job log installed Qt 6.10.2.

[Native job](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/job/145483058355) and [Linux replay job](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/job/145460682374) were SUCCESS. Linux replay log records 91/91 original assertions. The prior 5/5 workflows and 23/23 nonpublication jobs belong to the unchanged base, not this local patch.

| Artifact | SHA-256 | Purpose |
|---|---|---|
| [15906830832](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15906830832) | `eb66afee9d2e63747f2fb4bfbd1e03f3225d819bc8f606f3e133230c863f38a8` | Native QA captures |
| [15904480621](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15904480621) | `8e05910d4c0266ef22e30f9a23a9ad83e655aa6166f9b226f14e59c2f3cd3724` | Linux replay captures |
| [15906677959](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15906677959) | `d9ece7e5a4b68f38b6f7c00668e43ea34886783b277e0bc72a3e99076c6db733` | ARM64 package and executable identities |
| [15903702478](https://github.com/july-rust/SParamView-Public/actions/runs/47453377521/artifacts/15903702478) | `8238bdab099d691769c24c6bca8f85557d3c6b88cd099743d63541719d197794` | Source archive |

## Image review and provenance

| File | New dimensions | SHA-256 | Source member |
|---|---:|---|---|
| 01_Main_Window.png | 1366 × 768 | `c3a4e1d5c419979b2d81ba3d6fab220145e2e84de3c8a3dd7c021bcd71aae2ff` | `workspace/Split.png` |
| 02_Channel_Mapping.png | 768 × 620 | `790f0689379eb11ceed4a2305d0df0ab012abc19b335d81e7a4965ba0922e0db` | `signal-type/mapping.png` |
| 03_RL_Analysis_Graph.png | 2400 × 1400 | `958393b4a3ae3de82d4f36b5ae135c94967b00f14f0990f4f7d69e6909bc07b2` | `workflow/SParamView_graph.png` |
| 04_ILD.png | 1024 × 768 | `3951773cb55c74f112fecb876b4c7d6733db47ba3f74bb2d75f7980c6c58371c` | `analysis-screenshots/04_ILD.png` |
| 05_ICN.png | 1024 × 768 | `4b5ffdac4b1264eba1c537e3aa699b6b086b655b47bf134712c86ae3da0fc02a` | `analysis-screenshots/05_ICN.png` |
| 06_Eye_Multi_View.png | 1024 × 768 | `b9467b4e7766c31829429461a21148f40acd6c3c65a339ad626bb90a2482b190` | `analysis-screenshots/06_Eye_Multi_View.png` |
| 07_Eye_Multi_Plot.png | 1200 × 1476 | `d63ddf75f55c0016636b312ee6314b2fc2856250b53be3f326d38f76a1a79923` | `analysis-screenshots/07_Eye_Multi_Plot.png` |
| 08_IL.png | 2400 × 1400 | `ccb976ee85a1834c593eab068b4f0c37ba1baf37bca48fe34feb55ff706e9f1a` | `replay/outputs/Insertion Loss.png` |
| 09_NEXT.png | 2400 × 1400 | `3d36b58b0340d42ed30a0561c6cff4d08eb5093ddeb241573be7b623318656f5` | `replay/outputs/NEXT.png` |
| 10_FEXT.png | 2400 × 1400 | `d2ddb428d0134fb1952693e75f1dd246ede4304469d5ae0a9611d7187ef88b4e` | `replay/outputs/FEXT.png` |
| 11_TDR.png | 780 × 780 | `0c3edf6dc1bfc09a6cc3863d367ed1773426e75410f94aba0960375ed906f5f9` | `navigation/Navigation.png` |

## Previous image hashes and dimensions

| File | Previous dimensions | Previous SHA-256 | Change |
|---|---:|---|---|
| 01_Main_Window.png | 780 × 780 | `b51f1a43f1d5496998f3b1ff9fddff946aec6d0e261e6e03db5ef9d9b2494a15` | replace |
| 02_Channel_Mapping.png | 768 × 620 | `358e4c7f001ede70d215e4c16cb572d415464b33a756ae6fa56156856a9bab8c` | replace |
| 03_RL_Analysis_Graph.png | 2400 × 1400 | `958393b4a3ae3de82d4f36b5ae135c94967b00f14f0990f4f7d69e6909bc07b2` | identical |
| 04_ILD.png | 1024 × 768 | `46ed8aa5a960cfcdce7dfaad96274faa456ebafdbf4522115c1ef65349a64bd1` | replace |
| 05_ICN.png | 1024 × 768 | `7f43842a3800b63dd0296f3ef9c5260bb1feb7f32a8966099a2c8f51f5d62137` | replace |
| 06_Eye_Multi_View.png | 1024 × 768 | `484446ad41f886959ec5fec10e4f31d38febe1651f54dce3f3fbc10ed9896702` | replace |
| 07_Eye_Multi_Plot.png | 1078 × 849 | `1584f0a35393144aa067e2a16ac66dddacea7117c5b73a2406026ffa87f254be` | replace |
| 08_IL.png | 2400 × 1400 | `6e6eeaaf938fc44e86529d610410281957438e7dce3fbe622bdb95ee55047f94` | replace |
| 09_NEXT.png | 2400 × 1400 | `f10885d3272974d2a4a377da0b246191675fbf8651f54348406a964f004bff18` | replace |
| 10_FEXT.png | 2400 × 1400 | `8164d25e3219f3a303255957e0e33b07a7486081f441a07923d2eb2c36c3787e` | replace |
| 11_TDR.png | 2400 × 1400 | `580b49f7328d7d6c584685da648ee2116d00a7dedcefa984b00353236c8ebba7` | replace |

## Per-image visual observations

| File | Execution identity / fixture | Observations |
|---|---|---|
| 01_Main_Window.png | tests/si_workspace_tests.exe; Packaged demo.siproject / synthetic MIPI | Main menu, header shortcuts, active revision, channel list, selected RL trace, units and result table readable. Horizontally scrollable controls; sample is zoomed, not default. |
| 02_Channel_Mapping.png | tests/si_open_tests.exe; signal-type/regular-pn.s4p | Differential confirmed; Near+/Near-/Far+/Far-, 1-based indices, manual pairing, P/N and Near/Far swap; single-ended blank minus-column guidance readable. Alias cell horizontally scrollable. |
| 03_RL_Analysis_Graph.png | SParamView.exe; Packaged demo.siproject / synthetic MIPI | Sdd11; 0.1–9 GHz, -10 dB upper limit, 4 traces, legend identifies revision and OK/NG. Several worst-point text labels overlap; values remain in legend. Exact byte identity with historical guide file. |
| 04_ILD.png | tests/si_channel_gui_tests.exe; Synthetic ILD fixture ild.s2p | Auto/Manual controls, fit model Root + linear, 0–16 GHz, signed residual, band RMS 0.00940845 dB / peak 0.0269516 dB, no standard PASS; both graphs readable. |
| 05_ICN.png | tests/si_channel_gui_tests.exe; Synthetic ICN s4p fixture | Both paths selected, cumulative RMS view, 0–8 GHz, NEXT 7.526498 mV RMS, FEXT 15.053 mV RMS, total 16.82976 mV RMS; independent RSS assumption visible. All three graphs option exists in code/tests but this image is cumulative view only. |
| 06_Eye_Multi_View.png | tests/si_channel_gui_tests.exe; Synthetic ILD fixture ild.s2p | All three graphs selected; 4.5 Gbps, 2.25 GHz Nyquist, 10 GHz cap; Eye and TX/RX visible, third panel and warnings deliberately scrollable. No PHY Profile selector; simulated-only warning present. Does not prove every overlay segment or count. |
| 07_Eye_Multi_Plot.png | tests/si_channel_gui_tests.exe; Synthetic ILD fixture ild.s2p | Actual saveEyePng output (channel_gui_tests.cpp); all 3 panels, titles, axes and footer visible. Absolute transit delay NOT QUALIFIED; simulated not measured; 1200 x 1476. No cropping/editing. |
| 08_IL.png | build-audit-gui/SParamView; Synthetic asymmetric.s4p analytic export fixture | S12/S21 signed dB, both directions, Lab revision, 1–8 GHz, test lower limit -10 dB. Four paths, coincident -12.04 dB traces expected, OK/NG visible. Not default limit or real measurement. |
| 09_NEXT.png | build-audit-gui/SParamView; Synthetic asymmetric.s4p analytic export fixture | Four victim/aggressor paths, both directions, Lab revision, 1–8 GHz, test upper limit -30 dB, OK/NG visible. Constant traces intentional. Not default. |
| 10_FEXT.png | build-audit-gui/SParamView; Synthetic asymmetric.s4p analytic export fixture | Four paths, both directions, Lab revision, 1–8 GHz, test upper limit -30 dB, OK/NG visible; one worst label near limit line but legend clear. Not default. |
| 11_TDR.png | tests/si_navigation_tests.exe; navigation/input.s4p (4 ports, 8193 points, 32 synthetic revisions) | TDR impedance ohm, 100 ohm differential reference, ns, 0–180 ns analysis band, zoomed plot, Limit Off/N/A and GOOD quality. Cursor at 1.01141 ns / 105.128 ohm, not Peak Marker evidence; not initial viewport. Small plot and intentionally scrollable controls. Dedicated peak-marker and initial-viewport visual checks not established. |

## Runtime identities

| Executable | SHA-256 |
|---|---|
| `SParamView.exe` | `a7ef20e79c9a3203af5cb7d27cde938a13da3d15ae887774b869dfad8ed9ff9f` |
| `tests/si_channel_gui_tests.exe` | `d63b5bccb67717c385a3dbdca6f7dfd23b976b315f0e6fe986d7716ac7449e3f` |
| `tests/si_navigation_tests.exe` | `665e282a1b1056cc9ab9fdbe4f0672f0825245374e01f11f50dc9f85f173df77` |
| `tests/si_open_tests.exe` | `82b97e84144d9854b680a73b8f687534a9d375dabe29cc035541a0f37f73352d` |
| `tests/si_workspace_tests.exe` | `afabc76967334426557469309c82bba31a4db6efcbea93ca954310f417dbb115` |

Linux executable is identified by exact checkout and job/build target; the binary itself was not retained in the replay ZIP, so no executable SHA-256 is claimed. The package receipt records Qt 6.8.5, 35 patches, target ARM64.

## Scoped verdicts

| ID | Status | Evidence / remaining condition |
|---|---|---|
| VIS-DOC-01 | PASS | Original 11/11 dimensions and SHA-256; both guide references checked. |
| VIS-DOC-02 | PASS (artifact provenance) | All 11 actual files from exact checked-out tree; native bundle and replay verified; no fabricated images. |
| VIS-DOC-03 | PASS (illustration) | Main and mapping visible; single-ended guidance present; no complete separate Single-ended workflow certification. |
| VIS-DOC-04 | PASS (illustration) | 4 plots titles/units/limits/directions/legend verified; RL annotation overlap documented. |
| VIS-DOC-05 | PARTIAL | TDR impedance view validated; initial viewport and actual Peak Marker state not directly captured. |
| VIS-DOC-06 | PASS (illustration) | Actual ILD fixture with fit and residual/RMS. |
| VIS-DOC-07 | PARTIAL | Actual two-path ICN cumulative RMS; All three graphs not shown in this capture. |
| VIS-DOC-08 | PASS (illustration) | Eye selected All three; scrollable third panel; complete export below; no numerical overlay-count claim. |
| VIS-DOC-09 | PASS (illustration) | Actual 1200 x 1476 export from saveEyePng; readable three panels/footer. |
| VIS-DOC-10 | LOCAL PATCH PREPARED | 10 PNGs and provenance/captions staged locally; remote not changed. |
| VIS-DOC-11 | LOCAL CHECKS / PARTIAL | 11 actual PNG decoded/inspected; hashes and scope checked; visual qualifications in VIS-DOC-05/07 remain. |
| VIS-DOC-12 | BLOCKED | GitHub text/blob connector lacks local binary-file handoff; no remote commit or final exact-head CI. |

## Closure boundary

No claim of final CI for the local patch. No main merge, version bump, tag, publisher or release. DOC-01/02 overall PARTIAL. Original private 76 physical rows, remaining semantic/native/Excel/legal/package checks and TDR Compare UI discrepancy remain. No waiver. Full 024_12 completion requires the remaining targeted visual evidence and remote atomic document update, followed by actual exact-tree 5 workflows / 23 jobs, publisher skipped.
