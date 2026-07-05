#!/usr/bin/env python3

import csv
import subprocess
import sys
import tempfile
from pathlib import Path


def main() -> int:
    repo_root = Path(__file__).resolve().parents[2]
    script = repo_root / "scripts" / "summarize_results.py"

    with tempfile.TemporaryDirectory() as tmp:
        results_dir = Path(tmp)
        input_file = results_dir / "results_eps_0p01.csv"
        with input_file.open("w", newline="", encoding="utf-8") as handle:
            writer = csv.writer(handle)
            writer.writerow(
                [
                    "dataset_name",
                    "series_id",
                    "eps",
                    "raw_points",
                    "segment_count",
                    "compression_ratio",
                    "query_type",
                    "query_count",
                    "mean_absolute_error",
                    "max_absolute_error",
                    "mean_relative_error",
                    "max_relative_error",
                    "raw_query_time_ms",
                    "compressed_query_time_ms",
                    "cold_eps",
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
            )
            writer.writerow(["toy", "s1", "0.01", "100", "10", "2.5", "point_query", "5", "0.1", "0.3", "0.01", "0.02", "4.0", "2.0", "0.02", "14", "10", "1.4", "2.5", "1.1", "0.1", "0.3", "0.05", "2.0"])
            writer.writerow(["toy", "s2", "0.01", "200", "20", "2.0", "point_query", "5", "0.2", "0.4", "0.02", "0.03", "6.0", "3.0", "0.02", "28", "20", "1.4", "2.0", "1.0", "0.2", "0.4", "0.06", "2.0"])
            writer.writerow(["bad", "s3", "0.01", "nan", "20", "2.0", "point_query", "5", "0.2", "0.4", "0.02", "0.03", "6.0", "3.0", "0.02", "28", "20", "1.4", "2.0", "1.0", "0.2", "0.4", "0.06", "2.0"])

        completed = subprocess.run([sys.executable, str(script), str(results_dir)], check=False)
        if completed.returncode != 0:
            return completed.returncode

        output_file = results_dir / "summary_by_eps.csv"
        if not output_file.exists():
            print("summary_by_eps.csv was not created", file=sys.stderr)
            return 1
        paper_file = results_dir / "paper_table.csv"
        if not paper_file.exists():
            print("paper_table.csv was not created", file=sys.stderr)
            return 1
        cold_file = results_dir / "cold_table.csv"
        if not cold_file.exists():
            print("cold_table.csv was not created", file=sys.stderr)
            return 1

        with output_file.open("r", newline="", encoding="utf-8") as handle:
            rows = list(csv.DictReader(handle))

        if len(rows) != 1:
            print(f"expected 1 summary row, got {len(rows)}", file=sys.stderr)
            return 1

        row = rows[0]
        if "skipped_rows" not in row:
            print("skipped_rows field missing", file=sys.stderr)
            return 1

        speedup = float(row["speedup"])
        expected_speedup = 5.0 / 2.5
        if abs(speedup - expected_speedup) > 1e-9:
            print(f"bad speedup: {speedup}", file=sys.stderr)
            return 1

        if row["skipped_rows"] != "1":
            print(f"bad skipped_rows: {row['skipped_rows']}", file=sys.stderr)
            return 1

        with paper_file.open("r", newline="", encoding="utf-8") as handle:
            paper_rows = list(csv.DictReader(handle))
        expected_columns = [
            "eps",
            "avg_segment_count",
            "compression_ratio",
            "avg_mean_absolute_error",
            "avg_max_absolute_error",
            "avg_plato_upper_bound",
            "speedup",
            "skipped_rows",
        ]
        if paper_rows[0].keys() != set(expected_columns):
            print(f"bad paper columns: {paper_rows[0].keys()}", file=sys.stderr)
            return 1

        with cold_file.open("r", newline="", encoding="utf-8") as handle:
            cold_rows = list(csv.DictReader(handle))
        if "avg_cold_merge_ratio" not in cold_rows[0]:
            print("cold table missing avg_cold_merge_ratio", file=sys.stderr)
            return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
