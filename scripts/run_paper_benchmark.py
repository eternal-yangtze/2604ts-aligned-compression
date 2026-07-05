#!/usr/bin/env python3
"""Run paper-oriented TSQC baselines and generate README assets."""

from __future__ import annotations

import csv
import math
import subprocess
import sys
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "results_paper"
EXE = ROOT / "build" / "Release" / "ts_compress.exe"
DATASETS = ["CricketX", "Lightning2", "Lightning7", "Wafer", "Bitcoin", "Geolife"]
METHODS = [
    ("PLA", ROOT / "dataset_afterhandled", ["--alignment-strategy", "none"]),
    ("PLA+Cold", ROOT / "dataset_afterhandled", ["--alignment-strategy", "none", "--enable-cold-merge", "--cold-eps", "0.02"]),
    (
        "PlatoAlign+PLA+Cold",
        ROOT / "dataset_unaligned_afterhandled",
        [
            "--alignment-strategy",
            "plato",
            "--alignment-step",
            "auto",
            "--timestamp-disorder-policy",
            "sort",
            "--enable-cold-merge",
            "--cold-eps",
            "0.02",
        ],
    ),
]


def run(command: list[str]) -> None:
    print(" ".join(command))
    subprocess.run(command, cwd=ROOT, check=True)


def build() -> None:
    run(["cmake", "-S", str(ROOT), "-B", str(ROOT / "build"), "-DTSQC_BUILD_TESTS=OFF"])
    run(["cmake", "--build", str(ROOT / "build"), "--config", "Release"])


def run_experiments() -> None:
    OUT_DIR.mkdir(exist_ok=True)
    for dataset in DATASETS:
        for method, data_dir, extra in METHODS:
            safe_method = method.replace("+", "_").replace("Align", "align").lower()
            out = OUT_DIR / f"{dataset}_{safe_method}.csv"
            command = [
                str(EXE),
                "--data",
                str(data_dir),
                "--include-dataset",
                dataset,
                "--eps",
                "0.01",
                "--queries",
                "100",
                "--max-series",
                "3",
                "--max-points-per-series",
                "5000",
                "--min-points-per-range",
                "10",
                "--seed",
                "42",
                "--out",
                str(out),
            ]
            run(command + extra)


def read_rows() -> list[dict[str, str]]:
    rows: list[dict[str, str]] = []
    for path in OUT_DIR.glob("*.csv"):
        if path.name in {"paper_summary.csv", "dataset_profile.csv"}:
            continue
        with path.open(newline="", encoding="utf-8") as handle:
            for row in csv.DictReader(handle):
                name = path.stem
                dataset = row["dataset_name"]
                if "platoalign_pla_cold" in name:
                    method = "PlatoAlign+PLA+Cold"
                elif "pla_cold" in name:
                    method = "PLA+Cold"
                else:
                    method = "PLA"
                row["method"] = method
                row["dataset"] = dataset
                rows.append(row)
    return rows


def avg(values: list[float]) -> float:
    return sum(values) / len(values) if values else 0.0


def summarize(rows: list[dict[str, str]]) -> list[dict[str, str]]:
    groups: dict[tuple[str, str], list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        groups[(row["method"], row["query_type"])].append(row)

    summary: list[dict[str, str]] = []
    for (method, query_type), items in sorted(groups.items()):
        use_cold = method != "PLA"
        cr_field = "cold_logical_compression_ratio" if use_cold else "logical_compression_ratio"
        summary.append(
            {
                "method": method,
                "query_type": query_type,
                "raw_points": f"{sum(int(float(r['raw_points'])) for r in items)}",
                "segments": f"{sum(int(float(r['cold_segment_count' if use_cold else 'segment_count'])) for r in items)}",
                "compression_ratio": f"{avg([float(r[cr_field]) for r in items]):.2f}",
                "speedup": f"{avg([float(r['cold_query_speedup']) for r in items]):.2f}",
                "mae": f"{avg([float(r['mean_absolute_error']) for r in items]):.6g}",
                "max_error": f"{avg([float(r['max_absolute_error']) for r in items]):.6g}",
                "error_bound": f"{avg([float(r['avg_total_error_bound']) for r in items]):.6g}",
            }
        )

    out = OUT_DIR / "paper_summary.csv"
    with out.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(summary[0]))
        writer.writeheader()
        writer.writerows(summary)
    return summary


