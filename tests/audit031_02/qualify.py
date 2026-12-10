"""Independent numerical qualification for 031_02 Eye improvements."""
import argparse
import json
import subprocess
from pathlib import Path

import numpy as np

RATE = 5e9
SWING = 0.4
FFT_LENGTH = 8192
REFERENCE_SAMPLES_PER_UI = 4096


def prbs7(count):
    reg = 0x7f
    bits = []
    for _ in range(count):
        bits.append(bool(reg & 1))
        feedback = ((reg >> 6) ^ (reg >> 5)) & 1
        reg = ((reg << 1) | feedback) & 0x7f
    return np.asarray(bits, dtype=bool)


def run_probe(executable, model, samples_per_ui, cap_ghz, delay_ps):
    completed = subprocess.run(
        [str(executable), model, str(samples_per_ui), str(cap_ghz), str(delay_ps)],
        check=True, capture_output=True, text=True, timeout=120
    )
    lines = completed.stdout.splitlines()
    result = lines[0].split()
    assert result[0] == "RESULT" and len(result) == 7, completed.stdout[:500]
    rx_line = lines[1].split(maxsplit=1)
    assert rx_line[0] == "RX" and len(rx_line) == 2
    return {
        "width_ui": float(result[1]),
        "height_v": float(result[2]),
        "delay_s": float(result[3]),
        "phase_used": bool(int(result[4])),
        "phase_slope_s": float(result[5]),
        "interpolation_delay_s": float(result[6]),
        "rx": np.fromstring(rx_line[1], sep=" "),
    }


def continuous_eye_width_from_margin(margin, phase_count):
    window_size = len(margin)
    if np.all(margin > 0):
        return 1.0
    best = 0.0
    for start in range(1, window_size):
        if not (margin[start] > 0 and margin[start - 1] <= 0):
            continue
        count = 0
        while start + count < window_size and margin[start + count] > 0:
            count += 1
        if count == 0 or start + count >= window_size:
            continue
        before = margin[start - 1]
        first = margin[start]
        left_fraction = -before / (first - before)
        last = margin[start + count - 1]
        after = margin[start + count]
        right_fraction = last / (last - after)
        start_phase = start - phase_count
        left = start_phase - 1 + left_fraction
        right = start_phase + count - 1 + right_fraction
        if right >= 0 and left < phase_count:
            best = max(best, right - left)
    return float(min(1.0, max(0.0, best / phase_count)))


