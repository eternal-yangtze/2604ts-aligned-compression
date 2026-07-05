#!/usr/bin/env python3
"""Summarize ts_compress CSV outputs by eps and query type."""

from __future__ import annotations

import csv
import math
import sys
from collections import defaultdict
from pathlib import Path


NUMERIC_FIELDS = [
    "raw_points",
    "segment_count",
    "compression_ratio",
    "mean_absolute_error",
    "max_absolute_error",
    "mean_relative_error",
    "max_relative_error",
    "raw_query_time_ms",
    "compressed_query_time_ms",
    "hot_segment_count",
    "cold_segment_count",
    "cold_merge_ratio",
    "cold_logical_compression_ratio",
    "cold_memory_compression_ratio",
    "cold_avg_mean_absolute_error",
    "cold_avg_max_absolute_error",
    "cold_avg_plato_upper_bound",
    "cold_query_speedup",
]


def finite_float(value: str) -> float | None:
    try:
        parsed = float(value)
    except (TypeError, ValueError):
        return None
    return parsed if math.isfinite(parsed) else None


def avg(rows: list[dict[str, str]], field: str) -> float:
    values = [finite_float(row.get(field, "")) for row in rows]
    clean = [value for value in values if value is not None]
    return sum(clean) / len(clean) if clean else 0.0


def read_rows(results_dir: Path) -> tuple[list[dict[str, str]], int]:
    rows: list[dict[str, str]] = []
    skipped = 0
    for path in sorted(results_dir.glob("*.csv")):
        if path.name in {"summary_by_eps.csv", "paper_table.csv", "cold_table.csv"}:
            continue
        with path.open(newline="", encoding="utf-8") as handle:
            for row in csv.DictReader(handle):
                required = ["eps", "query_type", "raw_points", "segment_count"]
                if any(finite_float(row.get(field, "")) is None for field in required if field != "query_type"):
                    skipped += 1
                    continue
                rows.append(row)
    return rows, skipped


def write_csv(path: Path, rows: list[dict[str, str]], fields: list[str]) -> None:
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)


def main() -> int:
    results_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("results_paper")
    rows, skipped = read_rows(results_dir)
    if not rows:
        print(f"no result rows found in {results_dir}", file=sys.stderr)
        return 1

    groups: dict[tuple[str, str], list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        groups[(row["eps"], row["query_type"])].append(row)

    summary = []
    for (eps, query_type), items in sorted(groups.items()):
        raw_ms = avg(items, "raw_query_time_ms")
        compressed_ms = avg(items, "compressed_query_time_ms")
        out = {"eps": eps, "query_type": query_type}
        for field in NUMERIC_FIELDS:
            out[f"avg_{field}"] = f"{avg(items, field):.12g}"
        out["speedup"] = f"{raw_ms / max(compressed_ms, 1e-12):.12g}"
        out["skipped_rows"] = str(skipped)
        summary.append(out)

    fields = list(summary[0])
    write_csv(results_dir / "summary_by_eps.csv", summary, fields)

    paper_fields = [
        "eps",
        "avg_segment_count",
        "compression_ratio",
        "avg_mean_absolute_error",
        "avg_max_absolute_error",
        "avg_plato_upper_bound",
        "speedup",
        "skipped_rows",
    ]
    paper_rows = []
    for row in summary:
        paper_rows.append(
            {
                "eps": row["eps"],
                "avg_segment_count": row["avg_segment_count"],
                "compression_ratio": row["avg_compression_ratio"],
                "avg_mean_absolute_error": row["avg_mean_absolute_error"],
                "avg_max_absolute_error": row["avg_max_absolute_error"],
                "avg_plato_upper_bound": row.get("avg_cold_avg_plato_upper_bound", "0"),
                "speedup": row["speedup"],
                "skipped_rows": row["skipped_rows"],
            }
        )
    write_csv(results_dir / "paper_table.csv", paper_rows, paper_fields)

    cold_fields = paper_fields + ["avg_cold_merge_ratio", "avg_cold_logical_compression_ratio"]
    cold_rows = []
    for paper, row in zip(paper_rows, summary):
        merged = dict(paper)
        merged["avg_cold_merge_ratio"] = row.get("avg_cold_merge_ratio", "0")
        merged["avg_cold_logical_compression_ratio"] = row.get("avg_cold_logical_compression_ratio", "0")
        cold_rows.append(merged)
    write_csv(results_dir / "cold_table.csv", cold_rows, cold_fields)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
