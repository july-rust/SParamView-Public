"""Regression tests for stress_test.py RSS measurement integrity."""

import ctypes
import hashlib
import json
import os
import pathlib
import subprocess
import sys
import threading
import time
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
    def __init__(self, values, *, status=psutil.STATUS_RUNNING, identity=True, pid=12345):
        self._values = iter(values)
        self._status = status
        self._identity = identity
        self.pid = pid

    def is_running(self):
        return self._identity

    def status(self):
        if isinstance(self._status, BaseException):
            raise self._status
        return self._status

    def memory_info(self):
        value = next(self._values)
        if isinstance(value, BaseException):
            raise value
        if isinstance(value, SimpleNamespace):
            return value
        return SimpleNamespace(rss=value, vms=4096)


class StressTestRssTests(unittest.TestCase):
    def run_fake(self, proc, ps_process=None, process_side_effect=None, system="Darwin",
                 witness=None, darwin_exiting=False):
        process_factory = mock.Mock(return_value=ps_process)
        if process_side_effect is not None:
            process_factory.side_effect = process_side_effect
        with (
            mock.patch.object(stress_test, "_kernel_exit_witness", return_value=witness),
            mock.patch.object(stress_test, "_darwin_child_exiting", return_value=darwin_exiting),
            mock.patch.object(stress_test, "_darwin_disappeared_task", return_value=None),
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
        proc = FakePopen([0], returncode=0)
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

    def test_terminal_zero_requires_empty_address_space_same_zombie_and_immediate_exit(self):
        proc = FakePopen([None, None, 0])
        process = FakeProcess([250, SimpleNamespace(rss=0, vms=0)],
                              status=psutil.STATUS_ZOMBIE)
        # Exercise psutil explicitly on every runner, including Linux.
        with (
            mock.patch.object(stress_test.psutil, "Process", return_value=process),
            mock.patch.object(stress_test.subprocess, "Popen", return_value=proc),
            mock.patch.object(stress_test.time, "sleep"),
        ):
            result = stress_test._measure_with_psutil(["fake-child"], 0)
        self.assertEqual(result["peak_rss_bytes"], 250)
        self.assertEqual(result["rss_valid_sample_count"], 1)
        self.assertEqual(result["rss_failed_sample_count"], 0)
        self.assertEqual(result["rss_exit_race_count"], 1)
        self.assertEqual(result["rss_exit_race_reasons"], {"terminal_zero": 1})
        self.assertTrue(result["overall_success"])
        self.assertFalse(proc.waited)

    def test_live_or_inconclusive_zero_stays_failed_even_if_child_exits_next(self):
        cases = (
            (SimpleNamespace(rss=0, vms=4096), psutil.STATUS_ZOMBIE, [None, None, 0]),
            (SimpleNamespace(rss=0, vms=0), psutil.STATUS_RUNNING, [None, None, 0]),
            (SimpleNamespace(rss=0, vms=False), psutil.STATUS_ZOMBIE, [None, None, 0]),
            (SimpleNamespace(rss=-1, vms=0), psutil.STATUS_ZOMBIE, [None, None, 0]),
            (SimpleNamespace(rss=0, vms=0), psutil.NoSuchProcess(12345), [None, None, 0]),
        )
        for memory, status, polls in cases:
            with self.subTest(memory=memory, status=status):
                proc = FakePopen(polls)
                result, _ = self.run_fake(proc, FakeProcess([250, memory], status=status))
                self.assertEqual(result["peak_rss_bytes"], 250)
                self.assertEqual(result["rss_failed_sample_count"], 1)
                self.assertEqual(result["rss_exit_race_count"], 0)
                self.assertEqual(result["rss_measurement_status"], "partial")
                self.assertFalse(result["overall_success"])
                self.assertFalse(proc.waited)

    def test_witnessed_zombie_may_wait_for_lagging_poll(self):
        proc = FakePopen([None, None, None])
        result, _ = self.run_fake(proc, FakeProcess(
            [250, SimpleNamespace(rss=0, vms=0)], status=psutil.STATUS_ZOMBIE))
        self.assertTrue(proc.waited)
        self.assertEqual(result["rss_valid_sample_count"], 1)
        self.assertEqual(result["rss_exit_race_reasons"], {"terminal_zero": 1})
        self.assertEqual(result["rss_failed_sample_count"], 0)
        self.assertTrue(result["overall_success"])

    def test_witnessed_zombie_with_unconfirmed_reap_remains_failed(self):
        proc = FakePopen([None, None, None, None, 0])
        with mock.patch.object(proc, "wait", side_effect=subprocess.TimeoutExpired("fake-child", 0.25)):
            result, _ = self.run_fake(proc, FakeProcess(
                [250, SimpleNamespace(rss=0, vms=0)], status=psutil.STATUS_ZOMBIE))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertEqual(result["rss_exit_race_count"], 0)
        self.assertFalse(result["overall_success"])

    def test_only_terminal_zero_is_unavailable_not_success(self):
        proc = FakePopen([None, 0])
        result, _ = self.run_fake(proc, FakeProcess(
            [SimpleNamespace(rss=0, vms=0)], status=psutil.STATUS_ZOMBIE))
        self.assertIsNone(result["peak_rss_bytes"])
        self.assertEqual(result["rss_exit_race_count"], 1)
        self.assertEqual(result["rss_measurement_status"], "unavailable")
        self.assertFalse(result["overall_success"])

    def test_identity_mismatch_is_not_an_exit_race(self):
        for process in (FakeProcess([250], identity=False), FakeProcess([250], pid=999)):
            proc = FakePopen([None, 0])
            result, _ = self.run_fake(proc, process)
            self.assertEqual(result["rss_failed_sample_count"], 1)
            self.assertEqual(result["rss_exit_race_count"], 0)
            self.assertIn("identity changed", result["rss_failure_reasons"]["ValueError"]["example"])
            self.assertFalse(result["overall_success"])

    def test_terminal_status_access_denied_stays_failed(self):
        proc = FakePopen([None, None, 0])
        result, _ = self.run_fake(proc, FakeProcess(
            [250, SimpleNamespace(rss=0, vms=0)], status=psutil.AccessDenied(12345)))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertIn("AccessDenied", result["rss_failure_reasons"])
        self.assertEqual(result["rss_exit_race_count"], 0)
        self.assertFalse(result["overall_success"])

    def test_no_such_process_with_later_normal_exit_is_not_a_confirmed_race(self):
        proc = FakePopen([None, None, 0])
        result, _ = self.run_fake(proc, FakeProcess([psutil.NoSuchProcess(proc.pid)]))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertEqual(result["rss_exit_race_count"], 0)
        self.assertFalse(result["overall_success"])
        self.assertFalse(proc.waited)

    def test_no_such_process_for_another_pid_is_not_an_exit_race(self):
        proc = FakePopen([None, 0])
        result, _ = self.run_fake(proc, FakeProcess([psutil.NoSuchProcess(999)]))
        self.assertEqual(result["rss_failed_sample_count"], 1)
        self.assertEqual(result["rss_exit_race_count"], 0)
        self.assertFalse(result["overall_success"])

    def test_linux_exit_evidence_requires_single_exiting_direct_child(self):
        pid = 12345
        def snapshot(pid_field=pid, parent=os.getpid(), flags=0x400004, threads=1):
            return (f"{pid_field} (a ) b) R {parent} 0 0 0 0 {flags} " +
                    "0 " * 10 + str(threads)).encode()
        with mock.patch.object(sys, "platform", "linux"), \
             mock.patch.object(pathlib.Path, "read_bytes") as read:
            read.return_value = snapshot()
            self.assertEqual(stress_test._kernel_exit_witness(pid), "linux_pf_exiting")
            for invalid in (snapshot(pid_field=pid+1), snapshot(parent=0), snapshot(flags=0),
                            snapshot(threads=2), snapshot(flags=-1), b"", b"12345 (a) R 1"):
                read.return_value = invalid
                self.assertIsNone(stress_test._kernel_exit_witness(pid))
            read.side_effect = PermissionError()
            self.assertIsNone(stress_test._kernel_exit_witness(pid))

    def test_darwin_disappearance_requires_independent_esrch(self):
        with mock.patch.object(sys, "platform", "darwin"), \
             mock.patch.object(os, "getpgid", create=True, return_value=42) as lookup:
            self.assertIsNone(stress_test._kernel_exit_witness(12345))
            lookup.side_effect = PermissionError()
            self.assertIsNone(stress_test._kernel_exit_witness(12345))
            lookup.side_effect = ProcessLookupError()
            self.assertEqual(stress_test._kernel_exit_witness(12345), "darwin_esrch")
            lookup.assert_called_with(12345)

    def test_darwin_short_info_requires_complete_exiting_direct_child(self):
        pid, parent = 12345, os.getpid()
        for child, ppid, flags, count, expected in (
            (pid, parent, 0x14, 64, True), (pid, parent, 0x10, 64, False),
            (pid + 1, parent, 4, 64, False), (pid, parent + 1, 4, 64, False),
            (pid, parent, 4, 63, False), (pid, parent, 4, -1, False),
        ):
            def query(target, flavor, arg, buffer, size):
                self.assertEqual((target, flavor, arg, size), (pid, 13, 1, 64))
                words = ctypes.cast(buffer, ctypes.POINTER(ctypes.c_uint32))
                words[0], words[1], words[8] = child, ppid, flags
                return count

            with self.subTest(child=child, ppid=ppid, flags=flags, count=count), \
                 mock.patch.object(ctypes, "CDLL") as lib:
                lib.return_value.proc_pidinfo.side_effect = query
                self.assertEqual(stress_test._darwin_child_exiting(pid), expected)
        with mock.patch.object(ctypes, "CDLL", side_effect=OSError()):
            self.assertFalse(stress_test._darwin_child_exiting(pid))

    def test_darwin_running_empty_task_before_esrch(self):
        zero = SimpleNamespace(rss=0, vms=0)
        for exiting, reaped, prior, expected in (
            (True, True, [250], "success"), (False, True, [250], "partial"),
            (True, False, [250], "partial"), (True, True, [], "unavailable"),
            (True, True, [250, -1], "partial"),
        ):
            with (
                self.subTest(exiting=exiting, reaped=reaped, prior=prior),
                mock.patch.object(sys, "platform", "darwin"),
            ):
                proc = FakePopen([None] * (len(prior) + 3) + [0])
                process = FakeProcess(prior + [zero, psutil.NoSuchProcess(proc.pid)])
                if not reaped:
                    proc.wait = mock.Mock(side_effect=subprocess.TimeoutExpired("child", 0.25))
                result, _ = self.run_fake(proc, process, darwin_exiting=exiting)
                self.assertEqual(result["rss_measurement_status"], expected)
                self.assertEqual(result["overall_success"], expected == "success")
                self.assertEqual(result["rss_valid_sample_count"], int(bool(prior)))
                self.assertEqual(result["peak_rss_bytes"], 250 if prior else None)
                if exiting and reaped:
                    self.assertEqual(result["rss_exit_race_reasons"], {"terminal_zero_darwin_inexit": 1})
                else:
                    self.assertGreater(result["rss_failed_sample_count"], 0)

    def test_darwin_double_empty_task_loss_requires_esrch_and_reap(self):
        pid = 12345
        zero = SimpleNamespace(rss=0, vms=0)
        for last, witness, code, expected in (
            (psutil.NoSuchProcess(pid), "darwin_esrch", 0, True),
            (psutil.NoSuchProcess(pid), "darwin_esrch", None, False),
            (psutil.NoSuchProcess(pid), None, 0, False),
            (psutil.NoSuchProcess(pid + 1), "darwin_esrch", 0, False),
            (psutil.AccessDenied(pid), "darwin_esrch", 0, False),
            (zero, "darwin_esrch", 0, False), (512, "darwin_esrch", 0, False),
        ):
            with (
                self.subTest(last=last, witness=witness, code=code),
                mock.patch.object(sys, "platform", "darwin"),
                mock.patch.object(stress_test, "_darwin_child_exiting", return_value=False),
                mock.patch.object(stress_test, "_kernel_exit_witness", side_effect=[None, witness]),
            ):
                proc = FakePopen([None, None], returncode=code)
                reason, _ = stress_test._terminal_zero_sample(proc, FakeProcess([zero, last]), zero, None)
                self.assertEqual(reason, "terminal_zero_darwin_double_empty_task_gone_esrch" if expected else None)

    def test_darwin_inexit_during_adjacent_lookup(self):
        pid = 12345
        zero = SimpleNamespace(rss=0, vms=0)
        for adjacent, flag, expected in (
            (zero, True, "terminal_zero_darwin_empty_inexit"),
            (psutil.NoSuchProcess(pid), True, "terminal_zero_darwin_task_gone_inexit"),
            (psutil.NoSuchProcess(pid + 1), True, None),
            (psutil.AccessDenied(pid), True, None),
            (zero, False, None), (512, True, None), (0, True, None),
            (SimpleNamespace(rss=False, vms=0), True, None),
        ):
            with (
                self.subTest(adjacent=adjacent, flag=flag),
                mock.patch.object(sys, "platform", "darwin"),
                mock.patch.object(stress_test, "_darwin_child_exiting", side_effect=[False, flag]),
                mock.patch.object(stress_test, "_kernel_exit_witness", return_value=None),
            ):
                proc = FakePopen([None, 0])
                reason, _ = stress_test._terminal_zero_sample(
                    proc, FakeProcess([adjacent, zero]), zero, None)
                self.assertEqual(reason, expected)
                self.assertEqual(proc.waited, expected is not None)

    def test_darwin_double_empty_requires_terminal_status_and_reap(self):
        pid = 12345
        zero = SimpleNamespace(rss=0, vms=0)
        for status, witness, code, expected in (
            (psutil.STATUS_ZOMBIE, None, 0, "terminal_zero_darwin_empty_zombie"),
            (psutil.NoSuchProcess(pid), "darwin_esrch", 0, "terminal_zero_darwin_empty_gone_esrch"),
            (psutil.NoSuchProcess(pid + 1), "darwin_esrch", 0, None),
            (psutil.NoSuchProcess(pid), None, 0, None),
            (psutil.STATUS_RUNNING, "darwin_esrch", 0, None),
            (psutil.AccessDenied(pid), "darwin_esrch", 0, None),
            (psutil.STATUS_ZOMBIE, None, None, None),
        ):
            with (
                self.subTest(status=status, witness=witness, code=code),
                mock.patch.object(sys, "platform", "darwin"),
                mock.patch.object(stress_test, "_darwin_child_exiting", return_value=False),
                mock.patch.object(stress_test, "_kernel_exit_witness", side_effect=[None, witness]),
            ):
                proc = FakePopen([None, None], returncode=code)
                process = FakeProcess([zero, zero])
                process.status = mock.Mock(side_effect=[psutil.STATUS_RUNNING, status])
                reason, _ = stress_test._terminal_zero_sample(proc, process, zero, None)
                self.assertEqual(reason, expected)
                self.assertEqual(proc.waited, expected is not None or code is None)

    def test_darwin_adjacent_disappearance_requires_both_witnesses(self):
        pid = 12345
        zero = SimpleNamespace(rss=0, vms=0)
        for adjacent, kernel, accepted in (
            (psutil.NoSuchProcess(pid), "darwin_esrch", True),
            (psutil.NoSuchProcess(pid + 1), "darwin_esrch", False),
            (psutil.NoSuchProcess(pid), None, False),
            (psutil.AccessDenied(pid), "darwin_esrch", False),
            (zero, "darwin_esrch", False), (512, "darwin_esrch", False),
        ):
            with (
                self.subTest(adjacent=adjacent, kernel=kernel),
                mock.patch.object(sys, "platform", "darwin"),
                mock.patch.object(stress_test, "_darwin_child_exiting", return_value=False),
                mock.patch.object(stress_test, "_kernel_exit_witness", side_effect=[None, kernel]),
            ):
                proc = FakePopen([None, 0])
                reason, _ = stress_test._terminal_zero_sample(
                    proc, FakeProcess([adjacent, zero]), zero, None)
                self.assertEqual(reason, "terminal_zero_darwin_task_gone_esrch" if accepted else None)
                self.assertEqual(proc.waited, accepted)
        with mock.patch.object(stress_test.time, "sleep") as sleep:
            self.assertIsNone(stress_test._darwin_disappeared_task(FakeProcess([]), pid, 0))
            sleep.assert_not_called()

    @unittest.skipUnless(sys.platform == "darwin", "requires Darwin libproc")
    def test_darwin_native_exit_flag_before_reap(self):
        with subprocess.Popen([sys.executable, "-S", "-c", "import sys; sys.stdin.readline()"],
                              stdin=subprocess.PIPE) as proc:
            self.assertFalse(stress_test._darwin_child_exiting(proc.pid))
            proc.stdin.write(b"\n")
            proc.stdin.flush()
            deadline = time.monotonic() + 5
            while not stress_test._darwin_child_exiting(proc.pid):
                self.assertLess(time.monotonic(), deadline, "no kernel exit flag before reap")
                time.sleep(0.001)
            # Replay the stale running snapshot against a real unreaped PID.
            reason, detail = stress_test._terminal_zero_sample(
                proc, FakeProcess([], pid=proc.pid), SimpleNamespace(rss=0, vms=0), deadline)
            self.assertEqual((reason, detail), ("terminal_zero_darwin_inexit", ""))
            self.assertEqual(proc.returncode, 0)

    def test_running_zero_needs_kernel_exit_and_reap(self):
        zero = SimpleNamespace(rss=0, vms=0)
        for witness in ("linux_pf_exiting", None):
            with self.subTest(witness=witness):
                proc = FakePopen([None, None, None, 0])
                samples = [250, zero] if witness else [250, zero, 400]
                result, _ = self.run_fake(proc, FakeProcess(samples), witness=witness)
                self.assertEqual(result["overall_success"], bool(witness))
                self.assertEqual(result["rss_failed_sample_count"], int(not witness))
                self.assertEqual(result["peak_rss_bytes"], 250 if witness else 400)
                self.assertEqual(result["rss_exit_race_reasons"],
                                 {"terminal_zero_linux_pf_exiting": 1} if witness else {})
                self.assertEqual(proc.waited, bool(witness))

    def test_missing_child_requires_matching_pid_witness_and_reap(self):
        for pid, witness, expected in ((12345, "darwin_esrch", True),
                                       (999, "darwin_esrch", False), (12345, None, False)):
            with self.subTest(pid=pid, witness=witness):
                proc = FakePopen([None, None, None, 0])
                process = FakeProcess([250, psutil.NoSuchProcess(pid)])
                result, _ = self.run_fake(proc, process, witness=witness)
                self.assertEqual(result["overall_success"], expected)
                self.assertEqual(proc.waited, expected)
                self.assertEqual(result["peak_rss_bytes"], 250)
                if expected:
                    self.assertEqual(result["rss_exit_race_stage"], "memory_info")
                    self.assertEqual(result["rss_exit_race_reasons"],
                                     {"no_such_process_darwin_esrch": 1})
                else:
                    self.assertEqual(result["rss_failure_reasons"]["NoSuchProcess"]["stage"],
                                     "memory_info")
                    self.assertEqual(result["rss_measurement_status"], "partial")

    def test_witness_does_not_erase_failure_or_supply_missing_peak(self):
        for prior, code, status in (([], 0, "unavailable"), ([250], 7, "success"),
                                    ([250, psutil.AccessDenied(12345)], 0, "partial"),
                                    ([250, -1], 0, "partial"), ([250, 0], 0, "partial")):
            with self.subTest(prior=prior, code=code):
                proc = FakePopen([None] * (len(prior) + 2), returncode=code)
                process = FakeProcess(prior + [psutil.NoSuchProcess(proc.pid)])
                result, _ = self.run_fake(proc, process, witness="darwin_esrch")
                self.assertEqual(result["rss_exit_race_count"], 1)
                self.assertEqual(result["rss_measurement_status"], status)
                self.assertEqual(result["peak_rss_bytes"], 250 if prior else None)
                self.assertFalse(result["overall_success"])
                with self.assertRaises(RuntimeError):
                    stress_test._ensure_success(result)

    def test_witness_without_timely_reap_is_not_enough(self):
        proc = FakePopen([None, None, None, None, 0])
        with mock.patch.object(proc, "wait", side_effect=subprocess.TimeoutExpired("child", 0.25)):
            result, _ = self.run_fake(proc, FakeProcess([250, psutil.NoSuchProcess(proc.pid)]),
                                      witness="darwin_esrch")
        self.assertEqual(result["rss_measurement_status"], "partial")
        self.assertFalse(result["overall_success"])
        with mock.patch.object(stress_test.time, "monotonic", return_value=10), \
             mock.patch.object(proc, "wait") as wait:
            self.assertFalse(stress_test._reap_witnessed_child(proc, 10))
            wait.assert_not_called()
            stress_test._reap_witnessed_child(proc, 10.125)
            wait.assert_called_once_with(timeout=0.125)

    def test_repeated_real_exit_boundary(self):
        # Increase sampling density around exit on every runner. No retry on
        # failure, and no requirement that the scheduler produce a race.
        races = {}
        stages = {}
        valid = 0
        trials = 240 if sys.platform == "darwin" else 24
        for trial in range(trials):
            with self.subTest(trial=trial):
                result = stress_test._measure_with_psutil(
                    [sys.executable, "-S", "-c",
                     "import time; a=bytearray(4*1024**2); time.sleep(0.03); print('done')"],
                    0, timeout=5)
                self.assertTrue(result["overall_success"], _rss_diagnostic(result))
                self.assertEqual(result["stdout"], "done\n")
                self.assertEqual(result["stderr"], "")
                self.assertEqual(result["rss_failed_sample_count"], 0)
                self.assertGreater(result["peak_rss_bytes"], 0)
                valid += result["rss_valid_sample_count"]
                stage = result["rss_exit_race_stage"]
                if stage:
                    stages[stage] = stages.get(stage, 0) + 1
                for key, count in result["rss_exit_race_reasons"].items():
                    races[key] = races.get(key, 0) + count
        print("RSS_EXIT_BOUNDARY " + json.dumps({"trials": trials, "valid": valid,
                                                "exit_races": races, "stages": stages}), flush=True)

    @unittest.skipUnless(sys.platform.startswith("linux") and hasattr(os, "WNOWAIT"),
                         "Linux waitid WNOWAIT is required")
    def test_real_linux_terminal_zero_snapshot(self):
        # Hold the real child alive for one sample; then observe the same
        # exited child without reaping it inside the next memory_info call.
        # This deterministically reproduces the poll -> exit -> memory race.
        with (
            stress_test.tempfile.TemporaryFile(mode="w+t") as out,
            stress_test.tempfile.TemporaryFile(mode="w+t") as err,
        ):
            child = subprocess.Popen([sys.executable, "-c",
                                      "import sys; print('ready', flush=True); sys.stdin.read()"],
                                     stdin=subprocess.PIPE, stdout=out, stderr=err)
            real_memory_info = psutil.Process.memory_info
            samples = []
            def sample(process):
                if samples:
                    child.stdin.close()
                    limit = time.monotonic() + 5
                    while os.waitid(os.P_PID, child.pid, os.WEXITED | os.WNOWAIT | os.WNOHANG) is None:
                        if time.monotonic() >= limit:
                            raise TimeoutError("child did not reach terminal state")
                        time.sleep(0.005)
                    self.assertEqual(process.status(), psutil.STATUS_ZOMBIE)
                memory = real_memory_info(process)
                samples.append((memory.rss, memory.vms))
                return memory
            try:
                ready_limit = time.monotonic() + 5
                while b"ready" not in os.pread(out.fileno(), 64, 0):
                    if time.monotonic() >= ready_limit:
                        raise TimeoutError("child did not become ready")
                    time.sleep(0.005)
                with mock.patch.object(psutil.Process, "memory_info", autospec=True, side_effect=sample):
                    result = stress_test._sample_child(child, ["real-child"], 0.01,
                                                       time.monotonic() + 10, 10, out, err)
                self.assertGreater(samples[0][0], 0)
                self.assertEqual(samples[-1], (0, 0))
                self.assertEqual(result["rss_exit_race_reasons"], {"terminal_zero": 1})
                self.assertEqual(result["rss_failed_sample_count"], 0)
                self.assertTrue(result["overall_success"])
                print("RSS_TERMINAL_ZERO_PROBE " + json.dumps({
                    "samples_rss_vms": samples, "returncode": result["returncode"],
                    "exit_races": result["rss_exit_race_reasons"]}), flush=True)
            finally:
                if not child.stdin.closed:
                    child.stdin.close()
                stress_test._terminate_and_reap(child)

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
        self.assertFalse(proc.communicated)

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


# Real subprocess probes run in separate interpreter processes. An outer watchdog
# bounds each regression even if the RSS sampler stops draining output again.
_OUTPUT_CASES = (
    "no-output", "small-stdout", "small-stderr", "large-stdout",
    "large-stderr", "large-both", "utf8", "fast-exit", "nonzero-exit",
    "long-running", "timeout", "sampling-error", "output-error",
)


def _output_summary(value):
    encoded = value.encode("utf-8")
    return {"length_bytes": len(encoded), "sha256": hashlib.sha256(encoded).hexdigest(),
            "preview": value[:160]}


def _rss_diagnostic(result):
    return {key: _output_summary(value) if key in ("stdout", "stderr") else value
            for key, value in result.items()}


def _output_probe(case):
    large_out = "0123456789abcdef" * 65536
    large_err = "fedcba9876543210" * 65536
    expected_out, expected_err, exit_code = "", "", 0
    code = "import sys,time; "
    if case == "small-stdout":
        expected_out = "first\nsecond\n"
        code += "sys.stdout.write('first\\nsecond\\n'); "
    elif case == "small-stderr":
        expected_err = "warning\n"
        code += "sys.stderr.write('warning\\n'); "
    elif case == "large-stdout":
        expected_out = large_out
        code += "sys.stdout.write('0123456789abcdef'*65536); "
    elif case == "large-stderr":
        expected_err = large_err
        code += "sys.stderr.write('fedcba9876543210'*65536); "
    elif case == "large-both":
        expected_out, expected_err = large_out, large_err
        code += (
            "import threading; "
            "a=threading.Thread(target=sys.stdout.write,args=('0123456789abcdef'*65536,)); "
            "b=threading.Thread(target=sys.stderr.write,args=('fedcba9876543210'*65536,)); "
            "a.start(); b.start(); a.join(); b.join(); "
        )
    elif case == "utf8":
        expected_out, expected_err = "한글 출력\n✓", "오류 메시지\n"
        code += "sys.stdout.write('한글 출력\\n✓'); sys.stderr.write('오류 메시지\\n'); "
    elif case == "nonzero-exit":
        expected_out, expected_err, exit_code = "before exit", "error", 7
        code += "sys.stdout.write('before exit'); sys.stderr.write('error'); "
    elif case == "long-running":
        expected_out = "finished"
        code += "time.sleep(0.5); sys.stdout.write('finished'); "
    elif case in ("timeout", "sampling-error"):
        code += "time.sleep(3); "
    elif case == "output-error":
        code += "sys.stdout.write('output'); "
    code += "sys.stdout.flush(); sys.stderr.flush(); "
    if case != "fast-exit":
        code += "time.sleep(0.15); "
    code += f"sys.exit({exit_code})"

    real_popen = subprocess.Popen
    real_temporary = stress_test.tempfile.TemporaryFile
    children, streams = [], []
    threads_before = set(threading.enumerate())

    def tracked_popen(*args, **kwargs):
        child = real_popen(*args, **kwargs)
        children.append(child)
        return child

    def tracked_temporary(*args, **kwargs):
        stream = real_temporary(*args, **kwargs)
        streams.append(stream)
        return stream

    started = time.monotonic()
    command = [sys.executable, "-X", "utf8", "-c", code]
    result = None
    error = None
    with (
        mock.patch.object(stress_test.subprocess, "Popen", side_effect=tracked_popen),
        mock.patch.object(stress_test.tempfile, "TemporaryFile", side_effect=tracked_temporary),
    ):
        if case == "sampling-error":
            with mock.patch.object(stress_test.psutil, "Process", side_effect=lambda pid: FakeProcess([
                RuntimeError("injected sampling error")
            ], pid=pid)):
                try:
                    stress_test._measure_with_psutil(command, 0.01)
                except RuntimeError as exc:
                    error = str(exc)
            assert error == "injected sampling error", error
        elif case == "output-error":
            with mock.patch.object(stress_test, "_read_child_output", side_effect=OSError(
                "injected output read error"
            )):
                try:
                    stress_test._measure_with_psutil(command, 0.01)
                except OSError as exc:
                    error = str(exc)
            assert error == "injected output read error", error
        elif case == "timeout":
            try:
                stress_test._measure_with_psutil(command, 0.01, timeout=0.2)
            except subprocess.TimeoutExpired as exc:
                assert exc.timeout == 0.2, exc
                error = type(exc).__name__
            assert error == "TimeoutExpired", error
        else:
            result = stress_test._measure_with_psutil(command, 0.01)
            diagnostic = _rss_diagnostic(result)
            assert result["stdout"] == expected_out, (case, diagnostic, _output_summary(expected_out))
            assert result["stderr"] == expected_err, (case, diagnostic, _output_summary(expected_err))
            assert result["returncode"] == exit_code, diagnostic
            assert result["process_success"] == (exit_code == 0), diagnostic
            assert result["rss_failed_sample_count"] == 0, diagnostic
            if case == "fast-exit":
                assert result["rss_measurement_status"] in ("success", "unavailable"), diagnostic
            else:
                assert result["rss_measurement_success"], diagnostic
                assert result["peak_rss_bytes"] > 0, diagnostic
                assert result["rss_valid_sample_count"] >= 1, diagnostic
            if case == "long-running":
                assert result["rss_valid_sample_count"] >= 2, diagnostic

    assert len(children) == 1, children
    assert children[0].poll() is not None, "child was not reaped"
    assert children[0].wait(timeout=1) == children[0].returncode
    assert len(streams) == 2 and all(stream.closed for stream in streams), "open output file"
    for stream in streams:
        if isinstance(stream.name, (str, bytes)):
            assert not pathlib.Path(stream.name).exists(), stream.name
    assert set(threading.enumerate()) == threads_before, "leaked output thread"
    report = {
        "case": case,
        "expected_stdout_bytes": len(expected_out.encode("utf-8")) if result else None,
        "expected_stderr_bytes": len(expected_err.encode("utf-8")) if result else None,
        "stdout_bytes": len(result["stdout"].encode("utf-8")) if result else None,
        "stderr_bytes": len(result["stderr"].encode("utf-8")) if result else None,
        "returncode": children[0].returncode,
        "seconds": round(time.monotonic() - started, 4),
        "rss_status": result["rss_measurement_status"] if result else "exception",
        "rss_samples": result["rss_valid_sample_count"] if result else None,
        "rss_diagnostic": _rss_diagnostic(result) if result else None,
        "error": error,
        "child_reaped": True,
        "files_closed": True,
        "threads_unchanged": True,
    }
    print(json.dumps(report), flush=True)


class StressTestOutputTests(unittest.TestCase):
    def run_probe(self, case):
        completed = subprocess.run(
            [sys.executable, "-X", "utf8", str(pathlib.Path(__file__).resolve()),
             "--output-probe", case],
            capture_output=True, encoding="utf-8", timeout=20,
        )
        self.assertEqual(completed.returncode, 0, completed.stderr)
        report = json.loads(completed.stdout)
        self.assertEqual(report["case"], case)
        self.assertTrue(report["child_reaped"])
        self.assertTrue(report["files_closed"])
        self.assertTrue(report["threads_unchanged"])
        print("RSS_OUTPUT_PROBE " + json.dumps(report), flush=True)

    def test_real_output_and_cleanup_with_independent_watchdog(self):
        for case in _OUTPUT_CASES:
            with self.subTest(case=case):
                self.run_probe(case)

    def test_repeated_large_output_cleanup(self):
        for case in ("large-both", "large-stderr", "long-running", "utf8"):
            for repetition in range(3):
                with self.subTest(case=case, repetition=repetition):
                    self.run_probe(case)

    def test_failure_diagnostics_are_bounded_but_keep_hash_and_length(self):
        output = "0123456789abcdef" * 65536
        diagnostic = _rss_diagnostic({"stdout": output, "stderr": output,
                                      "rss_failed_sample_count": 1, "peak_rss_bytes": 4096})
        self.assertEqual(diagnostic["stdout"]["length_bytes"], 1048576)
        self.assertEqual(diagnostic["stderr"]["sha256"], hashlib.sha256(output.encode()).hexdigest())
        self.assertEqual(diagnostic["rss_failed_sample_count"], 1)
        self.assertLess(len(json.dumps(diagnostic)), 1024)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--output-probe":
        _output_probe(sys.argv[2])
    else:
        unittest.main()