def bars_svg(path: Path, labels: list[str], values: list[float], y_label: str) -> None:
    width, height = 760, 360
    margin_l, margin_b, margin_t, margin_r = 70, 64, 24, 24
    plot_w = width - margin_l - margin_r
    plot_h = height - margin_t - margin_b
    vmax = max(values) if values else 1.0
    vmax = vmax * 1.15 if vmax > 0 else 1.0
    bar_w = plot_w / max(1, len(values)) * 0.62
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="#ffffff"/>',
        f'<line x1="{margin_l}" y1="{height-margin_b}" x2="{width-margin_r}" y2="{height-margin_b}" stroke="#333"/>',
        f'<line x1="{margin_l}" y1="{margin_t}" x2="{margin_l}" y2="{height-margin_b}" stroke="#333"/>',
        f'<text x="18" y="{height/2}" transform="rotate(-90 18 {height/2})" font-size="14" fill="#111">{y_label}</text>',
    ]
    colors = ["#2f6f9f", "#8f5f2a", "#5b8a5a", "#8a4f7d", "#4d7770", "#9b5b48"]
    for i, (label, value) in enumerate(zip(labels, values)):
        cx = margin_l + (i + 0.5) * plot_w / max(1, len(values))
        h = 0 if vmax == 0 else value / vmax * plot_h
        x = cx - bar_w / 2
        y = height - margin_b - h
        parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{bar_w:.1f}" height="{h:.1f}" fill="{colors[i % len(colors)]}"/>')
        parts.append(f'<text x="{cx:.1f}" y="{height-margin_b+22}" text-anchor="middle" font-size="12" fill="#111">{label}</text>')
        parts.append(f'<text x="{cx:.1f}" y="{max(margin_t+14, y-6):.1f}" text-anchor="middle" font-size="12" fill="#111">{value:.2f}</text>')
    for tick in range(5):
        value = vmax * tick / 4
        y = height - margin_b - plot_h * tick / 4
        parts.append(f'<line x1="{margin_l-4}" y1="{y:.1f}" x2="{margin_l}" y2="{y:.1f}" stroke="#333"/>')
        parts.append(f'<text x="{margin_l-8}" y="{y+4:.1f}" text-anchor="end" font-size="11" fill="#111">{value:.2f}</text>')
    parts.append("</svg>")
    path.write_text("\n".join(parts), encoding="utf-8")


def write_markdown(summary: list[dict[str, str]]) -> None:
    methods = ["PLA", "PLA+Cold", "PlatoAlign+PLA+Cold"]
    method_rows = []
    for method in methods:
        items = [r for r in summary if r["method"] == method]
        method_rows.append(
            {
                "method": method,
                "compression_ratio": avg([float(r["compression_ratio"]) for r in items]),
                "speedup": avg([float(r["speedup"]) for r in items]),
                "mae": avg([float(r["mae"]) for r in items]),
                "error_bound": avg([float(r["error_bound"]) for r in items]),
            }
        )
    bars_svg(
        OUT_DIR / "fig_compression_ratio.svg",
        [r["method"] for r in method_rows],
        [r["compression_ratio"] for r in method_rows],
        "Compression ratio",
    )
    bars_svg(
        OUT_DIR / "fig_query_speedup.svg",
        [r["method"] for r in method_rows],
        [r["speedup"] for r in method_rows],
        "Speedup",
    )
    bars_svg(
        OUT_DIR / "fig_error_bound.svg",
        [r["method"] for r in method_rows],
        [r["error_bound"] for r in method_rows],
        "Error bound",
    )

    lines = [
        "| 方法 | 压缩比 | 查询加速比 | MAE | 平均总误差上界 |",
        "|---|---:|---:|---:|---:|",
    ]
    for row in method_rows:
        lines.append(
            f"| {row['method']} | {row['compression_ratio']:.2f} | {row['speedup']:.2f} | {row['mae']:.6g} | {row['error_bound']:.6g} |"
        )

    lines += [
        "",
        "| 方法 | 查询 | 点数 | 段数 | 压缩比 | 加速比 | MAE | 最大误差 | 误差上界 |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for row in summary:
        lines.append(
            f"| {row['method']} | {row['query_type']} | {row['raw_points']} | {row['segments']} | {row['compression_ratio']} | {row['speedup']} | {row['mae']} | {row['max_error']} | {row['error_bound']} |"
        )

    (OUT_DIR / "readme_tables.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> None:
    if "--skip-run" not in sys.argv:
        build()
        run_experiments()
    rows = read_rows()
    summary = summarize(rows)
    write_markdown(summary)
    print(f"wrote {OUT_DIR / 'paper_summary.csv'}")


if __name__ == "__main__":
    main()
