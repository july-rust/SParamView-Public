"""Regression tests for stress_test.py RSS measurement integrity."""

import json
import pathlib
import sys
import unittest
from types import SimpleNamespace
import unittest.mock as mock

import psutil

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import stress_test


class FakePopen:
    def __init__(self, poll_values, returncode=0):
        self.pid = 12345
        self._poll_values = iter(poll_values)
        self.returncode = None
        self.final_returncode = returncode
        self.terminated = False
        self.killed = False
        self.waited = False
        self.communicated = False

    def poll(self):
        if self.returncode is not None:
            return self.returncode
        try:
            value = next(self._poll_values)
        except StopIteration:
            value = self.final_returncode
        if value is not None:
            self.returncode = value
        return self.returncode

    def communicate(self):
        self.communicated = True
        if self.returncode is None:
            self.returncode = self.final_returncode
        return "child stdout", "child stderr"

    def terminate(self):
        self.terminated = True
        self.returncode = -15

    def wait(self, timeout=None):
        self.waited = True
        if self.returncode is None:
            if self.final_returncode is None:
                raise stress_test.subprocess.TimeoutExpired("fake-child", timeout)
            self.returncode = self.final_returncode
        return self.returncode

    def kill(self):
        self.killed = True
        self.returncode = -9


class FakeProcess:
    def __init__(self, values):
        self._values = iter(values)

    def memory_info(self):
        value = next(self._values)
        if isinstance(value, BaseException):
            raise value
        return SimpleNamespace(rss=value)


