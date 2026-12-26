# SParamView v1.5.1

SParamView is a desktop application for Touchstone-based S-parameter analysis and visualization.

> **Important Notice**
> SParamView calculates and visualizes the provided Touchstone data as a reference tool. Depending on the input data, frequency range, port/channel mapping, interpolation or approximation, and other analysis conditions, displayed graphs and calculated results may differ from the actual system or measurement results. Do not treat the output as 100% accurate or authoritative. Use it as a reference for engineering review, and independently verify important decisions against the original data and trusted measurement or analysis results.

[Documentation](docs/README.md) · [Download v1.5.1](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [Release notes](docs/Release_1.5.1.md)

## Release targets
- Windows x64
- Windows ARM64
- macOS Apple Silicon (arm64)

macOS 15 or later is required on Apple Silicon.

## Main analysis functions
- Return Loss (RL / S11, Sdd11)
- Insertion Loss (IL / S21, Sdd21)
- NEXT
- FEXT
- Quick TDR
- Heatmaps, ILD, ICN and simulated NRZ Eye
- Project load/save (`.siproject`)

Quick TDR is a band-limited estimate affected by frequency span, spacing, extrapolation, windowing, and termination. It should not be interpreted as an instrument-equivalent measurement.

## First run

English is the default. Choose **Language → Korean** or **Language → Japanese** to switch immediately. To return to English, choose **Language → English**.

[Illustrated user guide](docs/USER_GUIDE_EN.md) · [Graph readouts and margins](docs/037_graph_readout.md#live-graph-readouts)

Check the download against SHA256SUMS.txt. On Windows extract the ZIP for your CPU and run SParamView.exe. On Apple Silicon copy the app from the DMG to Applications.

Choose **Open Sample → Channel Mapping → QUICK ANALYSIS**. With your own data verify the connector ends and the polarity of every differential pair first.

![Results sorted by worst margin](docs/images/13_Results.png)

**Read across one row.** DATA2 fails reflection by 0.721 dB but passes insertion loss with 0.126 dB of margin. Check the parameter and frequency before drawing a conclusion about the channel.

## Themes and export

Select Light, Graphite, Navy or Forest in View → Theme. Import an edited INI template. To preview another change, edit the stored copy and reload the current theme.

PNG defaults to a light background. View → Use current theme for PNG follows the display palette until restart. Images in Excel remain light.

## Build and license

The application uses C++20, CMake and shared Qt 6.12.1 libraries. The release includes the corresponding Qt source with patches.

[MIT](LICENSE) · [Qt / LGPL](third_party/NOTICE.txt) · sparamview@gmail.com
