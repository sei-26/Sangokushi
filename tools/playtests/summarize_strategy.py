"""Summarize opt-in local playtests without mixing QA samples into normal ones."""
from __future__ import annotations
import argparse
import json
import math
import statistics
from pathlib import Path


def _median(records: list[dict], key: str) -> str:
    values = [r.get(key) for r in records]
    values = [v for v in values if type(v) in (int, float) and math.isfinite(v) and v >= 0]
    return f"{statistics.median(values):.1f}秒（{len(values)}件）" if values else "未記録"


def build_report(records: list[dict]) -> str:
    normal = [r for r in records if r.get("synthetic_test") is False]
    synthetic = [r for r in records if r.get("synthetic_test") is True]
    unknown = len(records) - len(normal) - len(synthetic)
    lines = ["# 任意の試遊記録", "", f"通常記録：{len(normal)}件／自動検証：{len(synthetic)}件／区別不能：{unknown}件", "",
             "以下は通常記録だけの集計。操作した人数や初見かどうかは、この記録だけでは確定しない。", ""]
    if not normal:
        return "\n".join(lines + ["通常記録はまだない。自動検証を人の理解度や面白さの評価には使わない。", ""])
    lines += [f"- 最初の戦法まで：{_median(normal, 'first_tactic_seconds')}",
              f"- 最初の勝利まで：{_median(normal, 'first_victory_seconds')}", "",
              "時刻は記録開始からの経過時間。上記は中央値で、未到達の記録を0秒として扱わない。", "",
              "| ふり返り | できた | 迷った | 未回答 |", "| --- | ---: | ---: | ---: |"]
    for key, title in (("goal_understood", "目的が分かった"), ("choice_owned", "自分で策を選べた"), ("result_understood", "一手の結果が伝わった")):
        answers = [r.get("feedback", {}).get(key) if isinstance(r.get("feedback"), dict) else None for r in normal]
        yes = sum(type(a) is int and a == 1 for a in answers)
        unsure = sum(type(a) is int and a == 0 for a in answers)
        lines.append(f"| {title} | {yes} | {unsure} | {len(answers) - yes - unsure} |")
    lines += ["", "未回答や記録の終了を、理解できなかった証拠にはしない。面白さの合否を自動判定せず、感想と迷った箇所を合わせて改善に使う。", ""]
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", type=Path, help="Playtests folder or explicit JSON files")
    parser.add_argument("--output", type=Path, help="Write UTF-8 Markdown here; otherwise print")
    args = parser.parse_args()
    files: set[Path] = set()
    for path in args.paths:
        if not path.exists():
            parser.error(f"Path does not exist: {path}")
        files.update(path.glob("*.json") if path.is_dir() else [path])
    records = []
    invalid = 0
    for path in sorted(files):
        try:
            value = json.loads(path.read_text(encoding="utf-8-sig"))
            if not isinstance(value, dict):
                raise ValueError("Expected an object")
            records.append(value)
        except (ValueError, OSError):
            invalid += 1
    report = build_report(records)
    if invalid:
        report += f"\n読めなかった記録：{invalid}件。集計から除外。\n"
    if args.output:
        args.output.write_text(report, encoding="utf-8")
    else:
        print(report)


if __name__ == "__main__":
    main()
