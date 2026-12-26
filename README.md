# SParamView

Release for this source: **[v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1)** · [English](README_EN.md) · [한국어](README_KO.md) · [Release notes](docs/Release_1.5.1.md)

SParamView opens Touchstone S-parameters, maps physical ports to logical channels and compares revisions. Inspect RL, IL, NEXT, FEXT and Quick TDR, then use ILD, ICN or simulated NRZ Eye for a closer look.

The interface starts in English. Use **Language** to switch to Korean or Japanese. SParamView remembers your choice.

## Start with the demo

[English user guide](docs/USER_GUIDE_EN.md) · [한국어 사용자 설명서](docs/USER_GUIDE_KO.md) · [Documentation](docs/README.md)

1. **Open Sample** — Load the synthetic demo.
2. **Channel Mapping** — Check Near/Far and P/N before analysis.
3. **QUICK ANALYSIS** — Select the channels and run.

![SParamView v1.5.1 demo with DATA2 selected](docs/images/01_Main_Window.png)

**DATA2 · 7.825 GHz** — The −9.279 dB reflection exceeds the −10 dB ceiling. The result is NG with −0.721 dB margin.

## Downloads

| Platform | [v1.5.1 package](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) |
|---|---|
| Windows x64 | `SParamView_Windows_x64_v1.5.1.zip` |
| Windows ARM64 | `SParamView_Windows_ARM64_v1.5.1.zip` |
| macOS 15+ · Apple Silicon | `SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg` |

Check the file against `SHA256SUMS.txt`. The same release provides the Qt 6.12.1 corresponding source.
The Mac app is ad-hoc signed and has not been notarized by Apple.

## Display and export

Choose Light, Graphite, Navy or Forest in **View → Theme**. Edit a copy of an INI template and import it to try your own palette.
PNG files use a light background unless you enable **Use current theme for PNG** for the current session. Excel images stay light.

## Engineering use

Quick TDR is band-limited and Eye results are simulations. Confirm engineering decisions against source data and measurements.

[MIT license](LICENSE) · [Third-party notices](third_party/NOTICE.txt) · [Copyright](COPYRIGHT.txt) · sparamview@gmail.com
