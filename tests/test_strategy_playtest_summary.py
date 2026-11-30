import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("strategy_summary", Path(__file__).resolve().parents[1] / "tools/playtests/summarize_strategy.py")
summary = importlib.util.module_from_spec(spec)
spec.loader.exec_module(summary)


class StrategySummaryTests(unittest.TestCase):
    def test_qa_and_unknown_are_never_counted_as_normal_feedback(self):
        report = summary.build_report([
            {"synthetic_test": True, "first_tactic_seconds": 1, "feedback": {"goal_understood": 1}},
            {"feedback": {"goal_understood": 1}},
        ])
        self.assertIn("通常記録：0件", report)
        self.assertIn("自動検証：1件", report)
        self.assertIn("区別不能：1件", report)
        self.assertIn("通常記録はまだない", report)

    def test_missing_answers_and_unreached_events_are_not_failures_or_zero_times(self):
        report = summary.build_report([
            {"synthetic_test": False, "first_tactic_seconds": 30, "first_victory_seconds": -1,
             "feedback": {"goal_understood": 1, "choice_owned": 0, "result_understood": True}},
            {"synthetic_test": False, "first_tactic_seconds": 90, "feedback": {}},
            {"synthetic_test": True, "first_tactic_seconds": 0},
        ])
        self.assertIn("60.0秒（2件）", report)
        self.assertIn("最初の勝利まで：未記録", report)
        self.assertIn("| 目的が分かった | 1 | 0 | 1 |", report)
        self.assertIn("| 自分で策を選べた | 0 | 1 | 1 |", report)
        self.assertIn("| 一手の結果が伝わった | 0 | 0 | 2 |", report)


if __name__ == "__main__":
    unittest.main()
