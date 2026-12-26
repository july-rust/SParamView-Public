"""Regression checks for English GitHub metadata and localized documentation."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from check_repository_titles import warnings


class RepositoryTitles(unittest.TestCase):
    def test_english_title_with_localized_body(self):
        pr = {"title": "[041] Update the user guide", "body": "\ud55c\uad6d\uc5b4"}
        self.assertEqual(list(warnings({"pull_request": pr})), [])

    def test_mixed_title_warns_without_echoing_input(self):
        title = "[041] Update \ud14c\ub9c8"
        result = list(warnings({"pull_request": {"title": title}}))
        self.assertEqual(len(result), 1)
        self.assertNotIn(title, result[0])

    def test_commit_subject_only(self):
        message = "Refresh guides (#238)\n\n\ud55c\uad6d\uc5b4"
        self.assertEqual(list(warnings({"head_commit": {"message": message}})), [])
        self.assertEqual(len(list(warnings({"head_commit": {"message": "\ud55c\uad6d\uc5b4"}}))), 1)

    def test_events_without_a_title(self):
        for event in ({}, {"head_commit": None}):
            self.assertEqual(list(warnings(event)), [])


if __name__ == "__main__":
    unittest.main()
