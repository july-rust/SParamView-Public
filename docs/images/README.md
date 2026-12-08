# User-guide screenshot provenance

## Candidate captures — 024_12 (prepared; final publication gate not yet run)

The current v1.4.5 candidate guide preserves actual capture identities below. The images are not final-package qualification evidence.

Exact PR head `4da190133a1c7a14551dbc3054cad0f0d48cfd6e`, checkout `916c70594f3497774c6111d92e44fbe91fecfbd5`, identical Git tree `69356f87cceedfe3a28faae4178d39cc05969f33`. Candidate binaries still identify themselves as version 1.4.4; these are not published v1.4.5 packages. All inputs are public synthetic QA fixtures, not customer measurements. No pixels altered.

- Windows ARM64 Native CPU, Qt offscreen, patched Qt 6.8.5 (35 patches): [run 47453377479 / job 145483058355](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/job/145483058355), [artifact 15906830832](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15906830832); archive SHA-256 `eb66afee9d2e63747f2fb4bfbd1e03f3225d819bc8f606f3e133230c863f38a8`. Packaged executable/test identities are in the qualification report. This is a native-architecture execution, not a physical desktop capture.
- Linux x86_64, Qt offscreen, Ubuntu Qt 6.10.2 (`6.10.2+dfsg-7` from actual installation log): [run 47453377479 / job 145460682374](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/job/145460682374), [artifact 15904480621](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15904480621); archive SHA-256 `8e05910d4c0266ef22e30f9a23a9ad83e655aa6166f9b226f14e59c2f3cd3724`. IL/NEXT/FEXT exports are the analytic synthetic replay, not default settings.
- ARM64 staged QA bundle [artifact 15906677959](https://github.com/july-rust/SParamView-Public/actions/runs/47453377479/artifacts/15906677959), SHA-256 `d9ece7e5a4b68f38b6f7c00668e43ea34886783b277e0bc72a3e99076c6db733`; its runtime receipt and DLL digests match the exact package.
- 03 matches the historical PNG exactly; retained rather than re-encoded. 06 has deliberately scrollable panels; 07 is the actual `saveEyePng` output, not a cropped window. 05 is Cumulative RMS, not all three ICN graphs. 11 is the zoomed Navigation test with Limit Off and a cursor, not a default viewport/Peak Marker capture.
- Readable worst values and OK/NG remain in the RL legend; some on-curve labels overlap. Linux screenshots use intentional constant or coincident synthetic traces.

| File | Pixel dimensions | SHA-256 |
|---|---:|---|
| `01_Main_Window.png` | 1366 × 768 | `c3a4e1d5c419979b2d81ba3d6fab220145e2e84de3c8a3dd7c021bcd71aae2ff` |
| `02_Channel_Mapping.png` | 768 × 620 | `790f0689379eb11ceed4a2305d0df0ab012abc19b335d81e7a4965ba0922e0db` |
| `03_RL_Analysis_Graph.png` | 2400 × 1400 | `958393b4a3ae3de82d4f36b5ae135c94967b00f14f0990f4f7d69e6909bc07b2` |
| `04_ILD.png` | 1024 × 768 | `3951773cb55c74f112fecb876b4c7d6733db47ba3f74bb2d75f7980c6c58371c` |
| `05_ICN.png` | 1024 × 768 | `4b5ffdac4b1264eba1c537e3aa699b6b086b655b47bf134712c86ae3da0fc02a` |
| `06_Eye_Multi_View.png` | 1024 × 768 | `b9467b4e7766c31829429461a21148f40acd6c3c65a339ad626bb90a2482b190` |
| `07_Eye_Multi_Plot.png` | 1200 × 1476 | `d63ddf75f55c0016636b312ee6314b2fc2856250b53be3f326d38f76a1a79923` |
| `08_IL.png` | 2400 × 1400 | `ccb976ee85a1834c593eab068b4f0c37ba1baf37bca48fe34feb55ff706e9f1a` |
| `09_NEXT.png` | 2400 × 1400 | `3d36b58b0340d42ed30a0561c6cff4d08eb5093ddeb241573be7b623318656f5` |
| `10_FEXT.png` | 2400 × 1400 | `d2ddb428d0134fb1952693e75f1dd246ede4304469d5ae0a9611d7187ef88b4e` |
| `11_TDR.png` | 780 × 780 | `0c3edf6dc1bfc09a6cc3863d367ed1773426e75410f94aba0960375ed906f5f9` |

| File | Artifact | Member |
|---|---:|---|
| 01_Main_Window.png | 15906830832 | `workspace/Split.png` |
| 02_Channel_Mapping.png | 15906830832 | `signal-type/mapping.png` |
| 03_RL_Analysis_Graph.png | 15906830832 | `workflow/SParamView_graph.png` |
| 04_ILD.png | 15906830832 | `analysis-screenshots/04_ILD.png` |
| 05_ICN.png | 15906830832 | `analysis-screenshots/05_ICN.png` |
| 06_Eye_Multi_View.png | 15906830832 | `analysis-screenshots/06_Eye_Multi_View.png` |
| 07_Eye_Multi_Plot.png | 15906830832 | `analysis-screenshots/07_Eye_Multi_Plot.png` |
| 08_IL.png | 15904480621 | `replay/outputs/Insertion Loss.png` |
| 09_NEXT.png | 15904480621 | `replay/outputs/NEXT.png` |
| 10_FEXT.png | 15904480621 | `replay/outputs/FEXT.png` |
| 11_TDR.png | 15906830832 | `navigation/Navigation.png` |

## Historical provenance (superseded illustrations)

Historical declarations below are archived for traceability and are not the current image hash table. The old PNGs remain in Git history.

### Prior documentation state

The historical v1.4.4 guide reuses verified pre-017 v1.4.3 ILD, ICN and Eye window captures (04–06), alongside explicitly historical v1.4.2 screenshots for unchanged views. These images are historical layout references, not exact v1.4.4 capture evidence. No real product measurements are included.

Historical source tag: v1.4.2; exact source commit: `8a7467166d9485c1a3f545c3b744deeff2585d81`.

- 01–03: original native Windows ARM64 packaged-binary validation screenshots from [release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46093773220), artifact ID 15242977815. Main and RL came from workflow selftest; mapping came from open fallback regression.
- 04–06: verified v1.4.3 native Windows ARM64 Qt window captures from CI 46136603711, artifact 15259804829; imported byte-for-byte in commit `f5f2082fd43b6310a3ca026b15bfb10240815a20`.
- 07: historical v1.4.2 Qt analysis widget using the instrumented test harness (only capture hooks added locally, no application or algorithm changes), Linux/Xvfb with Qt from Ubuntu 24.04. [Capture CI](https://github.com/july-rust/SParamView-Public/actions/runs/46100956719).
- 08–11: actual v1.4.2 executable project validation plots using the synthetic example project in the same Linux/Xvfb capture run.
- 07 is the actual combined Eye PNG export; 06 is the visible window. Layout and fonts can vary by OS, DPI and viewport. No physical-platform or hardware measurement claim is made.
- Historical v1.2.1 screenshots remain recoverable in their original tagged source/Git history; they are no longer the current guide illustrations.

| File | Pixel dimensions | SHA-256 |
|---|---:|---|
| 01_Main_Window.png (historical) | 780 × 780 | `b51f1a43f1d5496998f3b1ff9fddff946aec6d0e261e6e03db5ef9d9b2494a15` |
| 02_Channel_Mapping.png (historical) | 768 × 620 | `358e4c7f001ede70d215e4c16cb572d415464b33a756ae6fa56156856a9bab8c` |
| 03_RL_Analysis_Graph.png (historical) | 2400 × 1400 | `958393b4a3ae3de82d4f36b5ae135c94967b00f14f0990f4f7d69e6909bc07b2` |
| 04_ILD.png (historical) | 1024 × 768 | `46ed8aa5a960cfcdce7dfaad96274faa456ebafdbf4522115c1ef65349a64bd1` |
| 05_ICN.png (historical) | 1024 × 768 | `7f43842a3800b63dd0296f3ef9c5260bb1feb7f32a8966099a2c8f51f5d62137` |
| 06_Eye_Multi_View.png (historical) | 1024 × 768 | `484446ad41f886959ec5fec10e4f31d38febe1651f54dce3f3fbc10ed9896702` |
| 07_Eye_Multi_Plot.png (historical) | 1078 × 849 | `1584f0a35393144aa067e2a16ac66dddacea7117c5b73a2406026ffa87f254be` |
| 08_IL.png (historical) | 2400 × 1400 | `6e6eeaaf938fc44e86529d610410281957438e7dce3fbe622bdb95ee55047f94` |
| 09_NEXT.png (historical) | 2400 × 1400 | `f10885d3272974d2a4a377da0b246191675fbf8651f54348406a964f004bff18` |
| 10_FEXT.png (historical) | 2400 × 1400 | `8164d25e3219f3a303255957e0e33b07a7486081f441a07923d2eb2c36c3787e` |
| 11_TDR.png (historical) | 2400 × 1400 | `580b49f7328d7d6c584685da648ee2116d00a7dedcefa984b00353236c8ebba7` |

## v1.4.3 candidate evidence (016)

[Native Windows ARM64 validation artifact](https://github.com/july-rust/SParamView-Public/actions/runs/46134402405/artifacts/15259787666), exact commit `2f254f905326c3a20e110804c55e49f4067864d0`. The verified readable `workspace/language_en_2.png` shows the current Eye Diagram without PHY Profile. Separate `analysis-screenshots/` images are actual offscreen captures but show missing glyphs and are not suitable for the guide. The next capture uses the bundled application font explicitly. This earlier capture attempt is superseded by the corrected captures below.

## Visually inspected v1.4.3 candidate captures

Commit `9ba7146c22d0c3adbfb61acee92d8285b72c821d` passed all nine non-publication jobs ([CI](https://github.com/july-rust/SParamView-Public/actions/runs/46136603711), [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46136603714)). The [native ARM64 evidence archive](https://github.com/july-rust/SParamView-Public/actions/runs/46136603711/artifacts/15259804829) was downloaded and opened: `analysis-screenshots/04_ILD.png`, `05_ICN.png` and `06_Eye_Multi_View.png` are readable 1024 x 768 actual Qt captures with bundled font; the Eye view uses a scrollable third plot and no PHY selector. `07_Eye_Multi_Plot.png` is 264 x 876 with readable glyphs but narrow/truncated titles, not a recommended manual illustration. The archive uses synthetic fixtures, not real S36P board measurements. The three verified current images are checked into the repository byte-for-byte (import commit `f5f2082fd43b6310a3ca026b15bfb10240815a20`); the remaining v1.4.2 images are explicitly historical. The narrow new combined PNG is not used as a guide illustration. At that candidate checkpoint, real S36P validation and release publication were pending. v1.4.3 was subsequently published; see the [final release record](../Final_Release_1.4.3.md). Images 04–06 precede the 017 overlay-selection correction and are layout illustrations, not proof of final trace selection. The [final native ARM64 validation artifact](https://github.com/july-rust/SParamView-Public/actions/runs/46145949787/artifacts/15264417428) is recorded separately; its screenshots have not been visually inspected in this documentation pass. Existing image bytes and SHA-256 records remain unchanged.
