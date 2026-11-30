# 022 — Peak marker scalability (PERF-01)

Baseline c2e7c97aa0b29e5d4a4e2d245cc0e09b2394614f: all CI #739 gates and source/Qt audit #5, CodeQL #94, file-preservation #48 passed. The exact source archive artifact 15425379916 was verified against SHA-256 aab68b490fb0b13477e32b1d076eb09f8a8f45ab70836171ef347e23012f4bea.

## Scope and algorithm

The previous automatic peak-marker algorithm rescanned neighborhoods of radius max(2,N/250) for each local maximum. In a noisy trace the prominence calculation has quadratic worst-case scaling. The replacement uses two monotone sliding minima queues, preserving the same severity, neighborhood radius, NaN handling, infinities, prominence, candidate sort and spacing. The neighborhood scan is linear in N; sorting remains O(K log K), selection unchanged. Added cooperative cancellation checks during scanning/selection and before/after sort; no claim of a hard latency bound during sort. No change to pass/fail, margins, or numerical limits.

## Reproduction and measurement

Same local Linux GCC C++20 -O2 builds, deterministic synthetic IL trace (mt19937 seed 55, positive magnitudes .1+.0001*(rng()%8000)), 8 markers, prominence .15, IL limit -3 dB. Five runs per variant, alternating execution order; elapsed time measured inside the complete analyze call; max process RSS measured by GNU time. Output status, margin, worst and all selected peak coordinates/values/global flags compared byte-for-byte for every trial.

| Points | Baseline median ms | Candidate median ms | Baseline max RSS KiB | Candidate max RSS KiB |
|---:|---:|---:|---:|---:|
| 12000 | 1.42745 | 1.6908 | 3032 | 2996 |
| 100000 | 23.5292 | 12.8276 | 9228 | 9240 |
| 500000 | 556.963 | 72.5381 | 37236 | 37236 |
| 1000000 | 2218.05 | 175.443 | 71420 | 71408 |

The largest measured synthetic workload was ~12.64x faster; small workload slower by 0.26335 ms. Not a real-file, complete GUI or native platform benchmark; do not extrapolate these timings to other machines.

New independent brute-force reference test: 480 exact comparisons across sizes 2,17,300,12000,100000, RL/IL/NEXT/FEXT, noise/plateaus/ties/zero magnitudes, prominence 0/.15/10 and marker counts 0/1/3/8. GCC -O1 UBSan+float-cast-overflow with no recovery: 480/480 comparisons and existing 59 algorithm boundary assertions PASS. TDR-specific marker equivalence with NaN gaps and final native/real-file performance remain to qualify. Exact local production/test Git blob hashes confirmed on upload. No release or main merge.

PERF-01 added to mandatory receipt: all 24 defects (18 original + 6 new), two limitations and eleven gates must be qualified. No receipt issued.
