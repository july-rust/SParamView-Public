#!/usr/bin/env python3
"""Independent NumPy oracle for SParamView 032_01 RX interpolation bounds."""
from __future__ import annotations

import argparse
import subprocess
import sys

import numpy as np


def prbs7(bit_count: int) -> np.ndarray:
    reg = 0x7F
    bits = np.empty(bit_count, dtype=np.uint8)
    for i in range(bit_count):
        bits[i] = reg & 1
        feedback = ((reg >> 6) ^ (reg >> 5)) & 1
        reg = ((reg << 1) | feedback) & 0x7F
    return bits


def upsample_periodic(samples: np.ndarray, factor: int) -> np.ndarray:
    n = len(samples)
    m = n * factor
    source = np.fft.fft(samples)
    expanded = np.zeros(m, dtype=np.complex128)
    expanded[0] = source[0] * factor
    for k in range(1, n // 2):
        expanded[k] = source[k] * factor
        expanded[m - k] = source[n - k] * factor
    nyquist = source[n // 2] * (0.5 * factor)
    expanded[n // 2] = nyquist
    expanded[m - n // 2] = nyquist
    return np.fft.ifft(expanded).real


def independent_eye_width(fine: np.ndarray, bits: np.ndarray,
                          samples_per_ui: int, factor: int) -> float:
    phases = samples_per_ui * factor
    window_size = 3 * phases
    margin = np.full(window_size, np.inf, dtype=np.float64)
    bit_indices = np.arange(len(bits), dtype=np.int64)
    base = (bit_indices * phases) % len(fine)
    for q in range(window_size):
        phase = q - phases
        indices = (base + phase) % len(fine)
        values = fine[indices]
        margins = np.where(bits != 0, values, -values)
        margin[q] = np.min(margins)
    if np.all(margin > 0.0):
        return 1.0
    longest = 0.0
    for start in range(1, window_size):
        if not (margin[start] > 0.0 and margin[start - 1] <= 0.0):
            continue
        count = 0
        while start + count < window_size and margin[start + count] > 0.0:
            count += 1
        if count == 0 or start + count >= window_size:
            continue
        left_fraction = -margin[start - 1] / (margin[start] - margin[start - 1])
        right_fraction = margin[start + count - 1] / (
            margin[start + count - 1] - margin[start + count]
        )
        start_phase = float(start - phases)
        left = start_phase - 1.0 + left_fraction
        right = start_phase + float(count) - 1.0 + right_fraction
        if right >= 0.0 and left < float(phases):
            longest = max(longest, right - left)
    return float(np.clip(longest / float(phases), 0.0, 1.0))


def reference(fft_length: int, samples_per_ui: int, factor: int):
    bits = prbs7(fft_length // samples_per_ui)
    tx = np.where(np.repeat(bits, samples_per_ui) != 0, 0.2, -0.2)
    rx = 0.9 * tx
    fine = upsample_periodic(rx, factor)
    width = independent_eye_width(fine, bits, samples_per_ui, factor)
    return float(rx.min()), float(rx.max()), float(fine.min()), float(fine.max()), width


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--probe", required=True)
    args = parser.parse_args()
    completed = subprocess.run(
        [args.probe], check=True, text=True, capture_output=True
    )
    values = {}
    for line in completed.stdout.splitlines():
        if "=" in line:
            key, value = line.split("=", 1)
            values[key] = value

    for fft_length, samples_per_ui, factor, prefix in (
        (8192, 8, 32, "case8192"),
        (65536, 128, 16, "case65536"),
    ):
        expected = reference(fft_length, samples_per_ui, factor)
        if int(values[f"{prefix}_interpolation_factor"]) != factor:
            raise AssertionError(f"{prefix}: incorrect Fourier interpolation factor")
        original_min, original_max, interpolated_min, interpolated_max, _ = expected
        if not (-0.2 <= original_min and original_max <= 0.2):
            raise AssertionError(f"{prefix}: original RX samples are not within ±200 mV")
        if not (interpolated_min < -0.2 and interpolated_max > 0.2):
            raise AssertionError(f"{prefix}: Fourier interpolation did not exceed both ±200 mV limits")
        keys = (
            "original_min_v", "original_max_v",
            "interpolated_min_v", "interpolated_max_v",
            "eye_width_ui",
        )
        for key, oracle in zip(keys, expected):
            actual = float(values[f"{prefix}_{key}"])
            tolerance = 2e-10 if key == "eye_width_ui" else 2e-11
            if not np.isfinite(actual) or abs(actual - oracle) > tolerance:
                raise AssertionError(
                    f"{prefix} {key}: C++={actual:.17g}, NumPy={oracle:.17g}, "
                    f"tolerance={tolerance:g}"
                )

    for prefix, rejection_key, error_key in (
        ("case8192", "range_rejection", "range_error"),
        ("case65536", "maximum_range_rejection", "maximum_range_error"),
    ):
        if values.get(rejection_key) != "1":
            raise AssertionError(f"{prefix}: C++ engine did not reject the ±200 mV RX range")
        message = values.get(error_key, "")
        for fragment in (
            "Fourier-interpolated RX waveform",
            "declared RX linear input range [-200, 200] mV",
            "actual minimum",
            "maximum",
            "absolute tolerance 1e-07 mV",
        ):
            if fragment not in message:
                raise AssertionError(f"{prefix}: range error omitted {fragment!r}: {message}")

    print("PASS: NumPy independently verified 32x and 16x RX extrema.")
    print("PASS: NumPy independently verified unchanged 8192-point Eye Width.")
    print("PASS: C++ rejected both 8192- and 65536-point interpolated waveforms outside the declared RX range.")
    print("C++/NumPy 8192-point RX extrema:",
          values["case8192_interpolated_min_v"],
          values["case8192_interpolated_max_v"])
    print("C++/NumPy 65536-point RX extrema:",
          values["case65536_interpolated_min_v"],
          values["case65536_interpolated_max_v"])
    print("8192-point range diagnostic:", values["range_error"])
    print("65536-point range diagnostic:", values["maximum_range_error"])
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:  # noqa: BLE001
        print(f"032_01 NumPy qualification FAIL: {error}", file=sys.stderr)
        raise
