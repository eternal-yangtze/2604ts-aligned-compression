#!/usr/bin/env python3
"""Validate the Scheme A multi-source pre-compression alignment pipeline."""

from __future__ import annotations

import csv
import math
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ALIGNED_DIR = ROOT / "dataset_multisource_aligned"
UNALIGNED_DIR = ROOT / "dataset_multisource_unaligned"
RESULT_DIR = ROOT / "results_multisource"
VALIDATION_DIR = RESULT_DIR / "validation"

REQUIRED_SCHEMA = [
    "scenario_id",
    "source_id",
    "sensor_type",
    "t",
    "value",
    "raw_time",
    "alignment_group",
]
REQUIRED_QUERY_TYPES = {"point_query", "range_sum", "range_avg"}


def fail(message: str) -> None:
    raise RuntimeError(message)


def as_float(value: str) -> float:
    try:
        parsed = float(value)
    except (TypeError, ValueError):
        return 0.0
    return parsed if math.isfinite(parsed) else 0.0


def as_bool(value: str) -> bool:
    return value in {"1", "true", "True", "TRUE"}


def avg(values: list[float]) -> float:
    return sum(values) / len(values) if values else 0.0


def dataset_name(path: Path) -> str:
    return path.stem.removesuffix("_multisource")


def read_dataset_csv(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames is None:
            fail(f"{path} is empty or has no header")
        missing = [name for name in REQUIRED_SCHEMA if name not in reader.fieldnames]
        if missing:
            fail(f"{path} missing required columns: {missing}")
        rows = list(reader)
    if not rows:
        fail(f"{path} has no data rows")
    return rows


def source_key(row: dict[str, str]) -> tuple[str, str, str, str]:
    return (row["alignment_group"], row["source_id"], row["sensor_type"], row["scenario_id"])


def source_is_clean(timestamps: list[float]) -> bool:
    if len(timestamps) != len(set(timestamps)):
        return False
    return all(timestamps[i] < timestamps[i + 1] for i in range(len(timestamps) - 1))


def group_report(dataset: str, rows: list[dict[str, str]], expected_aligned: bool) -> list[dict[str, str]]:
    groups: dict[str, list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        groups[row["alignment_group"]].append(row)

    reports: list[dict[str, str]] = []
    for alignment_group, items in sorted(groups.items()):
        by_source: dict[tuple[str, str], list[float]] = defaultdict(list)
        for row in items:
            by_source[(row["source_id"], row["sensor_type"])].append(as_float(row["t"]))

        timestamp_sets = []
        clean = True
        per_source_counts = {}
        for key, timestamps in sorted(by_source.items()):
            ordered = timestamps
            clean = clean and source_is_clean(ordered)
            timestamp_set = set(ordered)
            timestamp_sets.append(timestamp_set)
            per_source_counts[f"{key[0]}/{key[1]}"] = len(timestamp_set)

        if not timestamp_sets:
            fail(f"{dataset} {alignment_group} has no sources")
        intersection = set.intersection(*timestamp_sets)
        union = set.union(*timestamp_sets)
        is_group_aligned = all(timestamps == timestamp_sets[0] for timestamps in timestamp_sets)
        ratio = len(intersection) / len(union) if union else 1.0

        if expected_aligned:
            if not is_group_aligned or ratio != 1.0 or len(intersection) != len(union):
                fail(f"aligned dataset {dataset} group {alignment_group} is not aligned")
        else:
            if not clean:
                fail(f"unaligned dataset {dataset} group {alignment_group} contains dirty source timestamps")
            if is_group_aligned or ratio >= 1.0:
                fail(f"unaligned dataset {dataset} group {alignment_group} is actually aligned")

        reports.append(
            {
                "dataset": dataset,
                "alignment_group": alignment_group,
                "source_count": str(len(by_source)),
                "per_source_point_count": ";".join(f"{name}:{count}" for name, count in sorted(per_source_counts.items())),
                "intersection_timestamp_count": str(len(intersection)),
                "union_timestamp_count": str(len(union)),
                "shared_grid_ratio": f"{ratio:.12g}",
                "is_group_aligned": "1" if is_group_aligned else "0",
                "is_each_source_clean": "1" if clean else "0",
                "dataset_kind": "aligned" if expected_aligned else "unaligned",
            }
        )
    return reports


def validate_datasets() -> tuple[list[dict[str, str]], list[dict[str, str]]]:
    schema_rows: list[dict[str, str]] = []
    group_rows: list[dict[str, str]] = []
    for directory, expected_aligned in [(ALIGNED_DIR, True), (UNALIGNED_DIR, False)]:
        if not directory.exists():
            fail(f"missing dataset directory: {directory}")
        files = sorted(directory.glob("*.csv"))
        if not files:
            fail(f"no csv files found in {directory}")
        for path in files:
            rows = read_dataset_csv(path)
            dataset = dataset_name(path)
            schema_rows.append(
                {
                    "dataset": dataset,
                    "file": str(path.relative_to(ROOT)),
                    "row_count": str(len(rows)),
                    "scenario_count": str(len({row["scenario_id"] for row in rows})),
                    "alignment_group_count": str(len({row["alignment_group"] for row in rows})),
                    "source_count": str(len({(row["alignment_group"], row["source_id"], row["sensor_type"]) for row in rows})),
                    "sensor_type_count": str(len({row["sensor_type"] for row in rows})),
                    "dataset_kind": "aligned" if expected_aligned else "unaligned",
                }
            )
            group_rows.extend(group_report(dataset, rows, expected_aligned))
    return schema_rows, group_rows


def read_result_csv(path: Path) -> list[dict[str, str]]:
    if not path.exists():
        fail(f"missing benchmark result: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    if not rows:
        fail(f"result file has no rows: {path}")
    return rows


def validate_alignment_effect() -> list[dict[str, str]]:
    files = [
        ("aligned_none", RESULT_DIR / "aligned_none.csv"),
        ("unaligned_plato", RESULT_DIR / "unaligned_plato.csv"),
    ]
    output: list[dict[str, str]] = []
    for method, path in files:
        rows = read_result_csv(path)
        groups = {(row["scenario_id"], row["alignment_group"]) for row in rows}
        before = [as_float(row["shared_grid_ratio_before"]) for row in rows]
        after = [as_float(row["shared_grid_ratio_after"]) for row in rows]
        bounds = [as_float(row["group_alignment_error_bound"]) for row in rows]
        strategies = {row["alignment_strategy"] for row in rows}
        grids = {row["alignment_grid"] for row in rows}

        if method == "aligned_none":
            if strategies != {"none"}:
                fail("aligned_none.csv must use alignment_strategy=none")
            if any(value != 1.0 for value in before + after):
                fail("aligned_none.csv must keep shared_grid_ratio at 1")
        else:
            if strategies != {"plato"}:
                fail("unaligned_plato.csv must use alignment_strategy=plato")
            if grids != {"union"}:
                fail("unaligned_plato.csv must use alignment_grid=union")
            if not any(value < 1.0 for value in before):
                fail("unaligned_plato.csv must contain groups with shared_grid_ratio_before < 1")
            if any(value != 1.0 for value in after):
                fail("unaligned_plato.csv must align groups to shared_grid_ratio_after == 1")
            if any(as_bool(row["is_group_aligned_before"]) for row in rows):
                fail("unaligned_plato.csv should report is_group_aligned_before=false")
            if any(not as_bool(row["is_group_aligned_after"]) for row in rows):
                fail("unaligned_plato.csv should report is_group_aligned_after=true")
            if any(bound < 0 for bound in bounds):
                fail("unaligned_plato.csv contains negative group alignment bounds")

        output.append(
            {
                "method": method,
                "group_count": str(len(groups)),
                "avg_shared_grid_ratio_before": f"{avg(before):.12g}",
                "avg_shared_grid_ratio_after": f"{avg(after):.12g}",
                "avg_group_alignment_error_bound": f"{avg(bounds):.12g}",
            }
        )
    return output


def validate_query_metrics() -> list[dict[str, str]]:
    output: list[dict[str, str]] = []
    for method, path in [
        ("aligned_none", RESULT_DIR / "aligned_none.csv"),
        ("unaligned_plato", RESULT_DIR / "unaligned_plato.csv"),
    ]:
        rows = read_result_csv(path)
        by_source: dict[tuple[str, str, str, str], list[dict[str, str]]] = defaultdict(list)
        for row in rows:
            by_source[(row["scenario_id"], row["alignment_group"], row["source_id"], row["sensor_type"])].append(row)

        group_sources: dict[tuple[str, str], set[tuple[str, str]]] = defaultdict(set)
        for scenario_id, alignment_group, source_id, sensor_type in by_source:
            group_sources[(scenario_id, alignment_group)].add((source_id, sensor_type))
        if not any(len(sources) > 1 for sources in group_sources.values()):
            fail(f"{method} does not contain any multi-source alignment group")

        forbidden_cross_source_fields = [
            field
            for field in rows[0]
            if "cross_source" in field.lower() or "cross-source" in field.lower() or "aggregation" in field.lower()
        ]
        if forbidden_cross_source_fields:
            fail(f"{method} unexpectedly contains cross-source query fields: {forbidden_cross_source_fields}")

        for source, items in sorted(by_source.items()):
            query_types = {row["query_type"] for row in items}
            if query_types != REQUIRED_QUERY_TYPES:
                fail(f"{method} source {source} missing query types: {REQUIRED_QUERY_TYPES - query_types}")
            for row in items:
                segment_count = as_float(row.get("segment_count", row.get("segments", "0")))
                compression_ratio = as_float(row["compression_ratio"])
                speedup = as_float(row["cold_query_speedup"])
                mae = as_float(row["mean_absolute_error"])
                max_error = as_float(row["max_absolute_error"])
                total_bound = as_float(row["avg_total_error_bound"])
                cold_bound = as_float(row["avg_cold_merge_error_bound"])
                if segment_count <= 0:
                    fail(f"{method} source {source} has no segments")
                if compression_ratio <= 0:
                    fail(f"{method} source {source} has non-positive compression ratio")
                if speedup < 0 or mae < 0 or max_error < 0 or total_bound < 0 or cold_bound < 0:
                    fail(f"{method} source {source} has negative metrics")
                output.append(
                    {
                        "method": method,
                        "scenario_id": row["scenario_id"],
                        "alignment_group": row["alignment_group"],
                        "source_id": row["source_id"],
                        "sensor_type": row["sensor_type"],
                        "query_type": row["query_type"],
                        "segments": row["segment_count"],
                        "compression_ratio": row["compression_ratio"],
                        "speedup": row["cold_query_speedup"],
                        "mae": row["mean_absolute_error"],
                        "max_error": row["max_absolute_error"],
                        "avg_total_error_bound": row["avg_total_error_bound"],
                    }
                )
    return output


def write_csv(path: Path, rows: list[dict[str, str]], fieldnames: list[str]) -> None:
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(rows)


def markdown_table(rows: list[dict[str, str]], fields: list[str], limit: int | None = None) -> str:
    shown = rows if limit is None else rows[:limit]
    if not shown:
        return "\n"
    lines = [
        "| " + " | ".join(fields) + " |",
        "| " + " | ".join("---" for _ in fields) + " |",
    ]
    for row in shown:
        lines.append("| " + " | ".join(str(row.get(field, "")) for field in fields) + " |")
    if limit is not None and len(rows) > limit:
        lines.append(f"\n共 {len(rows)} 行，仅展示前 {limit} 行。")
    return "\n".join(lines) + "\n"


def write_report(
    schema_rows: list[dict[str, str]],
    group_rows: list[dict[str, str]],
    effect_rows: list[dict[str, str]],
    query_rows: list[dict[str, str]],
) -> None:
    aligned_groups = [row for row in group_rows if row["dataset_kind"] == "aligned"]
    unaligned_groups = [row for row in group_rows if row["dataset_kind"] == "unaligned"]
    source_examples = []
    seen = set()
    for row in query_rows:
        key = (row["scenario_id"], row["alignment_group"], row["source_id"], row["sensor_type"])
        if key in seen:
            continue
        seen.add(key)
        source_examples.append(
            {
                "scenario_id": row["scenario_id"],
                "alignment_group": row["alignment_group"],
                "source_id": row["source_id"],
                "sensor_type": row["sensor_type"],
            }
        )

    report = f"""# Scheme A 多源压缩前对齐验证报告

## 1. 数据格式是否符合新 schema

验证通过。`dataset_multisource_aligned/` 和 `dataset_multisource_unaligned/` 中的 CSV 均包含：

```text
scenario_id,source_id,sensor_type,t,value,raw_time,alignment_group
```

{markdown_table(schema_rows, ["dataset_kind", "dataset", "file", "row_count", "scenario_count", "alignment_group_count", "source_count", "sensor_type_count"])}

## 2. aligned 数据是否真正对齐

验证通过。aligned 目录中每个 `alignment_group` 内所有 source 的 timestamp set 完全相同，`shared_grid_ratio == 1`，且交集时间戳数量等于并集时间戳数量。

{markdown_table(aligned_groups, ["dataset", "alignment_group", "source_count", "intersection_timestamp_count", "union_timestamp_count", "shared_grid_ratio", "is_group_aligned", "is_each_source_clean"])}

## 3. unaligned 数据是否只是多源时间轴不一致，而不是脏数据

验证通过。unaligned 目录中每条 source 内部 timestamp 严格递增且无重复；同一 `alignment_group` 内不同 source 的 timestamp set 不完全相同，因此 `shared_grid_ratio < 1`。

{markdown_table(unaligned_groups, ["dataset", "alignment_group", "source_count", "intersection_timestamp_count", "union_timestamp_count", "shared_grid_ratio", "is_group_aligned", "is_each_source_clean"])}

## 4. plato + union grid 是否把 shared_grid_ratio 提升到 1

验证通过。`unaligned_plato.csv` 中 `shared_grid_ratio_before < 1`，`shared_grid_ratio_after == 1`，`is_group_aligned_before == false`，`is_group_aligned_after == true`。`aligned_none.csv` 保持 `shared_grid_ratio_before == shared_grid_ratio_after == 1`。

{markdown_table(effect_rows, ["method", "group_count", "avg_shared_grid_ratio_before", "avg_shared_grid_ratio_after", "avg_group_alignment_error_bound"])}

## 5. 对齐后是否每条 source 独立进入 PLA/Cold/Query

验证通过。每个 source 都独立产生 `point_query`、`range_sum`、`range_avg` 三类查询结果；每行结果均有正 segment 数、正压缩比、非负 speedup、非负 MAE 和非负总误差界。

参与验证的 source 示例：

{markdown_table(source_examples, ["scenario_id", "alignment_group", "source_id", "sensor_type"], limit=30)}

压缩态查询指标示例：

{markdown_table(query_rows, ["method", "scenario_id", "alignment_group", "source_id", "sensor_type", "query_type", "segments", "compression_ratio", "speedup", "mae", "max_error", "avg_total_error_bound"], limit=30)}

当前查询仍然是 per-source compressed query：同一个 `alignment_group` 内有多个 source，但每个 source 独立输出三类查询结果。结果 CSV 中未发现 cross-source query 或 cross-source aggregation 字段。

## 6. 当前未实现内容

当前没有实现跨 source 压缩态联合查询。

当前 plato 是工程实现：linear interpolation + local error bound，不宣称完整复现 Plato。
"""
    (VALIDATION_DIR / "validation_report.md").write_text(report, encoding="utf-8")


def main() -> None:
    VALIDATION_DIR.mkdir(parents=True, exist_ok=True)
    schema_rows, group_rows = validate_datasets()
    effect_rows = validate_alignment_effect()
    query_rows = validate_query_metrics()

    write_csv(
        VALIDATION_DIR / "validation_dataset_schema.csv",
        schema_rows,
        [
            "dataset_kind",
            "dataset",
            "file",
            "row_count",
            "scenario_count",
            "alignment_group_count",
            "source_count",
            "sensor_type_count",
        ],
    )
    write_csv(
        VALIDATION_DIR / "validation_dataset_groups.csv",
        group_rows,
        [
            "dataset_kind",
            "dataset",
            "alignment_group",
            "source_count",
            "per_source_point_count",
            "intersection_timestamp_count",
            "union_timestamp_count",
            "shared_grid_ratio",
            "is_group_aligned",
            "is_each_source_clean",
        ],
    )
    write_csv(
        VALIDATION_DIR / "validation_alignment_effect.csv",
        effect_rows,
        [
            "method",
            "group_count",
            "avg_shared_grid_ratio_before",
            "avg_shared_grid_ratio_after",
            "avg_group_alignment_error_bound",
        ],
    )
    write_csv(
        VALIDATION_DIR / "validation_query_metrics.csv",
        query_rows,
        [
            "method",
            "scenario_id",
            "alignment_group",
            "source_id",
            "sensor_type",
            "query_type",
            "segments",
            "compression_ratio",
            "speedup",
            "mae",
            "max_error",
            "avg_total_error_bound",
        ],
    )
    write_report(schema_rows, group_rows, effect_rows, query_rows)
    print(f"wrote {VALIDATION_DIR / 'validation_dataset_schema.csv'}")
    print(f"wrote {VALIDATION_DIR / 'validation_dataset_groups.csv'}")
    print(f"wrote {VALIDATION_DIR / 'validation_alignment_effect.csv'}")
    print(f"wrote {VALIDATION_DIR / 'validation_query_metrics.csv'}")
    print(f"wrote {VALIDATION_DIR / 'validation_report.md'}")


if __name__ == "__main__":
    main()
