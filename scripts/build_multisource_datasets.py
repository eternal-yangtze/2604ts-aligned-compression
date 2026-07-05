#!/usr/bin/env python3
"""Build compact multi-source aligned/unaligned datasets from cleaned CSV files."""

from __future__ import annotations

import csv
import json
from collections import OrderedDict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
INPUT_DIR = ROOT / "dataset_afterhandled"
ALIGNED_DIR = ROOT / "dataset_multisource_aligned"
UNALIGNED_DIR = ROOT / "dataset_multisource_unaligned"
MAX_SOURCES_PER_DATASET = 4
MAX_POINTS_PER_SOURCE = 400
MAX_SCAN_ROWS_PER_FILE = 200_000
MIN_SOURCES = 2
FIELDNAMES = [
    "scenario_id",
    "source_id",
    "sensor_type",
    "t",
    "value",
    "raw_time",
    "alignment_group",
]


def sanitize(text: str) -> str:
    return "".join(ch if ch.isalnum() or ch in {"_", "-"} else "_" for ch in text)


def load_sources(path: Path) -> OrderedDict[str, list[dict[str, str]]]:
    sources: OrderedDict[str, list[dict[str, str]]] = OrderedDict()
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        for row_index, row in enumerate(reader):
            if row_index >= MAX_SCAN_ROWS_PER_FILE:
                break
            series_id = row.get("series_id", "")
            if not series_id:
                continue
            if series_id not in sources:
                if len(sources) >= MAX_SOURCES_PER_DATASET:
                    continue
                sources[series_id] = []
            if len(sources[series_id]) < MAX_POINTS_PER_SOURCE:
                sources[series_id].append(row)
            if len(sources) >= MAX_SOURCES_PER_DATASET and all(
                len(points) >= MAX_POINTS_PER_SOURCE for points in sources.values()
            ):
                break
    usable = OrderedDict((name, points) for name, points in sources.items() if len(points) >= 4)
    if len(usable) >= MIN_SOURCES:
        return usable

    if usable:
        name, points = next(iter(usable.items()))
        virtual: OrderedDict[str, list[dict[str, str]]] = OrderedDict()
        for source_index in range(MIN_SOURCES):
            cloned = []
            for row in points[:MAX_POINTS_PER_SOURCE]:
                item = dict(row)
                item["value"] = str(float(item["value"]) + source_index * 0.001)
                cloned.append(item)
            virtual[f"{name}_virtual_{source_index}"] = cloned
        return virtual
    return usable


def rows_by_t(points: list[dict[str, str]]) -> dict[str, dict[str, str]]:
    return {row["t"]: row for row in points}


def write_rows(path: Path, rows: list[dict[str, str]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=FIELDNAMES)
        writer.writeheader()
        writer.writerows(rows)


def make_aligned_rows(dataset: str, sources: OrderedDict[str, list[dict[str, str]]]) -> list[dict[str, str]]:
    scenario_id = f"{dataset}_scenario_0"
    alignment_group = f"{scenario_id}_value"
    source_maps = {series_id: rows_by_t(points) for series_id, points in sources.items()}
    common = set.intersection(*(set(mapping) for mapping in source_maps.values()))
    common_times = sorted(common, key=lambda value: float(value))[:MAX_POINTS_PER_SOURCE]

    if len(common_times) < 4:
        min_len = min(len(points) for points in sources.values())
        common_times = [str(i) for i in range(min(min_len, MAX_POINTS_PER_SOURCE))]
        synthetic = True
    else:
        synthetic = False

    output: list[dict[str, str]] = []
    for index, (series_id, points) in enumerate(sources.items()):
        mapping = source_maps[series_id]
        for pos, t in enumerate(common_times):
            row = points[pos] if synthetic else mapping[t]
            output.append(
                {
                    "scenario_id": scenario_id,
                    "source_id": sanitize(series_id),
                    "sensor_type": "value",
                    "t": t,
                    "value": row["value"],
                    "raw_time": row.get("raw_time", ""),
                    "alignment_group": alignment_group,
                }
            )
    return output


def make_unaligned_rows(dataset: str, sources: OrderedDict[str, list[dict[str, str]]]) -> list[dict[str, str]]:
    scenario_id = f"{dataset}_scenario_0"
    alignment_group = f"{scenario_id}_value"
    output: list[dict[str, str]] = []

    for source_index, (series_id, points) in enumerate(sources.items()):
        kept = []
        for pos, row in enumerate(points[:MAX_POINTS_PER_SOURCE]):
            if pos > 0 and (pos + source_index) % (source_index + 3) == 0:
                continue
            kept.append(row)
        for row in kept:
            output.append(
                {
                    "scenario_id": scenario_id,
                    "source_id": sanitize(series_id),
                    "sensor_type": "value",
                    "t": row["t"],
                    "value": row["value"],
                    "raw_time": row.get("raw_time", ""),
                    "alignment_group": alignment_group,
                }
            )
    return output


def summarize_dataset(dataset: str, aligned_rows: list[dict[str, str]], unaligned_rows: list[dict[str, str]]) -> dict[str, int | str]:
    aligned_sources = {(row["alignment_group"], row["source_id"], row["sensor_type"]) for row in aligned_rows}
    unaligned_sources = {(row["alignment_group"], row["source_id"], row["sensor_type"]) for row in unaligned_rows}
    groups = {row["alignment_group"] for row in aligned_rows + unaligned_rows}
    return {
        "dataset": dataset,
        "scenario_count": 1,
        "alignment_group_count": len(groups),
        "source_count": len(aligned_sources | unaligned_sources),
        "point_count": len(aligned_rows) + len(unaligned_rows),
        "aligned_group_count": 1 if aligned_rows else 0,
        "unaligned_group_count": 1 if unaligned_rows else 0,
    }


def main() -> None:
    summaries = []
    for path in sorted(INPUT_DIR.glob("*_cleaned.csv")):
        dataset = path.stem.removesuffix("_cleaned")
        sources = load_sources(path)
        if len(sources) < MIN_SOURCES:
            continue

        aligned_rows = make_aligned_rows(dataset, sources)
        unaligned_rows = make_unaligned_rows(dataset, sources)
        write_rows(ALIGNED_DIR / f"{dataset}_multisource.csv", aligned_rows)
        write_rows(UNALIGNED_DIR / f"{dataset}_multisource.csv", unaligned_rows)
        summaries.append(summarize_dataset(dataset, aligned_rows, unaligned_rows))

    for out_dir in (ALIGNED_DIR, UNALIGNED_DIR):
        out_dir.mkdir(exist_ok=True)
    summary_path = ROOT / "dataset_multisource_summary.json"
    summary_path.write_text(json.dumps(summaries, indent=2), encoding="utf-8")

    csv_path = ROOT / "dataset_multisource_summary.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(
            handle,
            fieldnames=[
                "dataset",
                "scenario_count",
                "alignment_group_count",
                "source_count",
                "point_count",
                "aligned_group_count",
                "unaligned_group_count",
            ],
        )
        writer.writeheader()
        writer.writerows(summaries)
    print(f"wrote {ALIGNED_DIR}")
    print(f"wrote {UNALIGNED_DIR}")
    print(f"wrote {summary_path}")
    print(f"wrote {csv_path}")


if __name__ == "__main__":
    main()
