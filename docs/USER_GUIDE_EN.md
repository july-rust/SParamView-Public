# SParamView User Guide

**Applies to:** SParamView **v1.5.1**
**Release notes:** [v1.5.1 packages and checksums](https://github.com/july-rust/SParamView-Public/releases/tag/v1.5.1) · [Latest published release](https://github.com/july-rust/SParamView-Public/releases/latest) · [Release notes](Release_1.5.1.md) (Version link active upon publication.)

v1.5.1 — Choose Light (default), Graphite, Navy or Forest in View → Theme. Open plots update immediately and the app remembers the selection on restart.

For a dark PNG, select a dark theme and enable View → Use current theme for PNG before saving. This option resets on restart. By default PNG files use the light report palette. Excel images always use that palette. Theme changes leave CSV and spreadsheet values unchanged.

**New in v1.4.10** — Move the pointer over a graph to inspect values without clicking. See [plot readouts and margin examples](037_graph_readout.md#live-graph-readouts).

**Supported platforms:** Windows x64 / Windows ARM64 / macOS Apple Silicon (arm64)

For v1.5.1, macOS support targets major versions first generally released within the preceding three years at release time (macOS 15 or later on Apple Silicon as of 2026-12-12). Actual tested OS versions are recorded separately in qualification evidence. Previously published v1.4.7 and earlier binaries are unchanged.
**Documentation updated:** 2026-12-21 (KST). Includes version-labeled screenshots, detailed operating instructions, implemented equations, examples and interpretation limits.

[한국어 사용자 설명서](USER_GUIDE_KO.md) | [English README](../README_EN.md) | [v1.5.1 Release Notes](Release_1.5.1.md) | [Documentation index](README.md)

---

## 1. Introduction

SParamView is a desktop tool for opening, analyzing, and visualizing Touchstone S-parameter data by logical channel. Its primary workflows include:

- Return Loss (RL / S11 / Sdd11)
- Insertion Loss (IL / S21 / Sdd21)
- NEXT (Near-End Crosstalk)
- FEXT (Far-End Crosstalk)
- Quick TDR
- Heatmaps, ILD, ICN, simulated NRZ Eye and live graph readouts
- Single-ended / Differential channel mapping
- User-defined limit evaluation with OK / NG / N/A results
- Revision comparison
- `.siproject` project save/load
- Excel, PNG, CSV, and Mapping CSV export

> **Important Notice**  
> SParamView is an **engineering reference tool** that calculates and visualizes the supplied Touchstone data. Results can differ from the actual system or measurement because of input-data quality, frequency span, port/channel mapping, interpolation or approximation, termination conditions, and other analysis settings. Independently verify important engineering decisions against the original data and trusted measurement or analysis results.

In particular, **Quick TDR is an estimate derived from a finite frequency band** and is not a substitute for an instrument TDR measurement.

### 1.1 Current analysis features

Alongside RL / IL / NEXT / FEXT / Quick TDR and Revision comparison, the Analysis menu offers independent ILD, ICN and Eye Diagram. See chapter 24 for v1.4.3 Auto-to-Manual and Eye Multi View, implemented equations, examples and limitations. Earlier feature changes are retained in the appendix and [revision history](Revision_History.md).

## 2. Installation and First Launch

### 2.1 Choose the correct release package

Download the package that matches your system from GitHub Releases.

| System | Recommended package |
|---|---|
| Windows x64 | `SParamView_Windows_x64_v1.5.1.zip` |
| Windows ARM64 | `SParamView_Windows_ARM64_v1.5.1.zip` |
| macOS Apple Silicon | `SParamView_macOS_AppleSilicon_arm64_v1.5.1.dmg` or `.zip` |

SHA-256 files are also provided with the release. To verify download integrity, run `Get-FileHash <filename> -Algorithm SHA256` in Windows PowerShell or `shasum -a 256 <filename>` in macOS Terminal, then compare the result with the corresponding `.sha256` file.

### 2.2 Windows

Extract the ZIP package and run the root-level `SParamView.exe`; the command-line tool is in `tools/`. Test executables and the verification command are in the separate full QA ZIP for the v1.5.1 release. Windows reputation or security warnings may appear. Confirm that the file came from the official GitHub release, verify the SHA-256 value, and follow your organization’s security policy before running it.

### 2.3 macOS Apple Silicon

The current public macOS package is **ad-hoc signed** and is not Apple-notarized. Gatekeeper may therefore display a warning. Verify that the package came from the official GitHub release and confirm its SHA-256 value. If you trust the package, macOS may allow it through **System Settings > Privacy & Security** according to the system’s security policy.

> Whether to override an operating-system warning is a user or organization security decision.

---

### Screen themes and INI editing

Choose **View → Theme** and select Light, Graphite, Navy or Forest.

1. On Windows x64 and ARM64, open `Themes` beside the executable. On macOS, use Show Package Contents in Finder and open `SParamView.app/Contents/Resources/Themes`. Copy a template to a working folder or use **Export current theme** with a new filename. Leave the app bundle unchanged.
2. Save as UTF-8 (65,536 bytes maximum). Section names and keys are case-sensitive. This example inherits Navy and changes only the plot background and first curve. In a full template, replace the existing values.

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

3. **Import and apply INI** stores a personal copy and applies it immediately. You can move or delete the original. Import it again to pick up external edits.
4. Match the eight characters after the name in **User themes** to the start of the filename under **Open theme folder**. Edit that copy and choose **Reload current theme**. A failed reload preserves the display. Check **User themes → Show theme errors** for details.
5. Restarting restores the last selection. A missing or damaged copy falls back to Light. Confirming **Remove current theme** deletes only the stored copy and switches to Light.

PNG files use report colors by default. Enable **View → Use current theme for PNG** to match screen colors.

## 3. Quick Start

For a first analysis, follow this sequence:

1. Open files with **+ Open Touchstone**.
2. Review Near/Far and P/N assignments and confirm **Channel Mapping**.
3. Select the active Revision and check the channels to analyze; only visible, checked channels are requested. Matching channels in the other loaded revisions are also analyzed.
4. Choose the required metrics and press **QUICK ANALYSIS**.
5. Review Plot and Results for the active Revision and displayed direction. A new analysis request that fails or is cancelled does not retain old results as current; an identical completed request may reuse its results.
6. Adjust Limits or analysis ranges if needed, then rerun analysis.
7. Use **Save Project** or export XLSX / PNG / CSV.

The status guidance at the bottom of the main window follows the same basic sequence: `Open file → Confirm mapping → Select channels → QUICK ANALYSIS`.

---

## 4. Main Window

> **Historical v1.4.5 pre-release validation images (not final-package evidence)** — Main window, mapping, RL, ILD, ICN, Eye and TDR use actual native Windows ARM64 offscreen QA captures; IL/NEXT/FEXT use actual Linux offscreen export replay. The candidate binaries still display version 1.4.4. All fixtures are synthetic; layout can differ with OS, DPI and window size. [Image provenance](images/README.md).

![SParamView candidate main window (displayed version 1.4.4)](images/01_Main_Window.png)

### 4.1 Header shortcuts

The v1.5.1 release retains the following header shortcuts; the image above is a candidate QA capture, and placement can vary with OS, DPI and window size:

- **+ Open Touchstone**: open one or more Touchstone files
- **Open Project**: open an SParamView `.siproject`
- **Save Project**: save the current project
- **Open Sample**: load the included sample project
- **Export XLSX**: export completed analysis results to an Excel workbook

### 4.2 Channel area

- **REVISION / CHANNEL**: select the active revision
- **All groups**: filter by channel group
- **Search Channels...**: search channel names
- **Select All / Clear Selection**: check all visible channels / uncheck every channel, including hidden channels
- **Channel Mapping...**: review or edit physical-port-to-logical-channel mapping
- **Quick Analysis**: select RL / IL / NEXT / FEXT / TDR
- **QUICK ANALYSIS**: run the selected metrics

### 4.3 Analysis and view controls

- **Split / Plot / Results**: change the workspace layout
- **Advanced**: show advanced analysis settings
- **Freq**: analysis frequency range in GHz
- **Near → Far / Far → Near / Both**: choose the displayed direction
- **Worst / Top 3 / Top 5 / Off**: automatic marker count
- **Channels / Settings / Full Screen**: show/hide panels and full-screen mode

### 4.4 Plot and Results

The Plot area displays up to 64 traces of the selected metric for the active Revision and displayed direction; selecting Results rows restricts the plot to matching rows when available. This display cap is not an analysis-job limit. The Results area lists channel-level worst values, locations, margins, directional deltas, status, aggressor, quality information, and units/terminations.

---

## 5. Opening Touchstone Files

Use **+ Open Touchstone** or **File > Open Touchstone...**. The chooser offers `*.s*p`, `*.ts` and All files; successful parsing requires a valid `.sNp` port count or a Touchstone 2.x `[Number of Ports]` declaration. The parser supports implicit 1.x and explicit 2.0/2.1 S-parameter data (RI/MA/DB, Hz/kHz/MHz/GHz); it rejects unsupported parameter options such as Y, Z, H and G. The 2.x required keywords, matrix format, two-port data order, reference impedances and any mixed-mode descriptors must be valid. File selection is not a promise of support for every possible Touchstone file.

Multiple files are parsed and mapped sequentially. In a batch, a file whose mapping is not confirmed is skipped; a single file can remain loaded for later review. A parse failure reports the affected filename and proceeds to the next batch item; cancelling the progress task stops the remaining batch. Duplicate revision names receive a numeric suffix.

After opening a file, **always review Channel Mapping**. Successful file parsing does not guarantee that Near/Far or P/N relationships can be determined unambiguously from port labels.

SParamView reads the original Touchstone data locally and does not modify the source file.

---

## 6. Channel Mapping

The following dialog was generated automatically during a validation case where mapping could not be confirmed from the input alone. In this situation, verify the physical port relationships and confirm them manually or with a Mapping CSV.

![Candidate Channel Mapping dialog](images/02_Channel_Mapping.png)

Channel Mapping is one of the most important steps for analysis accuracy. A mathematically correct calculation can still produce the wrong engineering result if the physical ports are mapped incorrectly.

### 6.1 Basic rules

- Physical port numbering starts at **1**.
- For a single-ended channel, leave `Near−` and `Far−` blank.
- A differential channel uses a Near P/N pair.
- If the Far differential endpoint is used, both Far P and Far N must be specified.
- A channel with the Far endpoint blank can support reflection/TDR-oriented workflows.
- Always verify Near/Far and P/N against the actual physical connections. TX/RX labels may be used as Near/Far naming evidence, not as proof of physical direction.
- Names (case-insensitive) and Mapping IDs must each be unique and nonempty. Ports must be in range, must not be assigned more than once across the mapping, and must have positive finite reference impedances. A differential pair must have compatible equal references; arbitrary renormalization is not performed.

### 6.2 Mapping columns

| Column | Meaning |
|---|---|
| Channel | Logical channel name |
| Near+ / Near− | Near-end P/N ports |
| Far+ / Far− | Far-end P/N ports |
| Group | Group used by automatic NEXT/FEXT aggressor selection |
| Alias | User alias |
| Mapping ID | Identifier used to match logical channels across revisions |

### 6.3 Editing tools

The mapping dialog supports adding/deleting rows, suggestions from port labels, a single-ended half-split suggestion, manual differential pairing, P/N swapping, and Near/Far swapping. Mapping can also be reused with **Channel Mapping > Import Mapping CSV... / Export Mapping CSV...**.

If automatic mapping is uncertain, SParamView does not silently confirm it. User confirmation is required. Changing and saving mapping invalidates existing analysis results for that revision, so the analysis must be rerun.

### 6.4 100 Ω differential vs. two 50 Ω-to-ground loads

These are different termination configurations, not two interchangeable descriptions of a physical load (even when the nominal differential reference is 100 Ω):

- **Differential P–N 100 Ω**: 100 Ω connected between P and N
- **P–GND 50 Ω + N–GND 50 Ω**: P and N are each connected to ground through 50 Ω

SParamView keeps these conditions separate in its TDR termination options.

---

## 7. Running Analysis

### 7.1 Quick Analysis

Select the required items under **Quick Analysis**, then press **QUICK ANALYSIS**. Available metrics are:

- RL
- IL
- NEXT
- FEXT
- TDR

At least one metric and one channel must be selected, and mapping must be confirmed for all loaded revisions.

### 7.2 Individual metric analysis

The **RL / IL / NEXT / FEXT / TDR** buttons in the Settings area show the existing result when it is already valid for the current analysis context. Otherwise, SParamView recalculates that metric.

### 7.3 Direction

The direction control cycles through:

1. **Near → Far**
2. **Far → Near**
3. **Both**

For RL and IL, when both directional results are available, the Results table can show `Max ΔDir [dB]` and `Δ @ GHz`.

---

## 8. RL / IL / NEXT / FEXT Interpretation

### 8.1 Return Loss

Quick RL displays signed S-parameter magnitude in dB, not the conventional positive return-loss value. Forward uses the victim Near reflection (S11/Sdd11); Reverse uses the victim Far reflection (S22/Sdd22). With an enabled `-10 dB` upper limit, values at or below `-10 dB` satisfy the limit at evaluated points. A reflection-only Near mapping can support Forward RL without a Far endpoint.

The automatically generated validation plot below shows an **Sdd11 Return Loss** example using synthetic differential sample data. The red dashed line is the enabled limit, and the plot shows worst points together with OK/NG status.

![Candidate Sdd11 Return Loss validation plot (byte-identical to previous image)](images/03_RL_Analysis_Graph.png)

### 8.2 Insertion Loss

![Candidate signed insertion-loss export (synthetic test limit)](images/08_IL.png)


Quick IL displays signed S-parameter magnitude in dB. Forward uses S21/Sdd21 (Near drive, Far response); Reverse uses S12/Sdd12 (Far drive, Near response). Both endpoints must be mapped. With an enabled `-3 dB` lower limit, values at or above `-3 dB` satisfy the limit at evaluated points.

### 8.3 NEXT

![Candidate NEXT export (synthetic test limit)](images/09_NEXT.png)


NEXT represents coupling from the aggressor to the victim at the same end: Near to Near in Forward, Far to Far in Reverse. Its enabled limit relation is `≤`.

### 8.4 FEXT

![Candidate FEXT export (synthetic test limit)](images/10_FEXT.png)


FEXT represents coupling from the aggressor to the victim at the opposite end: Near to Far in Forward, Far to Near in Reverse. Its enabled limit relation is `≤`.

**AUTO (same group)** evaluates each eligible other channel in the victim's Group as a separate aggressor path, not a summed crosstalk result. **Advanced > Aggressor** restricts this selection to the named channel; the same-Group restriction still applies. Victim and aggressor must be distinct, both Single-ended or both Differential, with the required endpoints mapped for that direction. Unavailable paths are skipped by Quick job selection; if there are no eligible jobs, the request reports an error rather than a passing trace. A missing path is not PASS. The IL/NEXT/FEXT figures above are actual candidate Linux offscreen exports from an analytic synthetic fixture: 1–8 GHz, IL test limit −10 dB and NEXT/FEXT test limit −30 dB, not the application defaults. Constant or coincident traces are intentional. Use the legend for directions and OK/NG.

---

## 9. Limits and OK / NG / N/A

Pass/fail evaluation is meaningful only when the corresponding user-defined limit is enabled.

| Analysis | Evaluation relation |
|---|---|
| RL | value ≤ Limit |
| IL | value ≥ Limit |
| NEXT | value ≤ Limit |
| FEXT | value ≤ Limit |
| TDR | Target Ω ± Tolerance % |

Result states are:

- **OK**: the enabled limit is satisfied
- **NG**: a limit violation is detected
- **N/A**: no valid pass/fail determination is available for that condition

> **N/A is not PASS.** It can appear when a limit is disabled, when a point lies outside a defined frequency-limit range, or when the required evaluation conditions are not available. If the input or computed result does not cover a requested frequency/time interval, a passing evaluated portion does not establish OK for the whole request. An observed violation keeps the verdict NG; incomplete requested coverage without an observed violation produces N/A. Read the Results notes/tooltips.

### 9.1 Frequency-dependent limits

Use **Limit > Edit Frequency Limits...** or **Advanced > Frequency Limit...** to enter `GHz, dB` points, for example:

```text
1, -10
3, -12
6, -15
```

A frequency-dependent limit requires at least two finite points at strictly increasing, nonnegative frequencies. The defined dB limit is linearly interpolated between points, not extrapolated beyond its endpoints. Outside the defined range the limit is unavailable. If any evaluated point violates the enabled limit, the result is NG; otherwise missing limit coverage gives N/A. Clear the text to return to a constant limit. See 24.3 for the response evaluation grid.

Limit settings can be saved and loaded as JSON presets.

---

## 10. Quick TDR

![Candidate Quick TDR zoomed navigation view (Limit Off, cursor marker)](images/11_TDR.png)

The captured navigation test shows a zoomed impedance plot with a 100 Ω differential reference and Limit Off. The cursor marker is not proof of the Peak Marker function or the initial viewport.


### 10.1 Important limitation

Quick TDR transforms finite-band Touchstone information into a time-domain engineering estimate. It is affected by factors including:

- available frequency span and frequency spacing
- availability and treatment of low-frequency/DC information
- interpolation, approximation, and windowing
- channel mapping
- reference impedance
- termination at the opposite end

The transform uses the lowest available source frequency through the selected upper frequency; the ordinary frequency Start control does not truncate the low-frequency TDR input. At least eight strictly increasing, finite frequency samples are required. A lowest frequency above 10% of the highest usable frequency is rejected.

The uniform path extrapolates a real DC value if DC is absent, resamples the complex spectrum, applies a Kaiser window (default beta 6), and integrates the inverse-transform impulse response. If the resampling error exceeds the preview heuristic of 0.05 (absolute complex reflection), the nonuniform path integrates the original frequency intervals with its own DC-stability, convergence and interpolation checks. Missing DC, resampling or approximation can limit the result; failed numerical guards can make it UNSUITABLE. These thresholds are implementation safeguards, not instrument-accuracy or standards-compliance limits.

Do not interpret Quick TDR as equivalent to an instrument TDR measurement. PowerSI/VNA correlation and complete physical validation remain unestablished.

### 10.2 Target and display scale

With `Auto Z₀`, the UI uses separate TDR views for single-ended and differential channels, nominally **50 Ω** for single-ended and **100 Ω** for differential. A positive target impedance can also be entered manually. Auto uses the nominal 50 Ω / 100 Ω **evaluation target**, not a renormalization of the Touchstone data. The impedance conversion uses the trace's source reference impedance (the driven P-port reference for single-ended; twice that reference for differential), independently of the target setting. Changing the target alone does not change the calculated impedance trace.

### 10.3 TDR limit

The default tolerance is ±10%, with the TDR limit checkbox initially off (saved settings may differ). When enabled in impedance mode, evaluation uses **Target ± Tolerance %**: allowed deviation = target × tolerance / 100, in Ω. For example, 100 Ω with ±10% produces an allowed range of 90–110 Ω, inclusive. Each computed sample has margin = allowed deviation − |calculated impedance − target|, in Ω; a negative margin is NG. A detected violation remains NG even if coverage is incomplete. Without a violation, incomplete coverage or invalid data yields N/A rather than OK. With the limit off, the verdict is N/A.

### 10.4 Termination options

Use the TDR **Option** button (shown as a gear in older UI illustrations) to select one or more conditions for overlay:

- **Reference**: matched to the source reference impedance
- **Resistive**: SE 50 Ω / Differential P–N 100 Ω (floating)
- **Grounded**: SE 50 Ω / Differential P–GND 50 Ω + N–GND 50 Ω
- **Open**: SE open / Differential P and N both open
- **Short**: SE–GND short / Differential P–N short (floating)

In Forward analysis the selected termination is applied at the Far end; in Reverse analysis it is applied at the Near end. Other physical ports are matched to their source reference impedances. The two single-ended 50 Ω conditions are electrically equivalent in this model and are calculated once.

Enable **Show Reflection Coefficient ρ** when reflection-coefficient display is more useful, especially for open/short comparisons. Apply the changed settings and rerun TDR or Quick Analysis.

The real, dimensionless time-domain step reflection coefficient ρ(t) is converted to impedance by `Z(t) = Z₀ × (1 + ρ(t)) / (1 − ρ(t))`, where Z₀ is the trace reference impedance in Ω and Z(t) is in Ω. For Z₀ = 50 Ω and ρ = 0.2, Z = 75 Ω. When |1 − ρ| is below 10⁻⁸ or |ρ| exceeds 1.0001, impedance is treated as invalid; nonfinite converted impedance is also invalid. Reflection samples may still be available. Impedance-tolerance limits do not apply to ρ, so its limit verdict is N/A.

### 10.5 Initial viewport versus analysis interval

Typical zero-based TDR results initially use an X-axis of approximately **−0.1 to 1.5 ns**. The margin before zero is display space; it does not create negative-time samples. For results whose first computed time differs from zero by more than 1 fs (0.000001 ns), the initial view starts approximately 0.1 ns before the first computed sample and spans approximately 1.6 ns.

**The initial viewport, Zoom/Pan, and Axis Limits change the display.** To change the interval used for TDR calculation and evaluation, edit Start/Stop under **Advanced > TDR time [ns]** and rerun analysis. Stop set to **Auto** uses the available computed interval. The computed positive-time range is capped at 0.45 / Δf (Δf is the internal transform-grid spacing in Hz; time is in seconds) and may be further restricted by the transform and data validity. An explicit requested interval not covered by the computed samples cannot yield OK without adequate coverage.

- **Fit All**, or **Home** with the Plot focused: display the full interval of the current computed result.
- **Previous View** or **Backspace**: restore the previous viewport.
- Pressing the TDR metric button again or switching between Single-ended / Differential TDR restores the initial view.
- A manual Zoom/Pan viewport is preserved during repaint and detail refresh of the same data view.

Automatic Y scaling can prevent large termination-related impedance values from dominating the initial view. **Values outside the automatic viewport are not deleted from the calculation or evaluation.** Review Fit All and Results together when inspecting the complete computed result.

### 10.6 Quality and selected-interval suitability

`Quality` describes Quick TDR calculation conditions and is separate from the `Result` verdict OK / NG / N/A. **GOOD does not mean OK or guarantee measurement accuracy.**

| Quality | Interpretation |
|---|---|
| GOOD | The calculation path did not classify the result as limited or unsuitable. Input data and mapping still require review. |
| LIMITED | Approximation, termination, or other conditions limit interpretation. Read the Results notes/tooltips. |
| UNSUITABLE | The current input/transform conditions are unsuitable for impedance evaluation. A waveform may be unavailable or contain invalid samples. |

The uniform FFT path checks impedance singularities **inside the time interval selected in Advanced**. A singularity outside that interval alone does not make a valid selected interval unsuitable. A singularity inside the interval can still produce `UNSUITABLE` for Reference termination and the existing `LIMITED` classification for other termination views. Other input, transform, and range checks remain applicable.

For example, a synthetic regression fixture has approximately 50 Ω from 0 to 1 ns and a singularity from 5 to 6 ns. **Setting TDR time to 0–1 ns and rerunning analysis** avoids inheriting that later singularity's unsuitable classification. Merely zooming the plot to 0–1 ns does not change the analysis interval. This is a synthetic test example, not a guarantee of GOOD or OK for every real input.

---

## 11. Plot Controls

| Control | Function |
|---|---|
| Mouse Wheel | X-axis zoom |
| Ctrl + Wheel | Y-axis zoom |
| Drag | Pan |
| Shift + Drag | Box zoom |
| `+` / `−` | Zoom in/out |
| Home | Fit All |
| Backspace | Previous View |
| Axis Limits | Set X/Y ranges directly |
| Fit All | Return to the full data range |

Heatmap and Margin views are available for non-TDR plots; categorical heatmaps retain automatic Y rows. Moving the pointer over the plot shows the current frequency/time and displayed trace value (heatmap cells show the worst value or margin in the bin). Shift + Wheel zooms both numeric axes. Plot keyboard shortcuts require plot focus. Axis Limits supports Auto Y Range. Zoom, pan and axis limits change the viewport, not the analysis interval or verdict. Double-click inside a non-TDR graph adds a manual frequency marker and requests analysis of the displayed metric; inside TDR it zooms X instead. Frequency uses GHz, time ns, and the Y unit follows the displayed metric (dB, Ω or reflection coefficient).

---

## 12. Reading the Results Table

Important columns include:

- **Channel**: logical channel
- **Revision**: source revision
- **Analysis**: RL / IL / NEXT / FEXT / TDR
- **Parameter**: displayed S-parameter such as S11, S21, or Sdd11
- **Worst**: worst value in the analysis range
- **GHz / ns**: location of the worst value
- **Margin**: margin to the active limit
- **Max ΔDir [dB] / Δ @ GHz**: maximum RL/IL directional difference
- **Result**: OK / NG / N/A
- **Aggressor**: NEXT/FEXT aggressor
- **Quality**: calculation/preview quality information
- **Termination / Unit**: TDR termination and Ω/ρ, or dB

The summary area shows overall OK / NG / N/A counts. Rows can be ranked by **Worst Margin / Worst Value / Channel / Result**.

### 12.1 Interpreting Worst Margin ranking

Within each analysis metric, **defined margins sort first, from smallest to largest**. Missing-margin results form a separate group after them and use Worst Value severity ordering. Equal defined margins also use Worst Value severity. If both margin and severity are equivalent, the previous order is retained; this is not a guarantee of alphabetical channel order.

| Example within one metric | Margin | Worst Margin position |
|---|---|---|
| Channel C | −1 dB | 1st |
| Channel A | 0 dB | 2nd |
| Channel B | Missing | 3rd |

A missing margin does not mean ample margin. Check for a disabled limit or unavailable evaluation conditions. **Worst Value** prioritizes larger RL/NEXT/FEXT values, smaller IL values, and larger absolute deviations from Target Ω for TDR.

---

## 13. Comparing Revisions

When multiple Touchstone files are loaded as revisions, matching logical channels can be compared.

- At least two revisions are required.
- Mapping must be confirmed for every revision.
- Select the active Revision as baseline, check the channels, select RL/IL/NEXT/FEXT and use **Compare Revisions** in the Results area. The other revisions become candidates. Matching uses ID first, then case-insensitive name, then alias; ambiguous or non-one-to-one matches are rejected. Unmatched channels/aggressors can produce N/A rows.
- The comparison uses the common frequency band and compatible input and response reference impedances. It uses last completed analysis settings when results exist, otherwise the in-memory settings. Both direction mode uses Near → Far for this table; choose Far → Near explicitly for reverse comparison. NEXT/FEXT comparison enumerates same-group baseline aggressors rather than applying the manual Quick Analysis aggressor filter.
- Raw Δ dB is candidate worst minus baseline worst; positive Improvement favors the candidate (sign reversed for RL/NEXT/FEXT). Min pointwise improvement is a separate value evaluated on the union of frequencies in the common band.
- TDR has no dB-delta comparison table. The Compare action refers users to plots, but the main Plot filters by active Revision; switch revisions to inspect their traces under equivalent conditions. Do not assume simultaneous multi-revision TDR overlays are implemented.

For a meaningful comparison, verify that the same physical signal maps to the same logical channel identity across revisions.

---

## 14. Saving and Restoring Projects

### 14.1 Save

Use the header **Save Project** button or **File > Save Project**. Use **File > Save Project As...** to choose a new file name.

A schema-1 `.siproject` JSON file stores analysis settings, revision names, channel mappings and candidates, confirmation/review state, selected channels, selected UI state, and relative/absolute Touchstone paths and SHA-256 hashes. It does not store the original S-parameter sample matrix, completed result tables/plots, or the temporary binary cache.

> **Important:** A `.siproject` does not fully embed the original Touchstone data. When moving a project to another computer, keep the related Touchstone files with it.

### 14.2 Open

Use the header **Open Project** button or **File > Open Project...**. SParamView first tries the stored relative source path, then the stored absolute path. If the source file still cannot be found, it asks the user to locate the Touchstone file.

Each source is verified and imported into a staged workspace before the active project is replaced. Cancelling source relocation or failing source import does not publish that staged project; an unsaved-change confirmation may still save the previous project if you choose Save. If a stored SHA-256 differs from the current source, or stored ports fail validation, the saved mapping is discarded, detection is run again, and confirmation/review are cleared. Review and reconfirm before analysis. A legacy project without a saved hash is verified against the current source, but equality with the historical source cannot be established.

### 14.3 Project and limit-preset size (v1.4.5)

Both project JSON and limit-preset JSON (Rules > Save Preset... / Load Preset...) have a 16 MiB (16,777,216 bytes) file-size budget for reading and saving. Exactly the budget is permitted by the size check, but valid JSON and the applicable format/schema are still required. Oversized output is rejected before opening the destination; an existing readable file is retained and a new oversized destination is not created. The reader checks size and reads at most the budget plus one byte, rejecting oversized, unreadable or malformed/non-object input before applying settings. A preset stores limits, target impedance, TDR limit and tolerance, not a complete project. Reduce the saved settings/mapping size rather than expecting truncation.

---

## 15. Export

### 15.1 Excel Workbook

Use **Export XLSX** or **File > Export Excel Workbook...**. Available content options are:

- Summary
- Detailed results
- Graphs
- Raw trace data (large)

Raw trace data can significantly increase workbook size. Summary, Detailed results and Graphs are initially checked; Raw trace data is initially unchecked. Export uses the last completed analysis results/settings and the current plot snapshot, not a fresh analysis of newly edited settings. XLSX generation and automated export checks do not by themselves establish compatibility with every Microsoft Excel or LibreOffice version; interactive spreadsheet compatibility is not exhaustively qualified.

### 15.2 Plot PNG

Use **File > Export Plot as PNG...** to render the current plot snapshot to a PNG when suitable plotted results exist. ILD, ICN and Eye Diagram windows provide their own Export CSV and Export PNG actions for completed eligible results; these are separate from the main-window raw trace export.

### 15.3 Raw CSV

Select **exactly one row** in Results, then choose **File > Export Selected Trace as CSV...**. A usable trace and matching completed analysis job are required. The export reloads the trace using the last completed analysis settings, selected direction and termination; it is not the decimated display points.

- Frequency-domain CSV: `Frequency_Hz,Real,Imaginary,LogMagnitude_dB,Phase_deg` (Hz, dimensionless complex components, dB, degrees), cropped to the analysis frequency band.
- TDR CSV: `Time_s,Impedance_ohm,Reflection_rho,Termination` (seconds, ohms, dimensionless reflection coefficient, termination label), from the transformed source trace up to the configured stop frequency.
- The CLI `trace` CSV has a separate three-column header: `Frequency_Hz,Real,Imaginary`.

Raw CSV writes to an exclusively created staging directory on the destination filesystem, not a fixed sibling `.tmp` file. The finished file replaces the destination only after a successful write and final output-path check; cancelled/failed writes retain the previous output in the verified failure cases.

### 15.4 Mapping CSV

Use the Channel Mapping menu to import or export Mapping CSV files for reuse with compatible port structures. New output uses `v3-text-percent`: Channel, Group, Alias and ID text fields have a `text:` prefix and percent escapes for whitespace, control bytes and `%`; port indices are one-based integers (unused endpoints are empty). Preserve the prefix/escapes and verify port mapping after import. Legacy unversioned v1 and v2-text-escaped inputs remain readable; v1.3.4 does not read v3. Mapping CSV uses the same private staging mechanism as raw CSV; a failed write or final replacement does not truncate/remove the old destination in the tested cases.

---

## 16. Advanced Settings

Expand **Advanced** to access:

- **Marker [GHz]**: comma-separated manual frequency markers
- **Performance**: Low / Normal / Maximum
- **Aggressor**: NEXT/FEXT aggressor selection; default is `AUTO (same group)`
- **TDR time [ns]**: TDR time range
- **Peak prominence**: sensitivity-related setting for automatic peak detection
- **Frequency Limit...**: frequency-dependent limit for the current dB metric

Fresh GUI/workspace defaults (before loading a saved project or preset) are RL −10 dB, IL −3 dB, NEXT/FEXT −20 dB, TDR tolerance ±10%, all five limit checks disabled, Auto Z₀, 0–3 ns TDR, all five Quick Analysis metrics checked, Normal performance, Top 3 markers and 0.15 peak prominence. A zero stop-field represents Auto; the 3 ns initial GUI TDR stop is distinct from the core Settings default. Limits are user-configured engineering criteria, not standards limits.

After changing calculation settings, **rerun analysis** for the changes to affect calculated results. Display-only navigation or direction filtering is separate. Export uses the settings from the last completed analysis.

---

## 17. Useful Menus

### File
Open Touchstone/Project files, save projects (including Save Project As), and export XLSX/PNG/CSV. **New** checks unsaved project changes, closes analysis windows, clears the workspace, resets analysis settings and retires its owned cache; cleanup may wait for worker handles. **Exit** closes the application, checking unsaved changes. If busy, it requests cancellation and requires closing again after the task completes.

### Channel Mapping
Edit/confirm mappings and import/export Mapping CSV files.

### View
Provides Split View, Maximize Plot, Maximize Results, Channel List, Analysis Settings, Full Screen, and Reset Layout. `Ctrl+1 / Ctrl+2 / Ctrl+3` switch workspace modes, and `F11` toggles full screen.

### Analysis
ILD, ICN and Eye Diagram open separate analysis windows when the source context is available. COM remains deferred; PHY Profile is not a current feature.

### Language
The menu and its English choice labels remain **Language**, **English**, **Korean**, **Japanese**. The choice changes presentation, is remembered in preferences and does not change serialized values or numeric locale. User guides are provided in English and Korean; Japanese UI support does not imply a Japanese guide.

### Limit
Save/load limit presets and edit frequency-dependent limits.

### Tools
- **Open Sample Project**
- **Verify Source SHA-256**: verify that the current Touchstone source still matches the source hash used for analysis

---

## 18. Troubleshooting

| Symptom | Check |
|---|---|
| Touchstone opens but analysis cannot run | Confirm Channel Mapping |
| Mapping is not automatically confirmed | Port labels may be ambiguous; use manual mapping or Mapping CSV |
| QUICK ANALYSIS does not run | Check at least one visible channel and one analysis metric; confirm mapping for every loaded Revision | 
| No current result after failure or cancellation | Correct the reported input/mapping/settings problem and rerun; do not interpret old results as current |
| Source hash changed or cache cannot be verified | Reopen the source after checking its identity; do not bypass an ownership or integrity error |
| No NEXT/FEXT result | Check for a valid same-group aggressor and valid Near/Far mapping |
| Result is N/A | Check whether the limit is enabled, whether the point is inside the frequency-limit range, and whether evaluation conditions exist |
| Settings changed but results did not | Rerun analysis after changing settings |
| Later TDR times are absent from the initial view | Use **Fit All**; to change the analysis interval, edit **TDR time [ns]** and rerun |
| Apparently normal TDR interval is N/A | Check Quality, Limit, selected interval, and attainable range; zooming alone does not change analysis coverage |
| Missing-margin rows appear later | Expected v1.2.1 Worst Margin ordering; missing margin is separate from an OK verdict |
| TDR differs greatly from expectation | Review frequency span/spacing, mapping, target Z₀, termination, and source-data quality |
| Project cannot find its source file | Relocate the Touchstone file; reconfirm mapping if the file changed |
| CSV export fails | Select exactly one Results row |
| XLSX export fails | Complete an analysis first |
| macOS launch warning appears | Verify official release/SHA-256 and follow macOS Privacy & Security policy |

For a reproducible issue report, record the SParamView version, OS/architecture, Touchstone port count, exact reproduction steps, and any error message.

---

## 19. Sample Data

The repository `examples/` directory contains synthetic demonstration fixtures for UI and regression testing. They are not real product measurement data. Use **Open Sample** or **Tools > Open Sample Project** to explore the basic workflow.

---

## 20. Data and Privacy

SParamView performs analysis locally and treats the original Touchstone source as read-only. Project and export files are written to user-selected local paths.

---

## 21. Support and License

SParamView source is distributed under the MIT License. Third-party components and fonts retain their respective licenses. See `LICENSE`, `COPYRIGHT.txt`, and `third_party/` in the repository for details.

Contact: **sparamview@gmail.com**

---

## 22. Documentation verification sources

Historical v1.2.1 feature changes are supported by the [v1.2.1 release notes](Release_1.2.1.md) and the source links below. For this version, see the [v1.5.1 release notes](Release_1.5.1.md), [temporary-cache policy](Temporary_Cache_Cleanup.md), [revision history](Revision_History.md), and [tagged source](https://github.com/july-rust/SParamView-Public/tree/v1.5.1). Previous v1.2.4a validation is retained in the [historical release notes](Release_1.2.4a.md).

- [Initial TDR axes and automatic scaling](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/plot.cpp)
- [Plot interaction and viewport restoration](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/navigation.cpp)
- [Selected-interval TDR suitability](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/tdr.cpp)
- [Result ranking](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/jobs.cpp)
- [Requested coverage and OK/NG/N/A evaluation](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/src/analysis.cpp)
- [Ranking and TDR interval regression tests](https://github.com/july-rust/SParamView-Public/blob/v1.2.1/tests/v121_regression_tests.cpp)

---

### Document Version

These illustrations are from the exact candidate source identified in the image provenance file, with displayed version 1.4.4 before the release bump. The original v1.4.3 evidence remains a historical reference: [Final qualification](Final_Release_1.4.3.md); [visually inspected v1.4.3 native ARM64 evidence archive](https://github.com/july-rust/SParamView-Public/actions/runs/46136603711/artifacts/15259804829). Actions artifacts are time-limited. The current guide images use synthetic fixtures, not real measurements or final published v1.4.5 package evidence.




## 23. What's new in v1.4.0

- Independent ILD, Generic ICN and simulated NRZ Eye Diagram analysis windows. Select the mapped victim/path; use Auto Analysis/Auto Preview for initial conditions or Run Manual for known conditions. Review assumptions, warnings, and quality status; export CSV/PNG.
- ILD displays measured/fitted insertion loss and deviation. ICN integrates mapped NEXT/FEXT paths with explicit signal/filter and independent-path RSS assumptions. Eye Diagram is a band-limited simulation, not measured BER. Auto settings are engineering assumptions, not inferred PHY settings.
- Eye Diagram checks DC quality. For missing DC, start frequency up to 10 kHz has no frequency-based confirmation, above 10 kHz and below 100 kHz requires confirmation, and at or above 100 kHz is blocked; other quality checks still apply. Conditional AC-like one-pole extrapolation does not establish physical topology or long-pattern accuracy.
- Runtime English/Korean/Japanese language switching; Language menu stays in English. New resets the workspace after unsaved-change confirmation; multiple Touchstone files are processed sequentially with individual mapping. Last directory and main-window state are remembered. Analysis windows adapt to the display; guidance scrolls independently of plots. Table refresh, overlay and rendering are optimized.
- Default limits: RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, TDR ±10%; checks initially off. These are configurable examples, not standards.
- Windows user ZIP excludes optional test executables and verification launcher; separate QA ZIP supports validation.

**Scope:** engineering-reference calculations only. COM is deferred and has no production menu. No IEEE/SNIA/MIPI compliance, measured BER or exhaustive physical-platform/HiDPI certification is claimed.

[Release notes](Final_Release_1.4.3.md) · [ILD](Channel_Analysis_ILD_012_05.md) · [ICN](Channel_Analysis_ICN_012_06.md) · [Eye Diagram](Channel_Analysis_Eye_012_07.md) · [AC/Auto](qualification/012_54_AC_Auto_Analysis.md).


## v1.4.3 — Auto-to-Manual / Eye Diagram

Successful Auto Analysis/Auto Preview fills Manual controls with resolved settings. Unedited frequency and ICN numeric controls retain calculation precision when another field is changed. Review assumptions before applying known conditions. PHY Profile is removed; Eye overlay includes the TX incident voltage levels in the vertical-axis range as a visual reference, not as additional RX traces. Eye overlay selects up to 64 actual two-UI traces across the full periodic frame, including present adjacent-bit classes and the two height-defining traces; the metrics use the entire frame. COM remains deferred.

## v1.4.2 — Eye Diagram Multi View

Eye Diagram now offers **All three graphs** alongside the existing individual views: Eye overlay (2 UI), TX / RX waveform and Impulse / Unit pulse. All panels share one accepted numerical result, use independent axes and interaction, and support PNG export of the selected view. The combined layout adapts to logical width; narrow windows can scroll. The existing simulation-only qualification limits remain unchanged.

## v1.4.1 — Window and workspace behavior

- **v1.4.1:** File > New closes ILD, ICN and Eye Diagram only after confirmation; Cancel or a failed save preserves the workspace. File > Exit uses the normal save/cleanup path. Window geometry is fitted to the active monitor's logical work area, with scrollable custom dialog bodies and fixed confirmation buttons. Qt file dialogs are used consistently across platforms.
High-DPI displays use logical rather than physical pixels; very small work areas can still be limited by platform/widget minimum sizes. The geometry policy does not claim physical certification of every screen and scaling combination.

## 24. Numerical reference and analysis workflow (v1.4.3)

This chapter retains the v1.4.3 numerical reference and documents the scoped v1.4.5 corrections where stated (including ICN integration and Eye validation). It explains implemented C++ behavior, not an IEEE compliance procedure. All worked examples are illustrative calculations, not measured values or results extracted from the screenshots. The screenshots use synthetic QA fixtures; see [capture provenance](images/README.md). Historical tagged code references identify their published versions (including v1.4.4); historical screenshots retain their actual capture versions. Section 25 documents the maintenance changes. SI units are used internally (Hz, s, V, Ω); the GUI converts to GHz, ns/ps, mV and dB where appropriate.

### 24.1 From Touchstone to a physical channel

1. Open a supported SNP or 2.x Touchstone file (see Chapter 5 for parser conditions). Verify frequency range, reference impedance, port labels and orientation. RI, MA and DB data represent the same complex number: $S=x+jy$, $S=M e^{j\theta}$, or $S=10^{D/20}e^{j\theta}$, with phase in radians for the exponential (Touchstone angles are degrees).
2. Confirm the Single-ended or Differential mapping for each Revision. For Differential, check near P/N and far P/N polarity. Do not infer a physical pair merely from a similar net name. Reversed or swapped endpoints change the selected transfer function and may change its phase.
3. Select the victim, aggressor where required, direction, and frequency or time range. Run Quick Analysis or an individual metric. Use the separate Analysis menu for ILD, ICN and Eye Diagram.
4. Inspect Status, Quality, the worst point and the full curve before exporting. Compare Revisions with consistent mapping, direction, termination, reference and limits. A missing result is not a pass.

For compatible equal-reference physical pairs, the differential incident and reflected power waves are defined by the unit vector $u=(1,-1)^T/\sqrt{2}$. The channel transfer is

$$S_{dd}=u_r^T S_{\mathrm{physical}}u_s=\tfrac12(S_{r_p s_p}-S_{r_p s_n}-S_{r_n s_p}+S_{r_n s_n}).$$

Here $r$ is the response endpoint and $s$ the stimulus endpoint; the matrix index order is response, stimulus. For a single-ended endpoint, its vector has weight 1. This is the implemented projection, not arbitrary renormalization of unequal references. Equal 50 Ω physical ports correspond to 100 Ω differential reference; compare like references. The Quick metrics do not evaluate SE-to-differential cross-mode coupling.

Complex interpolation between two measured samples uses $S(f)=(1-a)S_i+aS_{i+1}$, $a=(f-f_i)/(f_{i+1}-f_i)$. It is not interpolation of dB alone. An analysis cap beyond measured coverage does not create new measured data.

Implementation: [trace and direction](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/trace.cpp), [endpoint and load mapping](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp), [Touchstone 2.1 specification](https://ibis.org/touchstone_ver2.1/touchstone_ver2_1.pdf).

### 24.2 Return Loss, Insertion Loss, NEXT and FEXT

All four Quick frequency metrics plot $D(f)=20\log_{10}|H(f)|$ dB, where $H$ is the selected complex S-parameter. Zero magnitude corresponds to negative infinity. Conventional positive return loss or positive insertion loss is $-D$; this program's Quick plots use **signed S-parameter dB**, not the positive loss convention.

| Metric | Forward path (Near to Far) | Reverse path | Better direction in signed dB |
|---|---|---|---|
| RL | Victim Near reflection: S11/Sdd11 | Victim Far reflection: S22/Sdd22 | More negative |
| IL | Victim Far response to Near drive: S21/Sdd21 | S12/Sdd12 | Closer to 0 dB for a passive through path |
| NEXT | Victim Near response to aggressor Near drive | Victim Far response to aggressor Far drive | More negative |
| FEXT | Victim Far response to aggressor Near drive | Victim Near response to aggressor Far drive | More negative |

For example, $|S_{11}|=0.1$ gives -20 dB (positive return loss 20 dB) and reflected power fraction $|S_{11}|^2=1\%$. $|S_{21}|=0.5$ gives approximately -6.02 dB, transmitted power fraction 25% for compatible power-wave reference conditions. A coupling magnitude of 0.01 corresponds to -40 dB and power fraction 0.01%. These are wave ratios, not necessarily delivered voltage or dissipated power in a mismatched circuit.

For **Both** direction, RL/IL directional delta is $\max_f|D_{\rm forward}(f)-D_{\rm reverse}(f)|$ over the common frequency interval, with complex interpolation on the union of frequency bins. A large delta can reveal asymmetry or mapping issues; it is not a standalone compliance criterion. Equal transmission in a reciprocal network is expected for compatible port normalization, but reflection at the two ends need not be equal.

For Quick frequency metrics, verify P/N polarity and physical Near/Far mapping independently. Physical port references must be finite and positive; P and N within each pair must match within the relative tolerance of 1e-10, or mapping is rejected (no arbitrary unequal-pair renormalization). Each differential endpoint uses twice its P-port reference; stimulus and response references may differ. The physical projection in 24.1 uses weights +1/sqrt(2) and -1/sqrt(2), while a Single-ended endpoint uses weight 1. For supported mixed-mode input, the cache projects the physical endpoint vectors into the declared basis; mixed-mode order alone does not establish Near/Far direction. Quick NEXT/FEXT excludes mixed SE/Differential paths. With other ports matched to their source references, these are scattering-wave ratios, not a loaded-circuit voltage transfer.

Implementation: [trace.cpp](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/trace.cpp).

### 24.3 Limit, worst margin and interpretation

Enable the desired limit explicitly. The initial editable examples are RL -10 dB, IL -3 dB, NEXT/FEXT -20 dB, and TDR 10% tolerance; limit checkboxes start disabled. They are not universal interface specifications.

For a signed dB limit $L(f)$ and calculated trace $D(f)$:

$$m(f)=\begin{cases}D(f)-L(f),&\text{IL}\\ L(f)-D(f),&\text{RL, NEXT, FEXT}\end{cases}$$

The displayed worst margin is the minimum evaluated margin. Piecewise-linear frequency limits are interpolated in their given dB values; no limit extrapolation is allowed outside the defined interval. For TDR, $m(t)=Z_{\rm target}p/100-|Z(t)-Z_{\rm target}|$ in Ω, where $p$ is the tolerance percentage.

Example: RL -14 dB with limit -10 dB has +4 dB margin. IL -4 dB with limit -3 dB has -1 dB margin. TDR target 100 Ω and tolerance 10% gives the 90–110 Ω range; a point at 112 Ω has -2 Ω margin. A detected violation is NG even if other samples are unknown; otherwise incomplete coverage, unknown samples or unsuitable results are N/A, not OK. OK only means the enabled engineering limit was evaluated and satisfied.

For Quick frequency metrics, Start = 0 means use the first available source frequency (no measured-DC requirement); automatic/unbounded Stop uses the last available sample. A positive requested Start or finite Stop beyond source coverage is incomplete (subject to the frequency comparison tolerance); no overlap is an error. Crop endpoints inside measured coverage use complex linear interpolation. The verdict grid consists of source samples within the cropped band and its endpoints, plus interior first/last frequency-limit boundaries and genuine piecewise-linear limit kinks when the limit is enabled. Redundant collinear limit points (within the implemented tolerance) do not add response samples. Response interpolation is complex, whereas limit interpolation is in dB. Manual markers between source samples use complex interpolation for display only and do not affect pass/fail. A sampled/interpolated verdict is not a guarantee of continuous-frequency compliance; sparse measured grids can miss narrow notches.

Worst Value is the largest evaluated signed dB for RL/NEXT/FEXT and the smallest for IL. Worst Margin is the minimum available evaluated margin and may occur at a different frequency. A finite dB margin within 8 * double machine epsilon * max(1, |D|, |L|) of zero is normalized to zero for comparison only; displayed rounding does not determine the verdict. Exactly zero magnitude gives negative infinity dB: it satisfies a finite RL/NEXT/FEXT upper limit and violates a finite IL lower limit at that point. It is not missing data. Invalid trace inputs are rejected; a failed per-path computation is N/A with its error note. For an enabled limit, NG takes precedence over unknown samples or incomplete requested coverage; with no violation, missing required coverage or unavailable margins prevent OK. A partial requested band may still show its evaluated margin, which must not be interpreted as a whole-band PASS.

Implementation: [analysis.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/analysis.cpp), [limit interpolation](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp).

### 24.4 Quick TDR: from reflection to impedance

Select TDR, choose the reference or opposite-end load, set the target impedance and the actual analysis interval (not merely the zoomed display), and review Quality before using the impedance trace. Reference termination leaves the source S-parameters' other physical ports matched to their references. Other loads are applied to the mapped opposite end.

For a real reference impedance $Z_0$ and calculated real step reflection $\rho(t)$:

$$Z(t)=Z_0\frac{1+\rho(t)}{1-\rho(t)}.$$

Example: at 100 Ω reference, $\rho=+0.1$ gives 122.22 Ω; $\rho=-0.1$ gives 81.82 Ω. A positive reflected step raises the inferred impedance; a negative step lowers it. A near-open singularity is not a usable finite impedance point.

The default transform uses a uniform positive-frequency grid, Kaiser taper $W(u)=I_0(\beta\sqrt{1-u^2})/I_0(\beta)$, $u=f/f_{\max}$, Hermitian negative-frequency reconstruction, IFFT and a shifted cumulative trapezoidal sum of the impulse. Here $I_0$ is the modified Bessel function and $\beta$ controls tapering. The time sample spacing is $\Delta t=1/(2f_{\max})$, and the transform's periodic interval is $1/\Delta f$. The selected nonnegative analysis range is capped at $0.45/\Delta f$. Sample spacing is not guaranteed spatial or instrument resolution. If DC is absent, the code linearly extrapolates the first two real reflection samples to DC and forces a real DC value. The routine marks extrapolation/resampling limitations and rejects unreasonable DC or a low-frequency gap exceeding 10% of the upper frequency.

If uniform-grid reconstruction error exceeds the documented preview threshold of 0.05 in absolute complex S, the implementation uses a nonuniform step integral over original intervals:

$$\rho(t)=\frac{\Re S(0)}{2}+\int_0^{f_{\max}}\frac{W(f)[\Re S(f)\sin(2\pi ft)+\Im S(f)\cos(2\pi ft)]}{\pi f}\,df.$$

It compares quadrature orders and interpolation sensitivity; failure is reported rather than silently interpreted as a valid result. These are numerical preview heuristics, not calibrated instrument specifications. More bandwidth generally helps resolve short features; missing DC, sparse grids, noise and tapering affect the response. To estimate distance for a known uniform propagation velocity $v_p$, use $d=v_p t/2$ (round-trip delay); this is an engineering conversion, not an automatically measured dielectric constant or distance feature of SParamView.

For a non-reference opposite-end load, the code partitions the physical scattering response into driven and loaded subblocks. With incident load wave $a_L=\Gamma_L b_L$ it solves $(I-\Gamma_L S_{LL})a_L=\Gamma_L S_{LN}a_N$ and evaluates $b_N=S_{NN}a_N+S_{NL}a_L$. In the nonsingular case the effective reflection is

$$S_{\rm eff}=S_{NN}+S_{NL}(I-\Gamma_L S_{LL})^{-1}\Gamma_L S_{LN}.$$

For a single resistive port $\Gamma_L=(R-Z_0)/(R+Z_0)$. Open and short give +1 and -1 respectively. A floating differential P–N 100 Ω load and two 50 Ω-to-ground loads have different common-mode boundaries; the code solves the physical load feedback rather than substituting identical scalar terminations. Nonunique or inconsistent solutions fail closed.

Implementation: [tdr.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/tdr.cpp), [termination.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/termination.cpp).

### 24.5 ILD — Insertion Loss Deviation

Open **Analysis → ILD**, select the source revision, confirmed mapped Victim (one transmission channel) and Direction (Forward or Reverse). The worker verifies source SHA-256 and mapping before extracting the complex transmission trace $H(f)$: S21/S12 for single-ended or Sdd21/Sdd12 for differential (logical channel labels, not fixed physical port numbers). No aggressor is needed. The engine uses the extracted S-parameter magnitude, not separately impedance-renormalized voltage gain.

![Candidate ILD analysis](images/04_ILD.png)

**Loss and model.** Unlike signed Quick IL, ILD uses the loss convention $A(f)=-20\log_{10}|H(f)|$ in dB. Magnitude 0.5 gives +6.0206 dB and magnitude 2 gives -6.0206 dB (gain is not clipped). Set $x=f/F$, where $F>0$ is the last included measured frequency in Hz; $x$ is dimensionless and the coefficients are in dB. Fit model choices are Linear, Root + linear, and Root + linear + quadratic:

$$\widehat A=a_0+a_1x,\qquad \widehat A=a_0+a_1\sqrt{x}+a_2x,\qquad \widehat A=a_0+a_1\sqrt{x}+a_2x+a_3x^2.$$

The root-linear model is the default. These flexible smooth curves are engineering fitting bases; the coefficients are not direct dielectric or copper material measurements. The fit minimizes $\sum_i w_i[A_i-\widehat A_i]^2$ with normalized trapezoidal cell weights $w_i=(\Delta f_{\rm left}+\Delta f_{\rm right})/(2B)$, where $B=f_{\rm last}-f_{\rm first}$ is the actual measured span in Hz, and missing endpoint intervals are zero. Weights sum to one and account for nonuniform spacing. A twice-reorthogonalized modified Gram–Schmidt QR solve avoids direct inversion of normal equations. Only measured bins inside the inclusive requested range are used; no interpolated boundary bins, uniform resampling or extrapolation.

**Peak and RMS.** Residual $e_i=A_i-\widehat A_i$ is signed in dB; peak absolute deviation is $\max_i|e_i|$, not peak-to-peak or maximum positive residual. The first bin attaining the absolute maximum supplies its frequency; all exactly zero residuals select the first bin. The reported RMS uses the exact integral of the squared piecewise-linear residual:

$$e_{\rm RMS}=\sqrt{\frac1B\sum_i\frac{f_{i+1}-f_i}{3}(e_i^2+e_ie_{i+1}+e_{i+1}^2)}.$$

Example: +0.5 dB residual means the loss is 0.5 dB higher than the fit; -0.5 dB means it is lower. A residual changing linearly from -1 to +1 dB over one interval has interval RMS $1/\sqrt3\approx0.577$ dB, not 1 dB. RMS is a band integral, not sample RMS or the square root of trapezoidal integration of squared endpoint values.

**Auto and Manual.** Auto Analysis selects Root + linear and the measured start/stop. If the observed-model heuristic detects an AC-like pole, the requested start becomes the greater of the measured start and ten times the pole frequency; excluded frequencies are not evaluated. This does not guarantee circuit identification. A successful Auto Analysis seeds Manual with the resolved requested start/stop (not necessarily the first/last included bins) and model. Run Manual uses these or edited settings. Frequency controls are in GHz; initial Manual values are 0 and 30 GHz. Input changes invalidate the result; rerun before export.

**Read results.** Upper plot: raw loss (blue) and fitted loss (orange); lower plot: signed ILD, zero reference and dotted peak indicator. X is GHz, Y is dB. Summary shows band RMS, peak absolute deviation and its frequency, sample count and actual measured band. Detail Y range changes only the view. CSV records requested/actual ranges, normalization, coefficients, weighting, RMS definition, peak frequency, source identity and per-bin values (frequency column GHz, range metadata Hz); PNG exports the plot. Compare the same model and actual band. Smaller residuals suggest smoother loss relative to the trend, not necessarily lower absolute IL.

**Validity and limits.** Frequencies must be finite, nonnegative and strictly increasing, complex data finite, and reference impedances finite and positive. More bins than coefficients are required (at least 3, 4 or 5, up to 1,048,576). Invalid range/weights, zero magnitude within the fit, rank-deficient or ill-conditioned fit and nonfinite coefficients/residuals/RMS are rejected. DC is not required. Failed or invalidated analysis does not retain an exportable prior result. Generic ILD is not IEEE weighted FOM_ILD or IEEE/MIPI compliance; VALID is calculation status, not standard PASS/FAIL. The illustration is an actual candidate QA capture using a synthetic ILD fixture; VALID is calculation status, not compliance.

Implementation: [ild.cpp](https://github.com/july-rust/SParamView-Public/blob/v1.4.4/src/channel_analysis/ild.cpp), [ILD numerical contract (012_44 amendment; original 012_05 unweighted/default-model descriptions are historical)](Channel_Analysis_ILD_012_05.md).

### 24.6 ICN — Integrated Crosstalk Noise

Open **Analysis → ICN**, select one SHA-verified source revision and confirmed victim mapping. Choose direction and 1–32 distinct (aggressor ID, NEXT/FEXT type) paths in the same group and single-ended/differential mode. Forward drives Near, reverse drives Far; NEXT observes the victim at the stimulus end, FEXT at the opposite end. Auto selects both types for each compatible other channel and rejects zero or more than 32 paths instead of truncating. Auto Analysis uses exploratory assumptions; use Run Manual for known baud, TX Vpp, 10–90% rise time, receiver bandwidth and integration band. Multiple paths require the Independent-path RSS checkbox (initially checked); independence is assumed, not measured, even for two paths from the same aggressor. Select **All three graphs** to compare power sum, weighted noise PSD and cumulative RMS; cumulative RMS including total is the initial view.

![Candidate ICN Cumulative RMS view](images/05_ICN.png)

Actual candidate synthetic QA capture in Cumulative RMS view; the screenshot does not show all three graph modes simultaneously.

For equiprobable independent zero-mean NRZ symbols, let $T=1/R_s$, $\sigma_V=V_{pp}/2$, $\sigma_t=t_{10-90}/2.5631031310892007$, and $\mathrm{sinc}(x)=\sin(x)/x$. Here $R_s$ is symbol rate in baud (binary NRZ bit rate), $V_{pp}$ is absolute peak-to-peak voltage across the selected mode, $t_{10-90}$ is the Gaussian rise time in seconds, and $f_{\rm RX}$ is the one-pole RX voltage −3 dB bandwidth in Hz. The implemented one-sided weighted PSD in V²/Hz is

$$P(f)=2\sigma_V^2 T\mathrm{sinc}^2(\pi fT)\exp[-(2\pi f\sigma_t)^2]\frac1{1+(f/f_{\rm RX})^2}.$$

The NRZ PSD, Gaussian edge power weighting and RX power response are multiplied; integrate nonnegative frequencies only, with no second factor of 2. For each measured path $H_k(f)$, its weighted output PSD is $P_k(f)=|H_k(f)|^2P(f)$. The unweighted power-sum graph uses $10\log_{10}\sum_k|H_k|^2$; the −300 dB floor applies to the plotted and CSV power dB curves only, not noise power. The PSD graph uses mV²/GHz ($1$ V²/Hz = $10^{15}$ mV²/GHz). The v1.4.5 release replaces historical endpoint trapezoidal integration with adaptive Gauss–Legendre integration of continuous weighted PSD: interpolate real and imaginary components of H linearly before squaring magnitude. Initial subdivisions resolve symbol rate, RX and nonzero Gaussian edge scales. Accept a panel when $|q_8-q_4|\le 2\times10^{-11}\max(q_8,q_4)$; otherwise bisect to depth 20, within a global budget of 4,194,304 panels. Multi-path PSD sample reuse (up to 65,536 intervals) preserves per-path transfer and refinement decisions. Nonconvergence or budget exhaustion is an error; the local criterion is not a global physical error bound and cannot reconstruct unmeasured response.

$V_k(f_j)=\sqrt{\int_{f_{\rm start}}^{f_j}|H_k(f)|^2P(f)\,df},\quad V_{\rm total}=\sqrt{V_{\rm NEXT}^2+V_{\rm FEXT}^2}.$

Each group's RMS is the square root of summed path variances. Contribution percent is $100(V_k/V_{\rm total})^2$ when total is nonzero, otherwise 0. Example: independent NEXT 3 mV RMS and FEXT 4 mV RMS give 5 mV total, not 7 mV. Contributions are 36% and 64%. Correlated aggressors cannot generally be combined this way.

Auto settings: requested start = 0 Hz; cap = min(10 GHz, measured maximum); symbol rate = min(4.5 GBd, cap/1.5); TX 400 mVpp, rise time 30 ps, RX bandwidth = cap. These are assumptions, not values inferred from the actual transmitter. Successful Auto seeds Manual with resolved settings and paths; unedited numerical settings retain calculation precision. Manual controls use GBd, mVpp, ps, and GHz for frequency/RX. Integrate the intersection of requested and measured bands, interpolating endpoints; clipping or actual start >0 Hz gives WARNING / band-limited. Missing DC/out-of-band noise is not extrapolated. Reject no positive-width overlap, duplicate or incompatible paths, nonfinite inputs, mismatched grids and unequal stimulus/response reference (relative difference >1e-9). Baud, Vpp and RX bandwidth must be positive; rise time may be zero. Limits: 262,144 source points and 2,097,152 path-bin products. Input changes invalidate prior results and exports; rerun. A lower result is generally preferable under identical assumptions, but no universal ICN pass limit or IEEE/SNIA compliance is asserted.

**Reading and export.** Frequency axis: GHz. Power Sum displays separate unweighted NEXT/FEXT groups; Weighted PSD displays groups and paths in mV²/GHz; Cumulative RMS displays groups, total and paths in mV, zero at actual start, nondecreasing, and final value equal to reported RMS. Steep growth identifies contributing bands. Compare identical mapping, direction, references, actual band, TX/RX and path sets. VALID/WARNING results only: CSV records SHA, revision, mapping/settings identity, algorithm/version, mode, direction, requested/actual bounds and electrical settings (Hz, baud, V, s), path ID/type/parameter/RMS/contribution. CSV data uses Frequency_GHz, NEXT/FEXT_Power_dB, NEXT/FEXT_PSD_V2_per_Hz, NEXT/FEXT/Total_Cumulative_RMS_mV and per-path PSD V²/Hz / RMS mV; PSD units differ from the plot. PNG captures the displayed plot with selected metadata, not full numerical evidence. Both use protected save. Generic IID NRZ/RSS does not model coherent correlated paths, PAM4, actual PHY-specific filters/equalization, COM or measured BER. The v1.4.4 appendix's ADV-01 open status is historical; v1.4.5 has corrected quadrature with synthetic qualification only.

Implementation: [icn.cpp](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/channel_analysis/icn.cpp), [ICN technical contract](Channel_Analysis_ICN_012_06.md).

### 24.7 Eye Diagram — simulated NRZ waveform

Open **Analysis → Eye Diagram**. Confirm source mapping and direction. Use Auto Preview as a first engineering check or set actual electrical parameters, bit rate, frequency cap, pattern, FFT length and samples/UI in the Manual settings tabs before Run Manual. Review the assumption banner, DC status, input linear range, Eye Height/Width and warnings. The three graph modes are:

- **Eye overlay (2 UI):** phase-aligned RX waveform segments; dashed threshold and high/low envelope or sampling markers when available. Larger separation and longer valid phase interval are generally desirable for identical settings.
- **TX / RX waveform:** inspect amplitude, delayed transitions, ringing and intersymbol interference (ISI) relative to the transmitted sequence.
- **Impulse / Unit pulse:** normalized channel impulse and response to a one-UI unit-height pulse; tails illustrate how previous symbols can influence later symbols.
- **All three graphs:** the above plots use a single immutable numerical result; no recalculation on selection. Wide logical layouts place auxiliary panels side by side and narrow layouts stack them. Scroll if necessary; zoom and pan are independent. Mouse wheel zoom, drag pan, and double click reset. Export PNG captures the selected view (including combined view); CSV preserves original numerical samples.

![Candidate Eye Diagram Multi View](images/06_Eye_Multi_View.png)

![Candidate actual combined Eye PNG export](images/07_Eye_Multi_Plot.png)


For NRZ bit rate $R_b$, samples/UI $M$, and FFT length $N$:

$$UI=1/R_b,\quad f_{\rm ref}=R_b/2,\quad f_s=MR_b,\quad \Delta t=1/f_s,\quad \Delta f=f_s/N.$$

Forward/reverse use the confirmed mapped S21/S12 (single-ended) or Sdd21/Sdd12 (differential) complex transfer, not its dB magnitude. TX low/high are incident-wave voltages at the reference plane, not an unmatched driver output. The engine requires equal real stimulus/response reference impedances and matched TX/RX. Manual TX high must exceed low; RX minimum < threshold < maximum; nonfinite inputs and a waveform outside the declared RX linear range are rejected.

The FFT length must be a power of two from 1024 to 65536; samples/UI a power of two from 8 to 128; N/M must be an integer of at least 32. The cap must be at least the reference frequency and the first positive measured frequency and at most both the measured maximum and simulated Nyquist (inclusive). The selected analysis cap is independent of $f_{\rm ref}$ and must be supported by measured data and sampling Nyquist. In the v1.4.7 source, the engine uses guarded phase-aware interpolation (remove and restore qualified linear phase; include an upper bracketing sample for an off-grid cap), otherwise complex-linear interpolation. Phase-aware interpolation is disabled when the cap includes discrete Nyquist. Qualified DC conditioning, a Hermitian spectrum and zero above the cap are retained (an ideal band-limited **simulation assumption**, not measured transfer). The cap bin itself is retained when it lies on the FFT grid. The forward FFT is unscaled and inverse FFT divides by N. With $H[k]$ the constructed complex transfer,

$$h[n]=\mathrm{IFFT}\{H[k]\},\quad y[n]=\Re\{\mathrm{IFFT}(\mathrm{FFT}(x[n])H[k])\}.$$

The input $x$ repeats a finite deterministic NRZ frame of $N/M$ bits. Alternating starts with 0; PRBS7 starts with register 0x7f (127-bit sequence) and is truncated to the frame; CustomBits repeats a binary pattern of 16 to N/M symbols. Every resulting frame must contain at least eight high and eight low symbols. The frame repeats circularly even if its length is not a multiple of the pattern period. The unit pulse is 1 for the first $M$ samples and 0 thereafter, passed through the same transfer. The delay index $d$ gives circular frame alignment $d\Delta t$, not absolute propagation delay. The v1.4.5 release additionally reports a conditional phase-slope delay only when at least nine measured samples within the cap satisfy the magnitude and approximately linear principal-phase-increment checks (increments no larger than 0.8 pi); absolute propagation delay is not qualified. Unmeasured DC and below-band poles remain unknown. Identifiable linear-phase delay exceeding one quarter of the frame is rejected. An unidentifiable absolute delay due to between-sample phase wraps is not certified. This is a periodic convolution, not a long random data stream or measured jitter distribution.

For each sampled phase $p=0,\ldots,M-1$, define $H_{\min}(p)=\min_{b_i=1}y[(iM+d+p)\bmod N]$ and $L_{\max}(p)=\max_{b_i=0}y[(iM+d+p)\bmod N]$. The implemented metrics are

$$\text{Eye Height}=\max_p[H_{\min}(p)-L_{\max}(p)],$$

For the v1.4.7 source, width uses the Fourier-interpolated periodic RX waveform on a fine grid with $K=32$ for $N\le32768$ and $K=16$ for $N=65536$. With fixed symbol association over a non-wrapped three-UI phase window, $\tilde y_i(q)$ is the fine-grid RX sample for bit $i$ at phase index $q$:

$$g(q)=\min\left(\min_{b_i=1}(\tilde y_i(q)-V_{\rm th}),\ \min_{b_i=0}(V_{\rm th}-\tilde y_i(q))\right),\qquad
\text{Eye Width}_{UI}=\min\left(1,\max\left(0,\frac{q_R-q_L}{MK}\right)\right).$$

Here $q_L,q_R$ are the linearly refined threshold crossings of the longest complete positive-margin interval overlapping the central UI. A fully open window returns 1 UI; no qualifying opening returns 0 UI. The sampled Height is unchanged.

Eye Width in seconds is Eye Width in UI multiplied by UI. Height is signed; ties select the first sampled phase. Minimum High and Maximum Low are the extrema at that phase, not whole-frame extrema. Threshold equality is closed. The maximum-height phase need not satisfy the specified threshold; the program warns separately when some other phase is open, and flags a closed eye for nonpositive height or zero width. A usable result remains SIMULATED_ONLY / Warning, not a compliance PASS. Overlay renders up to 64 actual segments selected across the full periodic frame, including each present adjacent-bit class (00/01/10/11) and the two traces defining the maximum-height phase, and longest same-bit-run transition representatives. Metrics still use the full finite frame; the overlay is not an exhaustive eye envelope. Width is a deterministic sub-sample estimate of the simulated waveform, not a BER contour. Diagnostics identify the applied phase interpolation and Brick-wall cap; neither interpolation nor the conditional delay certifies absolute physical accuracy.

Worked example: 4.5 Gbps gives UI 222.22 ps and reference 2.25 GHz. With $M=32$ and $N=8192$, sample spacing is 6.944 ps, sample rate 144 GHz, bin spacing 17.578125 MHz and frame length 256 bits (56.889 ns). If a hypothetical valid phase has minimum high +120 mV and maximum low -80 mV, separation is 200 mV. If the refined threshold crossings are separated by 0.75 UI, width is 166.67 ps. These are examples, not guaranteed channel results.

Auto Preview uses the mapped mode, FFT length 8192 and 32 samples/UI by default. It assumes PRBS7, TX -200/+200 mV (400 mVpp incident wave), matched equal real reference impedances, threshold 0 mV, RX linear range -1000/+1000 mV; cap and bit rate follow min(10 GHz, measured maximum) and min(4.5 Gbps, cap/1.5). Manual mode needs explicit low/high voltages, matched TX/RX reference and RX linear range/threshold. Unequal references are not renormalized by this engine. No PHY profile is required or inferred; this is not a PHY conformance test. Auto Preview populates the manual fields with the actual resolved settings. Unchanged Run Manual reuses those exact numerical settings; if limited DC requires acknowledgement it is requested again. Editing numerical inputs, mapping or source invalidates the old result and disables stale exports. The Eye overlay includes the incident TX voltage levels in its vertical-axis range as a comparison reference; those levels do not add RX traces.

CSV includes source SHA/revision, mapping, resolved settings, warnings/qualification metadata, full-frame Time_ps, TX_mV, RX_mV, Impulse_Unit, Unit_Pulse and selected Overlay_Index, Phase_UI, Received_mV. Impulse and unit-pulse are dimensionless. PNG renders the selected view independently of viewport dimensions (1200 pixels wide, 420 pixels per panel plus gaps and a provenance footer); this is not raw waveform data. Switching views does not recalculate metrics but resets the view navigation. The images above are actual candidate QA captures: the window uses a scrollable lower panel; the combined PNG includes all three panels and the provenance footer. They are simulated results, not physical measurements.

Implementation: [eye.cpp](https://github.com/july-rust/SParamView-Public/blob/d554c618c6923226186c154c168b51d426bcacc4/src/channel_analysis/eye.cpp), [Eye plot and export](https://github.com/july-rust/SParamView-Public/blob/9b7e797e6f3a0dab21d136384ddfe40790e7f01a/src/gui/analysis/analysis_windows.cpp).

### 24.8 DC extrapolation and AC coupling in Eye Diagram

For a source missing DC, the implemented frequency policy is:

| Original start frequency | Handling |
|---|---|
| up to and including 10 kHz | No frequency-based confirmation; local checks still apply |
| greater than 10 kHz and below 100 kHz | Explicit acknowledgement of limited extrapolation required |
| 100 kHz or greater | Block the simulation |

A supplied 0 Hz point is not automatically trustworthy: DC consistency and local coverage are checked, with sparse DC cases treated separately. A qualified local even-real fit and alternate/constant comparisons condition DC; a supported observed AC-like pole may instead use $H_{\rm RC}(f)=G(jf/f_p)/(1+jf/f_p)$ anchored to the first measured point. The code retains the original measured complex samples; conditioning is Eye-only and does not rewrite Touchstone or TDR. A nonreal original DC may be corrected only when the local model qualifies; a conflicting real DC is not silently overwritten. A real sparse original DC may be retained with limited quality if its checks pass, even with first positive frequency >=100 kHz; the missing-DC cutoff is not a universal cutoff for files containing DC. Local model spread compares constant, linear and alternate even-real estimates plus imaginary intercept (stable threshold 0.001); it is not a physical error bound. The AC fit uses alternating-sample estimation and checks measured coverage, pole consistency and residual (absolute <=0.001 and relative <=2%); its residual is distinct from the local model spread. This fit is not proof of a coupling-capacitor topology.

For the ideal fitted pole, $\tau=1/(2\pi f_p)$ and the fractional decay of a step over duration $t$ is $1-e^{-t/\tau}$. For a run of $n$ bits, use $t=n\,UI$. The longest same-bit run includes the frame boundary; the five-tau run is rounded up to an integer number of bits. The separately reported isolated step model evaluates 1, 3 and 5 tau, splitting the slow pole analytically from the band-limited residual. Two FFT grids (N and 2N, or N/2 at maximum N) must agree within 0.001 V/V for GRID_AGREEMENT; it does not establish physical long-pattern baseline wander. An open short-frame eye is therefore not sufficient to accept an AC-coupled link. A source starting at 1 kHz is eligible for the first policy band, but eligibility is not an accuracy guarantee.

Implementation: [DC and long-run model in eye.cpp](https://github.com/july-rust/SParamView-Public/blob/d554c618c6923226186c154c168b51d426bcacc4/src/channel_analysis/eye.cpp), [DC qualification](qualification/012_52_Eye_DC_Qualification.md), [AC/Auto qualification](qualification/012_54_AC_Auto_Analysis.md).

### 24.9 Engineering checklist and validation boundary

- Use the same source, reference, mapping, direction, bands, fit, TX/RX and limits when comparing results. Correct phase and reference data are essential for time-domain analysis.
- A larger eye, smaller residual ILD or smaller integrated ICN is only meaningful under comparable assumptions. Check absolute IL, RL and TDR as well. Do not use any generic metric as a substitute for a protocol's mask, receiver model, calibrated BER, or standard-specific compliance.
- Export full numerical CSV or Excel where supported and keep source SHA-256 hashes/settings with the report. PNG is a visual record, not full numerical evidence. Source/mapping changes invalidate dependent analysis results.
- COM research is retained but production COM is deferred and not exposed. Do not infer COM from ILD, ICN or Eye metrics.
- The tagged v1.4.2 passed the [three-platform release CI](https://github.com/july-rust/SParamView-Public/actions/runs/46093773220) and [CodeQL](https://github.com/july-rust/SParamView-Public/actions/runs/46093773213). These automated tests do not certify every physical DPI/monitor, actual board, long-pattern accuracy or instrument equivalence.

## Appendix A. Historical version changes

### Changes relevant to v1.2.1 users

| Area | User-visible behavior |
|---|---|
| Input validation | Invalid numbers, ranges, and ambiguous input conditions are rejected safely. Review the input and settings when an error appears. |
| Initial TDR view | Typical zero-based results initially show approximately −0.1 to 1.5 ns. Use **Fit All** to inspect the full computed interval. |
| Selected TDR interval | The uniform FFT path no longer marks an otherwise valid selected interval `UNSUITABLE` solely because an impedance singularity exists outside it. |
| Worst Margin ranking | Within each analysis metric, results with defined margins appear first; missing-margin results form a separate group. |

The v1.2.0 source partitioning is an internal code-structure change and requires no extra user configuration. For the intervening changes, see [v1.1.6](Release_1.1.6.md), [v1.1.7](Release_1.1.7.md), [v1.2.0](Release_1.2.0.md), and [v1.2.1](Release_1.2.1.md).

---

### v1.2.4a workflow changes

- Review **Signal Type Detection** before Channel Mapping when prompted. A Single-ended choice disables name-based P/N inference, including **Suggest from Labels**. Explicit `.DiffChannels` and Mixed-Mode descriptors remain separate evidence. Confirm Near/Far manually where required; the dialog identifies unmapped ports.
- Analysis buttons calculate the current selected channels, filters and Aggressor. Identical completed requests can be reused. The Metric selector only changes the displayed results; it does not execute a new request. Direction buttons select views of calculated directions.
- Opening a project fully verifies the current source SHA-256. Changed sources discard old confirmed mappings and require review of newly generated candidates. Valid source data remains available for manual recovery.
- Saved controls, marker settings, selected channels, search and Aggressor participate in unsaved-change tracking. Switching projects offers Save / Discard / Cancel; cancelled or failed saves retain the current project.
- Excel Configuration includes signal type, confidence/evidence, mapping source/confirmation, source SHA-256 and verification, analysis completion time, report generation time and the actual analysis settings snapshot. Settings changed after analysis are not relabeled as the settings used for those results.
- Additional Touchstone option lines are ignored with a diagnostic; the first option line remains authoritative. Symmetric Lower/Upper mixed-mode matrices are supported.
- At that historical stage, the screenshot fixtures came from v1.2.1, and the compact settings strip introduced in v1.2.2 was 74 px. Current screenshots are documented separately.

**Post-release validation (2026-10-13):** The published v1.2.4a binaries are unchanged. CI/test updates use GCC for the Release core and Clang for ASan/UBSan, native Cocoa for macOS GUI validation, and GitHub CLI for artifact retrieval. The official [main validation](https://github.com/july-rust/SParamView-Public/actions/runs/38383938009) reported no compiler, Qt test-platform, or artifact-download warning messages; all ten native Windows ARM64 fallback mapping checks passed. These are test-infrastructure and documentation updates, not new application features.

### v1.2.5 automatic cleanup on exit

- Each GUI process creates a private cache directory holding imported `.sicache`, in-progress `.sicache.tmp`, and Excel report staging files. On normal exit, it waits for workers to finish, closes cache handles, and removes its own directory.
- Other active GUI instances are protected by lock leases. A subsequent launch reclaims only abandoned SParamView-owned session directories verified by ownership markers and locks.
- CLI commands without an explicit cache path clean their command-private cache at exit. An explicitly supplied CLI cache directory remains user-managed.
- In v1.4.5, CLI port arguments must be complete decimal integers: positive one-based physical ports, or `0` only for absent optional `channel` endpoints (NearN/FarP/FarN). Fractional values, trailing text, signed/overflowed values and unexpected arguments fail with a nonzero exit code; existing CSV files are preserved on these invalid inputs.
- Original Touchstone files, saved `.siproject` projects, exported XLSX/CSV/PNG reports, mapping presets, and application/UI settings are preserved. **Unleased shared caches from earlier releases are not removed** to avoid disrupting older running applications.
- Reopening a source after exit entails a new import and may increase first-load time.

See [Temporary Cache Cleanup](Temporary_Cache_Cleanup.md) and [v1.2.5 Release Notes](Release_1.2.5.md).

### v1.3.5 Mapping CSV and GUI/cache safety

- Mapping CSV v3 (`v3-text-percent`) prefixes all four text columns with `text:` and percent-encodes whitespace, controls and `%`. Examples: `00123` → `text:00123`, newline → `%0A`, literal `%` → `%25`. Port columns remain integers. Preserve the prefix and escapes when editing CSV directly; prefer the Channel Mapping editor. Legacy v1/v2 files remain readable, but **v1.3.4 cannot read new v3 files**. See [qualification scope](Final_Qualification_1.3.5.md) for actual Linux Calc GUI evidence and Excel/platform limitations.
- GUI startup errors are reported interactively, or exit nonzero for headless/automated launches; failed cache session construction cleans only owned temporary resources.
- Electrical calculations and project schema remain unchanged. See [v1.3.5 release notes](Release_1.3.5.md), [Stage 2 validation](V133_Stage2_CSV_Validation.md), and [Stage 3 validation](V133_Stage3_Startup_Validation.md).

### v1.3.3 Touchstone port parsing safety

- PowerSI `.DiffChannels` indices are zero-based unsigned decimal integers; fractional, signed, overflowing or out-of-range entries are not confirmed. The tool reports mapping diagnostics and preserves manual review options.
- Mixed-Mode `S<n>`, `D<n>,<n>`, and `C<n>,<n>` port descriptors are checked as complete positive integer tokens and must be in the declared physical port range.
- Legacy `! Port N = NAME`, scoped `! PortN_COMPONENT_PIN::NET`, and near/far/P/N suffix labels use bounded linear parsing to avoid recursive regular-expression behavior on large labels. UTF-8 label bytes are preserved.
- No cache storage, project schema, numerical RL/IL/NEXT/FEXT/TDR, or multi-process isolation behavior changes are intended. See [v1.3.3 release notes](Release_1.3.3.md).

### v1.3.2 project cache switching and active Touchstone filename

- **Open Project** validates source paths and SHA-256, stages a new project cache, then replaces the workspace only on successful import. An invalid project, cancelled source relocation or failed import leaves the existing workspace intact. Save/Discard/Cancel protection for unsaved changes remains in place.
- A successful project replacement clears earlier computed analysis jobs, comparison rows, non-TDR and TDR plot axes/zoom/navigation history, selected channel UI and retired project cache files after closing dependent worker handles. Other simultaneous SParamView processes are not affected.
- **+ Open Touchstone** (one file or multiple files) still **appends revisions** to the current workspace for comparisons; it does not replace the current project.
- The window title includes the **currently selected source Touchstone filename, including its extension**. Changing the Revision selector changes the title. Hovering over Revision reveals the complete source path. Extremely long titles may still be visually clipped by operating-system window decorations.
- New schema-1 `.siproject` files omit the obsolete ephemeral `cache` path; existing schema-1 projects with the field are still accepted. The full source SHA-256 verification is preserved.
- See [v1.3.2 release notes](Release_1.3.2.md), [Issue #15](https://github.com/july-rust/SParamView-Public/issues/15) and the [cache policy](Temporary_Cache_Cleanup.md).

### v1.3.1 concurrent-instance cache safety

- Each running SParamView application process owns its own `session-XXXXXX` cache directory, even when two windows import the *same* Touchstone file. Ending one process removes only its private cache and does not remove active caches belonging to other processes.
- Registry locking now covers both session startup/recovery and normal shutdown removal. If a cache directory is temporarily locked, deletion is deferred for a later verified startup instead of risking deletion of another active process's files.
- This does **not** automatically clear previous Touchstone revisions when you add a file within the **same** window. Full-project switching cleanup was added in v1.3.2 as described above.
- See the [v1.3.1 release notes](Release_1.3.1.md) and the [cache lifecycle policy](Temporary_Cache_Cleanup.md).

### v1.3.0 Touchstone imports and package changes

- **Input versions:** Touchstone 1.0 and 1.1 (without an explicit `[Version]` line), and Touchstone 2.0/2.1 (with the required explicit `[Version]` and 2.x keywords). The viewer processes **S-parameter** files; Y/Z/H/G network parameter types are not automatically converted or interpreted as S-data. `[Version] 1.9` is not an official format identifier.
- **Standard representations:** Hz/kHz/MHz/GHz, RI/MA/DB, supported Full/Lower/Upper matrices, physical-port references, two-port ordering, and declared mixed-mode data. Correct P/N and Near/Far mapping still require verified physical evidence.
- **Port-name comments:** `! Port 1 = J1-A1 NET_P` and vendor `! Port1_J1_A1::NET_P` are both recognized. A `!.DiffChannels` comment block is a vendor extension, **not** the standardized Touchstone `[Mixed-Mode Order]` keyword. Invalid, incomplete or conflicting endpoint/NET/polarity evidence is not silently trusted; confirm mapping manually.
- **Cache lifecycle:** binary cache metadata schema changed in v1.3.0 to avoid reusing older missing port labels. The v1.2.5 owned-session temporary-file cleanup policy continues unchanged.
- **Windows installed ZIP:** the root contains only `SParamView.exe` as an EXE, together with necessary Qt and MSVC runtime DLLs. The CLI remains at `tools/si_cli.exe`. As described for the v1.5.1 release in section 2, the separate optional full QA ZIP contains `tests/si_*.exe` and `Run_Windows_Verification.cmd`; the standard user ZIP does not contain these QA-only files.

Official specification: [IBIS Touchstone v2.1](https://ibis.org/touchstone_ver2.1/touchstone_ver2_1.pdf). Release verification: [GitHub Actions v1.3.0](https://github.com/july-rust/SParamView-Public/actions/runs/40807027224).


## 25. v1.4.4 / v1.4.5 — file integrity, inclusive limits and fail-closed operation

- Every explicit import/project restore verifies the full source SHA-256, even if size and mtime are unchanged. An already opened revision remains a snapshot; reopen the changed source and review mapping to analyze its new contents.
- SICACH8 checks header, metadata and full payload on open and individual slices before consumption. Legacy or damaged caches rebuild from the verified original; a missing/unreadable original blocks import. Checksums detect accidental corruption, not intentional modification with recomputed checksums. Existing project schema and cache ownership remain compatible.
- For RL/NEXT/FEXT the margin is $M=L-D$; for IL it is $M=D-L$, where $D=20\log_{10}|S|$ and $L$ is the limit. The finite dB roundoff window is $8\epsilon\max(1,|D|,|L|)$, with double-precision machine epsilon. Only within this window is margin normalized to zero. Exact -1 dB RL or -6 dB IL at its limit passes; a real 0.00000001 dB violation fails. Raw dB values are not display-rounded. Zero magnitude (-infinity dB) still fails an IL lower limit and can satisfy an RL/coupling upper limit.
- New quick-analysis requests retire previous results before recalculation (identical completed requests may reuse results). Advanced invalid/error/stale/cancelled states clear prior outputs and disable normal export. Settings changes without running still refer to the last completed settings in the main window; do not interpret them as a new result. N/A is not PASS; a file-read/save error is an operation failure, not an electrical limit verdict. CLI errors exit nonzero.
- CLI `channel` requires a separate `.csv` output; a same-path input/output request exits with an error and leaves the original Touchstone unchanged. Protected-output checks reject final-component symlinks (including dangling links), nonregular destinations, canonical path matches and existing equivalent files (including hard links); Windows also performs case-insensitive path comparison. Raw and Mapping CSV use private staging on the destination filesystem. Project and preset saves use protected QSaveFile without direct-write fallback. Prior files and unrelated `.tmp` files are preserved in the verified cancellation, short-write and replacement-failure cases. These checks are not a guarantee against all concurrent filesystem changes, hardware failure or power loss.
- Explicit source/cache verification increases import/reopen work. GUI caches belong to a private leased session; a confirmed workspace transition or normal exit retires owned caches after worker handles are released, and cleanup can be deferred to a later launch. Keep original sources, saved projects, presets and exports outside the temporary session. Explicit CLI cache directories are user-managed and are not deleted by command cleanup. See [021 qualification](021_Source_Cache_Integrity.md) for synthetic timing results. The unresolved ADV-01 sparse ICN integration and EYE-01 aliasing statements describe the historical v1.4.4 release, not v1.4.5's scoped remediation. No PHY compliance, measured BER, private product S36P correlation, or exhaustive fault coverage is certified; the official release is qualified within the approved scope described in the [v1.4.5 release notes](Release_1.4.5.md).

[Release notes](Release_1.4.5.md) · [Cache policy](Temporary_Cache_Cleanup.md).

## 26. v1.4.6 — UI and startup maintenance

Checkbox indicators use 18 logical pixels with explicit checked, unchecked, partial and disabled graphics. Interactive startup defers ownership-checked abandoned-cache reclamation until the main window is shown; normal exit still waits for cache workers before cleaning the owned session. This mitigates a potential startup delay, but does not establish the cause of every reported invisible-window incident. See [release notes](Release_1.4.6.md) and [cache policy](Temporary_Cache_Cleanup.md).


## 27. v1.4.7 — Eye numerical accuracy and diagnostics

v1.4.7 evaluates Eye Width from the periodic received waveform on a bounded Fourier-interpolated grid. The interpolation factor is 32x for Eye FFT lengths up to 32768 points and 16x at 65536 points, respecting the existing temporary FFT resource ceiling. Threshold crossings are linearly refined between adjacent fine-grid samples while retaining fixed symbol association in a non-wrapped three-UI phase window.

When measured phase passes the strict linear-phase qualification, the engine may remove the qualified delay, interpolate and restore the phase. It uses the upper bracketing source sample for an off-grid analysis cap. The phase-aware path is disabled when the cap includes discrete Nyquist; complex-linear interpolation remains the fallback. Existing sampled Eye Height, DC conditioning and analysis-cap behavior are unchanged.

The diagnostics identify the sub-sample Width method, state whether phase-aware interpolation was actually used, and explain FFT/UI, the Brick-wall analysis cap and the band-limited simulation assumption. These results are simulated NRZ engineering references, not measured BER or PHY compliance. See the [v1.4.7 release notes](Release_1.4.7.md) and [independent numerical qualification](qualification/031_02_Eye_Accuracy_Qualification.md).


## 28. v1.4.8 — RX range validation and export integrity

Validates both original and Fourier-interpolated RX samples against the configured linear range before accepting Eye results; aligns Eye CSV/PNG calculation metadata and improves Eye CSV and PNG export responsiveness through background serialization/rendering and protected saving without changing the Width/Height formulas. An out-of-range Fourier-interpolated RX waveform invalidates the result even if the original samples passed. The existing simulated NRZ calculation assumptions and resource limits are unchanged.

Eye CSV serialization and PNG rendering/encoding run in a background export job after capturing the eligible result. Export controls prevent duplicate requests while saving; Cancel requests cancellation. Workspace/context changes or closing the Eye window cancel pending exports. Protected source paths cannot be overwritten; atomic save prevents incomplete output from replacing an existing destination. Actual completion time depends on the data, rendering and storage.

Eye CSV and PNG exports use the Core `EyeData` result as the source of calculation metadata. Both formats carry the same canonical metadata keys for application version, algorithm name/version, FFT length, original samples/UI and sample interval, the actual Fourier interpolation factor, interpolated samples/UI, grid intervals, width/crossing methods, phase-aware status and delays, complex-linear fallback, analysis cap, original/interpolated RX extrema, RX range validation, and the existing source/mapping/revision/settings identities. The legacy CSV `width_resolution_ui` key now correctly represents the **Fourier interpolation grid interval**; `original_grid_interval_ui` records the original \(1/M\) sample grid separately. The original `samples_per_ui` field remains available.

For v1.5.1, the Application Version is `1.5.1`, the Algorithm Name is `Phase-preserving deterministic NRZ Eye`, and the Algorithm Version is `031_02-sub-sample-phase-aware-v1`. The algorithm version identifies the numerical Eye calculation path and is independent of the application version.

For \(M\) original samples/UI and the actual Core interpolation factor \(K\):

\[
\Delta t_{\mathrm{original}}=\frac{1}{R_b M},\qquad
\Delta UI_{\mathrm{original}}=\frac{1}{M},\qquad
\Delta UI_{\mathrm{interpolated}}=\frac{1}{M K},\qquad
\Delta t_{\mathrm{interpolated}}=\frac{1}{R_b M K}.
\]

The Core uses \(K=32\) for FFT lengths through 32768 and \(K=16\) for FFT length 65536. For example, at 5 Gb/s and 32 samples/UI, the original grid is 0.03125 UI with a 6.25 ps sample interval. FFT 8192 or 32768 gives a 0.0009765625 UI / 0.1953125 ps interpolation grid; FFT 65536 gives a 0.001953125 UI / 0.390625 ps grid.

**The interpolation grid interval is not the final Eye Width error or accuracy bound.** The engine linearly refines each threshold crossing between adjacent fine-grid signed margins, so the reported width is not restricted to integer multiples of the grid interval. The exported method identifiers make this calculation path explicit.

A numeric `actual_interpolation_delay_ps` is present only when phase-aware interpolation was actually applied; `NOT_APPLIED` is distinct from an applied zero delay. `phase_slope_delay_ps` uses `NOT_AVAILABLE` when no qualified estimate exists. `complex_linear_fallback_used` explicitly records the fallback path. `rx_linear_range_validation_status=PASS` is emitted only after both original and Fourier-interpolated RX waveforms pass the Core range check. These metadata additions do not change the project file format or the existing numerical data rows.

## 29. v1.4.9

Improves macOS batch opening and New/Save responsiveness, moves ILD PNG export work off the GUI thread, hardens cache access and avoids overflow during interpolation. COM is archived and excluded from builds and calculations.

## 30. Live graph readouts (v1.4.10)

Move the pointer over a graph to read values without clicking. RL, IL, NEXT and FEXT show the nearest visible trace and its margin where a limit applies. TDR shows time and impedance or reflection coefficient. Heatmap, ILD, ICN and Eye panels show values specific to each plot.

RL, IL, NEXT, FEXT and TDR use linear interpolation between displayed points. ILD and ICN show the nearest frequency sample. Positive margin means headroom. A heatmap cell reports its worst value or margin. Eye SIM extrema at the nearest phase do not measure Eye Height. Use the full analysis for pass/fail decisions. Dragging or leaving the plot hides the readout. PNG exports omit it. See [plot readouts and margin examples](037_graph_readout.md#live-graph-readouts).