def reference_lowpass(bits, samples_per_ui, cap_ghz):
    # First calculate the same discrete NRZ sample sequence as the product.
    # Then independently evaluate its periodic Fourier series at 4096 samples/UI.
    count = len(bits)
    n = FFT_LENGTH
    sample_rate = RATE * samples_per_ui
    frequency = np.fft.rfftfreq(n, d=1.0 / sample_rate)
    transfer = 0.8 / (1.0 + 1j * frequency / 12e9)
    transfer[frequency > cap_ghz * 1e9] = 0.0
    tx = np.repeat(np.where(bits, SWING / 2, -SWING / 2), samples_per_ui)
    rx = np.fft.irfft(np.fft.rfft(tx) * transfer, n=n)
    impulse = np.fft.irfft(transfer, n=n)
    delay = int(np.argmax(np.abs(impulse)))

    s = REFERENCE_SAMPLES_PER_UI
    factor = s // samples_per_ui
    m = n * factor
    source = np.fft.fft(rx)
    expanded = np.zeros(m, dtype=np.complex128)
    expanded[0] = source[0] * factor
    expanded[1:n // 2] = source[1:n // 2] * factor
    expanded[m - n // 2 + 1:] = source[n // 2 + 1:] * factor
    expanded[n // 2] = source[n // 2] * (factor / 2)
    expanded[m - n // 2] = source[n // 2] * (factor / 2)
    fine = np.fft.ifft(expanded).real
    aligned = np.roll(fine, -delay * factor).reshape(count, s)
    symbol_base = np.arange(count) * s + delay * factor
    margin = np.empty(3 * s, dtype=np.float64)
    for q in range(3 * s):
        phase = q - s
        values = fine[(symbol_base + phase) % m]
        high = values[bits].min()
        low = values[~bits].max()
        margin[q] = min(high, -low)
    width = continuous_eye_width_from_margin(margin, s)
    sampled = aligned[:, ::factor]
    sampled_high = sampled[bits].min(axis=0)
    sampled_low = sampled[~bits].max(axis=0)
    height = float(np.max(sampled_high - sampled_low))
    return rx, width, height, delay, 1


def phase_reference(delay_ps):
    tau = delay_ps * 1e-12
    bits = prbs7(FFT_LENGTH // 32)
    n = FFT_LENGTH
    sample_rate = RATE * 32
    frequency = np.fft.rfftfreq(n, d=1.0 / sample_rate)
    source_frequency = np.arange(0.0, 80e9 + 5e6, 10e6)
    source = 0.9 * np.exp(-2j * np.pi * source_frequency * tau)
    linear = (np.interp(frequency, source_frequency, source.real)
              + 1j * np.interp(frequency, source_frequency, source.imag))
    exact = 0.9 * np.exp(-2j * np.pi * frequency * tau)
    linear[frequency > 40e9] = 0.0
    exact[frequency > 40e9] = 0.0
    tx = np.repeat(np.where(bits, SWING / 2, -SWING / 2), 32)
    linear_rx = np.fft.irfft(np.fft.rfft(tx) * linear, n=n)
    exact_rx = np.fft.irfft(np.fft.rfft(tx) * exact, n=n)
    return exact_rx, float(np.max(np.abs(linear_rx - exact_rx)))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--probe", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    probe = args.probe.resolve()
    args.out.mkdir(parents=True, exist_ok=True)
    # Self-test reference units: four open grid samples at 8 samples/UI.
    half_ui = np.full(24, -1.0)
    half_ui[10:14] = 1.0
    assert abs(continuous_eye_width_from_margin(half_ui, 8) - 0.5) < 1e-12
    assert continuous_eye_width_from_margin(np.full(24, -1.0), 8) == 0.0
    assert continuous_eye_width_from_margin(np.ones(24), 8) == 1.0
    report = {"width_cases": [], "phase_cases": [], "reference_unit_self_test": "PASS"}

    for samples_per_ui in (8, 16, 32, 64, 128):
        nyquist_ghz = RATE * samples_per_ui / 2 / 1e9
        cap_ghz = min(40.0, 0.9 * nyquist_ghz)
        actual = run_probe(probe, "lowpass", samples_per_ui, cap_ghz, 0.0)
        bits = prbs7(FFT_LENGTH // samples_per_ui)
        reference, width_ref, height_ref, delay_ref, stride = reference_lowpass(
            bits, samples_per_ui, cap_ghz
        )
        sampled_reference = reference[::stride]
        rx_error = float(np.max(np.abs(actual["rx"] - sampled_reference)))
        width_error = abs(actual["width_ui"] - width_ref)
        height_error = abs(actual["height_v"] - height_ref)
        assert len(actual["rx"]) == FFT_LENGTH
        assert rx_error <= 1e-4, (samples_per_ui, rx_error)
        assert width_error <= 0.01, (samples_per_ui, actual["width_ui"], width_ref)
        assert height_error <= 0.004, (samples_per_ui, height_error)
        report["width_cases"].append({
            "samples_per_ui": samples_per_ui,
            "cap_GHz": cap_ghz,
            "eye_width_cpp_ui": actual["width_ui"],
            "eye_width_reference_ui": width_ref,
            "eye_width_abs_error_ui": width_error,
            "eye_height_cpp_v": actual["height_v"],
            "eye_height_sampled_reference_v": height_ref,
            "eye_height_abs_error_v": height_error,
            "rx_max_error_v": rx_error,
            "reference_impulse_delay_samples": delay_ref,
        })

    for delay_ps in (250.0, 253.125):
        actual = run_probe(probe, "delay", 32, 40.0, delay_ps)
        exact_rx, linear_error = phase_reference(delay_ps)
        phase_error = float(np.max(np.abs(actual["rx"] - exact_rx)))
        assert actual["phase_used"], (delay_ps, actual)
        assert abs(actual["interpolation_delay_s"] - delay_ps * 1e-12) <= 1e-17
        assert phase_error <= max(1e-8, linear_error * 0.1), (
            delay_ps, phase_error, linear_error
        )
        report["phase_cases"].append({
            "delay_ps": delay_ps,
            "phase_aware_used": actual["phase_used"],
            "estimated_delay_s": actual["interpolation_delay_s"],
            "legacy_linear_max_error_v": linear_error,
            "phase_aware_max_error_v": phase_error,
            "error_reduction_fraction": (
                1.0 - phase_error / linear_error if linear_error else 1.0
            ),
        })

    nonlinear = run_probe(probe, "lowpass", 32, 40.0, 0.0)
    assert not nonlinear["phase_used"], nonlinear
    nyquist = run_probe(probe, "delay", 32, 80.0, 250.0)
    assert not nyquist["phase_used"], nyquist
    assert np.isfinite(nyquist["phase_slope_s"])
    report["fallback"] = {
        "nonlinear_phase_fallback": not nonlinear["phase_used"],
        "nyquist_guard_fallback": not nyquist["phase_used"],
    }

    (args.out / "eye_031_02_summary.json").write_text(
        json.dumps(report, indent=2)
    )
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
