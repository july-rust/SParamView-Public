# 024_08 — Eye Diagram documentation accuracy qualification

Baseline `3bac98050d726771526cd13a5ceee11060531471`; PR #142, issue #143. 024_07 complete per https://github.com/july-rust/SParamView-Public/issues/143#issuecomment-7406580448. Exact baseline core job https://github.com/july-rust/SParamView-Public/actions/runs/47289091480/job/144893049566 has common regression, original mapped Eye numerical replay, original arithmetic, offline doc integrity and sanitizer SUCCESS; channel_eye_numerics explicitly passed in both 78-test suites. No fresh local C++ run: git clone cannot resolve github.com in this environment. Existing actual engine assertions and newly computed independent arithmetic are distinguished below.

## Source review

| ID | Source-based verdict | Evidence (baseline paths and lines) |
|---|---|---|
| EYE-DOC-01 | PASS | common.cpp:119–160 extract and validate; eye.cpp:391–439 mode/directional THRU and matched equal real Zref; analysis_windows.cpp:2295–2343 verified mapping and identity |
| EYE-DOC-02 | PASS | eye.cpp:288–298 and eye.hpp EyeSettings default 8192/32, mapped mode and electrical values |
| EYE-DOC-03 | PASS | analysis_windows.cpp:2247–2385,2386–2418; manual input and actual Auto settings; consent remains separate; input changes invalidate at 1524–1555 |
| EYE-DOC-04 | PASS | eye.cpp:402–445,508–529, FFT/Samples/UI bounds and cap inclusive |
| EYE-DOC-05 | PASS | eye.cpp:130–173,212–240,450–468,535–546; common.cpp:226–254 FFT scaling |
| EYE-DOC-06 | PASS | eye.cpp:104–129,535–545 finite NRZ frame and pattern guards |
| EYE-DOC-07 | PASS | eye.cpp:547–595,701–708 signed height, first tie, strict threshold, circular width, RX bounds |
| EYE-DOC-08 | PASS | eye.cpp:596–656 full-frame extrema, present pairs, circular longest run endpoints, deterministic bounded overlay |
| EYE-DOC-09 | PASS | eye.cpp:241–273,456–468,516–524,662–666 conditional phase slope versus absolute delay |
| EYE-DOC-10 | PASS | eye.cpp:30–103,300–382,418–424,664–691 exact missing-DC limits, real conflict, sparse original DC, local uncertainty |
| EYE-DOC-11 | PASS | eye.cpp:30–103,179–211,472–507,671–685 AC fit and isolated step; physical qualification excluded |
| EYE-DOC-12 | PASS | analysis_windows.cpp:450–680,687–761,1288–1297,1524–1555,2386–2418,2484–2627; eye.cpp:657–709 simulation-only warnings |

## Independent arithmetic and actual existing engine assertion evidence

Independent arithmetic executed in JavaScript using direct time-domain two-tap convolution (no production FFT), closed-form RC and a brute-force circular run. The values below are references, not raw engine output. Existing assertions are actual baseline C++ CI executions; tolerances are the checked-in test tolerances, not observed maximum errors. Fresh direct probe values and per-case observed errors are NOT VERIFIED. No new source defect established in the scoped review.

| Group | Independent reference | Actual baseline assertions |
|---|---|---|
| EYE-NUM-01 | 4.5 Gbps / 32 / 8192: UI 222.2222222222222 ps, reference 2.25 GHz, fs 144 GHz, dt 6.944444444444445 ps, df 17.578125 MHz, 256 bits, frame 56.888888888888886 ns. | eye_tests.cpp:77–87,178–196 checks ideal UI and Auto example; arithmetic matches guide rounding. |
| EYE-NUM-02 | Identity H=1 at full Nyquist yields RX=TX, impulse delta, unit pulse unchanged. Two-tap H with taps 0.75 and 0.25 one UI apart, 1024/8, 4 Gbps, +/-0.2 V: direct convolution computed 1024 samples, RX extrema -0.2 / 0.2 V; unit pulse 0.75 first 8, 0.25 next 8. | eye_tests.cpp:77–87,247–272 compares each actual engine sample with analytical oracle, tolerance 1e-10 V or unitless. PASS in baseline CI. |
| EYE-NUM-03 | Same two-tap fixture min high 0.10000000000000002 V, max low -0.10000000000000002 V, height 0.20000000000000004 V; threshold 0 width 1 UI, threshold 0.15 V width 0 UI. Independent circular phase fixture [1,1,0,0,0,0,1,1] yields 0.5 UI; illustrative arithmetic only. | eye_tests.cpp:273–282 actual height/width assertions at 1e-10 V and 1e-12 UI; overlay/circular cases in existing tests. Existing assertion PASS, new circular fixture not executed in C++. |
| EYE-NUM-04 | For stable missing DC: 9999/10000 Hz no frequency consent; 10001/99999 Hz consent; 100000/100001 Hz reject. Pole 15863 Hz, gain 0.93: tau 0.0000100330922960282 s; ideal isolated step at 1/3/5 tau 0.3421278802894414, 0.04630197358211347, 0.006266290709149485 V/V. Illustrative 2048 samples at 32 GHz: frame droop 0.006358588852824984. | eye_tests.cpp:379–419 and 506–571 tests all policy boundaries, original preservation, tau tolerance 1e-15 s, droop 1e-12, step 0.001 V/V, actual grid agreement. PASS in baseline CI. |

## Change control and outstanding qualification

Only EN/KO guide sections 24.7–24.8 and this report; README lists EN and KO guides only, USER_GUIDE_JA.md returned 404; Japanese runtime UI not modified. Outside section bytes unchanged; all existing display equations unchanged in both languages; one intentional GUI source link update from v1.4.4 to candidate in each guide, all other ordered link/image targets unchanged. No fresh screenshot, private S36P physical qualification, source/test/workflow change or release mutation. Baseline source blob eye.cpp 093c0d1e87385783d538abe082a8a2400c078f3f; GUI fc1f65bbae3fa100316918d804642a1cf2834497.

Source review 12/12 PASS; independent reference arithmetic executed, existing actual engine assertions PASS on baseline; fresh direct probe/raw values NOT VERIFIED, and exact final head CI pending. 024_08 not COMPLETE until remaining mandatory evidence is verified. DOC-01 overall PARTIAL; preserve EYE-02/EYE-03 physical limitations and unrelated release gates. No merge, tag, publication.
