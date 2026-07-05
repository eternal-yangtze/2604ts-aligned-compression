#!/usr/bin/env python3
"""Summarize multi-source benchmark result CSV files."""

from __future__ import annotations

import csv
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RESULT_DIR = ROOT / "results_multisource"
OUT = RESULT_DIR / "summary_by_alignment.csv"


def as_float(value: str) -> float:
    try:
        return float(value)
    except (TypeError, ValueError):
        return 0.0


def avg(values: list[float]) -> float:
    return sum(values) / len(values) if values else 0.0


def main() -> None:
    rows: list[dict[str, str]] = []
    for path in RESULT_DIR.glob("*.csv"):
        if path.name == OUT.name:
            continue
        with path.open(newline="", encoding="utf-8") as handle:
            for row in csv.DictReader(handle):
                row["dataset"] = row.get("scenario_id", row.get("dataset_name", "")).split("_scenario_")[0]
                row["method"] = path.stem
                rows.append(row)

    groups: dict[tuple[str, str, str], list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        groups[(row["dataset"], row["method"], row.get("alignment_strategy", "none"))].append(row)

    summary = []
    for (dataset, method, strategy), items in sorted(groups.items()):
        alignment_groups = {row.get("alignment_group", "") for row in items}
        sources = {(row.get("alignment_group", ""), row.get("source_id", ""), row.get("sensor_type", "")) for row in items}
        summary.append(
            {
                "dataset": dataset,
                "method": method,
                "alignment_strategy": strategy,
                "group_count": len(alignment_groups),
                "source_count": len(sources),
                "avg_shared_grid_ratio_before": f"{avg([as_float(r.get('shared_grid_ratio_before', '0')) for r in items]):.6g}",
                "avg_shared_grid_ratio_after": f"{avg([as_float(r.get('shared_grid_ratio_after', '0')) for r in items]):.6g}",
                "avg_alignment_error_bound": f"{avg([as_float(r.get('avg_alignment_error_bound', '0')) for r in items]):.6g}",
                "avg_compression_ratio": f"{avg([as_float(r.get('logical_compression_ratio', '0')) for r in items]):.6g}",
                "avg_speedup": f"{avg([as_float(r.get('cold_query_speedup', '0')) for r in items]):.6g}",
                "avg_mae": f"{avg([as_float(r.get('mean_absolute_error', '0')) for r in items]):.6g}",
                "avg_error_bound": f"{avg([as_float(r.get('avg_total_error_bound', '0')) for r in items]):.6g}",
            }
        )

    RESULT_DIR.mkdir(exist_ok=True)
    with OUT.open("w", newline="", encoding="utf-8") as handle:
        if summary:
            writer = csv.DictWriter(handle, fieldnames=list(summary[0]))
            writer.writeheader()
            writer.writerows(summary)
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
