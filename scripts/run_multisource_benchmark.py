#!/usr/bin/env python3
"""Build multi-source datasets and run the Scheme A benchmark."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "Release" / "ts_compress.exe"
OUT_DIR = ROOT / "results_multisource"


def run(command: list[str]) -> None:
    print(" ".join(command))
    subprocess.run(command, cwd=ROOT, check=True)


def main() -> None:
    OUT_DIR.mkdir(exist_ok=True)
    run([sys.executable, str(ROOT / "scripts" / "build_multisource_datasets.py")])
    if not EXE.exists():
        run(["cmake", "-S", str(ROOT), "-B", str(ROOT / "build")])
        run(["cmake", "--build", str(ROOT / "build"), "--config", "Release"])

    common = [
        "--multi-source",
        "--alignment-mode",
        "group",
        "--eps",
        "0.01",
        "--queries",
        "100",
        "--max-series",
        "24",
        "--max-points-per-series",
        "400",
        "--min-points-per-range",
        "10",
        "--enable-cold-merge",
        "--cold-eps",
        "0.02",
    ]
    run(
        [
            str(EXE),
            "--data",
            str(ROOT / "dataset_multisource_aligned"),
            "--alignment-strategy",
            "none",
            "--alignment-grid",
            "union",
            "--out",
            str(OUT_DIR / "aligned_none.csv"),
        ]
        + common
    )
    run(
        [
            str(EXE),
            "--data",
            str(ROOT / "dataset_multisource_unaligned"),
            "--alignment-strategy",
            "plato",
            "--alignment-grid",
            "union",
            "--out",
            str(OUT_DIR / "unaligned_plato.csv"),
        ]
        + common
    )
    run([sys.executable, str(ROOT / "scripts" / "summarize_multisource_results.py")])


if __name__ == "__main__":
    main()