class StressTestRssTests(unittest.TestCase):
    def run_fake(self, proc, ps_process=None, process_side_effect=None, system="Darwin"):
        process_factory = mock.Mock(return_value=ps_process)
        if process_side_effect is not None:
            process_factory.side_effect = process_side_effect
        with (
            mock.patch.object(stress_test.platform, "system", return_value=system),
            mock.patch.object(stress_test.subprocess, "Popen", return_value=proc),
            mock.patch.object(stress_test.psutil, "Process", process_factory),
            mock.patch.object(stress_test.time, "sleep"),
        ):
            result = stress_test.measure("fake", ["fake-child"], sample_interval=0)
        return result, process_factory

    def test_normal_measurement_uses_peak_of_valid_samples(self):
        proc = FakePopen([None, None, 0])
        result, _ = self.run_fake(proc, FakeProcess([100, 250]))
        self.assertEqual(result["peak_rss_bytes"], 250)
        self.assertEqual(result["rss_valid_sample_count"], 2)
        self.assertEqual(result["rss_failed_sample_count"], 0)
        self.assertEqual(result["rss_measurement_status"], "success")
        self.assertTrue(result["process_success"])
        self.assertTrue(result["rss_measurement_success"])

    def test_psutil_valid_samples_on_both_platforms(self):
        for system in ("Windows", "Darwin"):
            for samples in ([100], [100, 250, 125]):
                with self.subTest(system=system, samples=samples):
                    proc = FakePopen([None] * len(samples) + [0])
                    result, _ = self.run_fake(proc, FakeProcess(samples), system=system)
                    self.assertEqual(result["peak_rss_bytes"], max(samples))
                    self.assertEqual(result["rss_valid_sample_count"], len(samples))
                    self.assertEqual(result["rss_failed_sample_count"], 0)
                    self.assertEqual(result["rss_failure_reasons"], {})
                    self.assertEqual(result["rss_measurement_status"], "success")
                    self.assertTrue(result["overall_success"])

    def test_psutil_invalid_samples_are_failed_not_valid(self):
        invalid = (0, -1, None, True, False, float("nan"), float("inf"),
                   float("-inf"), "100", 100.0, [], {}, object())
        for system in ("Windows", "Darwin"):
            for value in invalid:
                with self.subTest(system=system, value=value):
                    proc = FakePopen([None, 0])
                    result, _ = self.run_fake(proc, FakeProcess([value]), system=system)
                    self.assertIsNone(result["peak_rss_bytes"])
                    self.assertEqual(result["rss_valid_sample_count"], 0)
                    self.assertEqual(result["rss_failed_sample_count"], 1)
                    self.assertEqual(result["rss_failure_reasons"]["ValueError"]["count"], 1)
                    self.assertTrue(result["rss_failure_reasons"]["ValueError"]["example"])
                    self.assertEqual(result["rss_measurement_status"], "failed")
                    self.assertEqual(result["returncode"], 0)
                    self.assertTrue(result["process_success"])
                    self.assertFalse(result["rss_measurement_success"])
                    self.assertFalse(result["overall_success"])
                    json.dumps(result, allow_nan=False)
                    with self.assertRaises(RuntimeError):
                        stress_test._ensure_success(result)

    def test_psutil_all_zero_samples_are_failed(self):
        for system in ("Windows", "Darwin"):
            with self.subTest(system=system):
                proc = FakePopen([None, None, None, 0])
                result, _ = self.run_fake(proc, FakeProcess([0, 0, 0]), system=system)
                self.assertIsNone(result["peak_rss_bytes"])
                self.assertEqual(result["rss_valid_sample_count"], 0)
                self.assertEqual(result["rss_failed_sample_count"], 3)
                self.assertEqual(result["rss_failure_reasons"]["ValueError"]["count"], 3)
                self.assertEqual(result["rss_measurement_status"], "failed")
                self.assertTrue(result["process_success"])
                self.assertFalse(result["rss_measurement_success"])
                self.assertFalse(result["overall_success"])

    def test_psutil_mixed_samples_keep_valid_peak_and_fail_closed(self):
        cases = (
            ([250, 0], 250, 1, 1, 0),
            ([0, 250], 250, 1, 1, 0),
            ([100, None, 300, "bad", float("nan"), float("inf"), True], 300, 2, 5, 0),
            ([250, 0, psutil.AccessDenied(pid=12345), 100], 250, 2, 1, 1),
        )
        for system in ("Windows", "Darwin"):
            for samples, peak, valid, invalid, denied in cases:
                with self.subTest(system=system, samples=samples):
                    proc = FakePopen([None] * len(samples) + [0])
                    result, _ = self.run_fake(proc, FakeProcess(samples), system=system)
                    self.assertEqual(result["peak_rss_bytes"], peak)
                    self.assertEqual(result["rss_valid_sample_count"], valid)
                    self.assertEqual(result["rss_failed_sample_count"], invalid + denied)
                    self.assertEqual(result["rss_failure_reasons"]["ValueError"]["count"], invalid)
                    if denied:
                        self.assertEqual(result["rss_failure_reasons"]["AccessDenied"]["count"], denied)
                    self.assertEqual(result["rss_measurement_status"], "partial")
                    self.assertTrue(result["process_success"])
                    self.assertFalse(result["rss_measurement_success"])
                    self.assertFalse(result["overall_success"])
                    json.dumps(result, allow_nan=False)
                    with self.assertRaises(RuntimeError):
                        stress_test._ensure_success(result)

    def test_linux_invalid_rss_samples_are_failed(self):
        for value in (0, -1, None, True, False, float("nan"), float("inf"),
                      float("-inf"), "100", 100.0, [], {}):
            with self.subTest(value=value):
                payload = {"returncode": 0, "stdout": "", "stderr": "", "peak_rss_bytes": value}
                completed = SimpleNamespace(stdout=json.dumps(payload), stderr="", returncode=0)
                with (
                    mock.patch.object(stress_test.platform, "system", return_value="Linux"),
                    mock.patch.object(stress_test.subprocess, "run", return_value=completed),
                ):
                    result = stress_test.measure("linux-invalid", ["fake-cli"])
                self.assertIsNone(result["peak_rss_bytes"])
                self.assertEqual(result["rss_valid_sample_count"], 0)
                self.assertEqual(result["rss_failed_sample_count"], 1)
                self.assertEqual(result["rss_failure_reasons"]["ValueError"]["count"], 1)
                self.assertEqual(result["rss_measurement_status"], "failed")
                self.assertTrue(result["process_success"])
                self.assertFalse(result["rss_measurement_success"])
                self.assertFalse(result["overall_success"])
                json.dumps(result, allow_nan=False)

    def test_all_samples_denied_is_failed_not_zero(self):
        proc = FakePopen([None, None, 0])
        denied = psutil.AccessDenied(pid=proc.pid, name="fake-child")
        result, _ = self.run_fake(proc, FakeProcess([denied, denied]))
        self.assertIsNone(result["peak_rss_bytes"])
        self.assertEqual(result["rss_valid_sample_count"], 0)
        self.assertEqual(result["rss_failed_sample_count"], 2)
        self.assertEqual(result["rss_failure_reasons"]["AccessDenied"]["count"], 2)
        self.assertEqual(result["rss_measurement_status"], "failed")
        self.assertTrue(result["process_success"])
        self.assertFalse(result["rss_measurement_success"])
        self.assertFalse(result["overall_success"])

    def test_partial_failure_is_not_a_complete_measurement(self):
        proc = FakePopen([None, None, None, 0])
        denied = psutil.AccessDenied(pid=proc.pid, name="fake-child")
        result, _ = self.run_fake(proc, FakeProcess([100, denied, 300]))
        self.assertEqual(result["peak_rss_bytes"], 300)
        self.assertEqual(result["rss_valid_sample_count"], 2)
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertEqual(result["rss_measurement_status"], "partial")
        self.assertFalse(result["rss_measurement_success"])
        self.assertFalse(result["overall_success"])

    def test_no_such_process_after_exit_is_a_race_not_a_psutil_failure(self):
        proc = FakePopen([None], returncode=0)
        missing = psutil.NoSuchProcess(proc.pid)
        result, _ = self.run_fake(proc, process_side_effect=missing)
        self.assertEqual(result["returncode"], 0)
        self.assertEqual(result["rss_exit_race_count"], 1)
        self.assertEqual(result["rss_failed_sample_count"], 0)
        self.assertIsNone(result["peak_rss_bytes"])
        self.assertEqual(result["rss_measurement_status"], "unavailable")
        self.assertTrue(result["process_success"])
        self.assertFalse(result["rss_measurement_success"])

    def test_no_such_process_while_subprocess_still_running_is_recorded(self):
        proc = FakePopen([None, None, None, 0], returncode=None)
        missing = psutil.NoSuchProcess(proc.pid)
        result, _ = self.run_fake(proc, FakeProcess([missing]))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertIn("NoSuchProcess", result["rss_failure_reasons"])
        self.assertEqual(result["rss_measurement_status"], "failed")

    def test_no_such_process_during_final_sample_is_a_benign_exit_race(self):
        proc = FakePopen([None, None, 0])
        missing = psutil.NoSuchProcess(proc.pid)
        result, _ = self.run_fake(proc, FakeProcess([100, missing]))
        self.assertEqual(result["rss_valid_sample_count"], 1)
        self.assertEqual(result["rss_failed_sample_count"], 0)
        self.assertEqual(result["rss_exit_race_count"], 1)
        self.assertEqual(result["rss_measurement_status"], "success")
        self.assertTrue(result["rss_measurement_success"])

    def test_other_psutil_errors_are_recorded_not_suppressed(self):
        proc = FakePopen([None, 0])
        failure = psutil.Error("unexpected psutil sampling error")
        result, _ = self.run_fake(proc, FakeProcess([failure]))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertIn("Error", result["rss_failure_reasons"])
        self.assertEqual(result["rss_measurement_status"], "failed")

    def test_access_denied_at_process_open_is_recorded(self):
        proc = FakePopen([None, 0])
        denied = psutil.AccessDenied(pid=proc.pid)
        result, _ = self.run_fake(proc, process_side_effect=denied)
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertIn("AccessDenied", result["rss_failure_reasons"])
        self.assertIsNone(result["peak_rss_bytes"])
        self.assertFalse(result["rss_measurement_success"])

    def test_very_fast_process_exit_has_unavailable_measurement(self):
        proc = FakePopen([0])
        result, _ = self.run_fake(proc, FakeProcess([]))
        self.assertEqual(result["returncode"], 0)
        self.assertEqual(result["rss_valid_sample_count"], 0)
        self.assertIsNone(result["peak_rss_bytes"])
        self.assertEqual(result["rss_measurement_status"], "unavailable")
        self.assertFalse(result["overall_success"])

    def test_abnormal_exit_is_independent_of_valid_rss_measurement(self):
        proc = FakePopen([None, 7], returncode=7)
        result, _ = self.run_fake(proc, FakeProcess([512]))
        self.assertEqual(result["returncode"], 7)
        self.assertFalse(result["process_success"])
        self.assertTrue(result["rss_measurement_success"])
        self.assertFalse(result["overall_success"])

    def test_single_valid_sample_is_reported(self):
        proc = FakePopen([None, 0])
        result, _ = self.run_fake(proc, FakeProcess([777]))
        self.assertEqual(result["peak_rss_bytes"], 777)
        self.assertEqual(result["rss_valid_sample_count"], 1)
        self.assertEqual(result["rss_measurement_status"], "success")

    def test_unexpected_sampling_exception_terminates_and_reaps_child(self):
        proc = FakePopen([None], returncode=None)
        with (
            mock.patch.object(stress_test.platform, "system", return_value="Darwin"),
            mock.patch.object(stress_test.subprocess, "Popen", return_value=proc),
            mock.patch.object(
                stress_test.psutil,
                "Process",
                return_value=FakeProcess([RuntimeError("unexpected sampler failure")]),
            ),
            mock.patch.object(stress_test.time, "sleep"),
        ):
            with self.assertRaisesRegex(RuntimeError, "unexpected sampler failure"):
                stress_test.measure("exception", ["fake-child"], sample_interval=0)
        self.assertTrue(proc.terminated)
        self.assertTrue(proc.waited)
        self.assertTrue(proc.communicated)

    def test_required_rss_failure_cannot_be_accepted_as_pass(self):
        result = {
            "test": "required-rss",
            "process_success": True,
            "rss_measurement_success": False,
            "rss_measurement_status": "failed",
            "rss_valid_sample_count": 0,
            "rss_failed_sample_count": 4,
            "overall_success": False,
        }
        with self.assertRaisesRegex(RuntimeError, "rss_measurement_status=failed"):
            stress_test._ensure_success(result)

    def test_linux_legacy_getrusage_value_and_returncode_are_preserved(self):
        payload = {
            "returncode": 0,
            "stdout": "legacy stdout",
            "stderr": "legacy stderr",
            "peak_rss_bytes": 4096,
        }
        completed = SimpleNamespace(stdout=json.dumps(payload), stderr="", returncode=0)
        with (
            mock.patch.object(stress_test.platform, "system", return_value="Linux"),
            mock.patch.object(stress_test.subprocess, "run", return_value=completed) as run,
        ):
            result = stress_test.measure("linux", ["fake-cli"])
        run.assert_called_once()
        self.assertEqual(result["peak_rss_bytes"], 4096)
        self.assertEqual(result["rss_valid_sample_count"], 1)
        self.assertEqual(result["returncode"], 0)
        self.assertTrue(result["rss_measurement_success"])
        self.assertTrue(result["process_success"])

    def test_real_child_process_measurement_on_current_os(self):
        result = stress_test.measure(
            "real-os-smoke",
            [sys.executable, "-c", "import time; time.sleep(0.25)"],
            sample_interval=0.01,
        )
        self.assertEqual(result["returncode"], 0)
        self.assertTrue(result["process_success"])
        self.assertTrue(result["rss_measurement_success"], result)
        self.assertGreater(result["peak_rss_bytes"], 0)
        self.assertGreaterEqual(result["rss_valid_sample_count"], 1)


if __name__ == "__main__":
    unittest.main()
