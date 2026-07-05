# Scheme A 指标定义与实验结果

本文档定义当前项目第一版科研指标，并列出当前已生成结果。所有数据来自：

- `results_multisource/summary_by_alignment.csv`
- `results_multisource/validation/*.csv`
- `results_paper/paper_summary.csv`

## 1. 对齐指标

设同一 `alignment_group` 内有 `m` 条 source，其时间戳集合为：

```text
T_1, T_2, ..., T_m
```

定义：

```text
intersection_timestamp_count = |T_1 ∩ T_2 ∩ ... ∩ T_m|
union_timestamp_count        = |T_1 ∪ T_2 ∪ ... ∪ T_m|
shared_grid_ratio            = intersection_timestamp_count / union_timestamp_count
```

判定：

```text
aligned   iff shared_grid_ratio = 1
unaligned iff each source is clean, but shared_grid_ratio < 1
```

其中 clean 表示：

```text
source 内部 timestamp 严格递增
source 内部无重复 timestamp
```

当前验证结果：

| dataset_kind | dataset | source_count | intersection | union | shared_grid_ratio | is_group_aligned | is_each_source_clean |
|---|---|---:|---:|---:|---:|---:|---:|
| aligned | Bitcoin | 2 | 400 | 400 | 1 | 1 | 1 |
| aligned | CricketX | 4 | 300 | 300 | 1 | 1 | 1 |
| aligned | Geolife | 4 | 244 | 244 | 1 | 1 | 1 |
| aligned | Lightning2 | 4 | 400 | 400 | 1 | 1 | 1 |
| aligned | Lightning7 | 4 | 319 | 319 | 1 | 1 | 1 |
| aligned | Wafer | 4 | 152 | 152 | 1 | 1 | 1 |
| unaligned | Bitcoin | 2 | 201 | 366 | 0.549180327869 | 0 | 1 |
| unaligned | CricketX | 4 | 121 | 295 | 0.410169491525 | 0 | 1 |
| unaligned | Geolife | 4 | 1 | 595 | 0.00168067226891 | 0 | 1 |
| unaligned | Lightning2 | 4 | 161 | 393 | 0.409669211196 | 0 | 1 |
| unaligned | Lightning7 | 4 | 129 | 313 | 0.41214057508 | 0 | 1 |
| unaligned | Wafer | 4 | 62 | 149 | 0.41610738255 | 0 | 1 |

## 2. 对齐性能结果

当前采用：

```text
unaligned data + plato strategy + union grid
```

结果：

| method | group_count | avg_shared_grid_ratio_before | avg_shared_grid_ratio_after | avg_group_alignment_error_bound |
|---|---:|---:|---:|---:|
| aligned_none | 6 | 1 | 1 | 0 |
| unaligned_plato | 6 | 0.349883030909 | 1 | 1.04827443636 |

结论：

```text
plato + union grid 将 unaligned 多源数据的 shared_grid_ratio 从 0.349883030909 提升到 1。
```

## 3. 压缩指标

压缩基线是原始点存储：

```text
raw_bytes = point_count * sizeof(double) * 2
```

压缩态逻辑存储：

```text
logical_segment_bytes = sizeof(double) * 2 + sizeof(uint32)
logical_total_bytes   = segment_count * logical_segment_bytes
```

压缩比：

```text
logical_compression_ratio = raw_bytes / logical_total_bytes
```

当前 Scheme A 结果：

| dataset | method | strategy | compression_ratio |
|---|---|---|---:|
| Bitcoin | aligned_none | none | 320 |
| Bitcoin | unaligned_plato | plato | 292.8 |
| CricketX | aligned_none | none | 0.932183 |
| CricketX | unaligned_plato | plato | 1.17507 |
| Geolife | aligned_none | none | 138.267 |
| Geolife | unaligned_plato | plato | 337.167 |
| Lightning2 | aligned_none | none | 1.29161 |
| Lightning2 | unaligned_plato | plato | 1.67469 |
| Lightning7 | aligned_none | none | 1.08518 |
| Lightning7 | unaligned_plato | plato | 1.4013 |
| Wafer | aligned_none | none | 3.3244 |
| Wafer | unaligned_plato | plato | 3.97455 |

解释：

- Bitcoin 和 Geolife 长序列压缩比高。
- CricketX/Lightning/Wafer 这类短 UCR 序列压缩收益较弱，部分情况下低于 1，说明 segment 元数据开销大于节省空间。

## 4. 查询指标

查询基线是 raw scan：

```text
TruthQueryEngine(series)
```

压缩态查询：

```text
CompressedQueryEngine(segments)
```

指标：

```text
speedup = raw_query_time_ms / compressed_query_time_ms
MAE     = mean(|truth - approximate|)
max_error = max(|truth - approximate|)
```

当前 Scheme A 汇总：

| dataset | method | speedup | MAE | error_bound |
|---|---|---:|---:|---:|
| Bitcoin | aligned_none | 5.9514 | 1.09833 | 1.09833 |
| Bitcoin | unaligned_plato | 5.75275 | 1.10531 | 1.10531 |
| CricketX | aligned_none | 0.209255 | 9.41523 | 9.42973 |
| CricketX | unaligned_plato | 0.250614 | 7.00955 | 7.05618 |
| Geolife | aligned_none | 4.37001 | 9.22664 | 9.22669 |
| Geolife | unaligned_plato | 6.38868 | 1576.12 | 1576.12 |
| Lightning2 | aligned_none | 0.293098 | 12.86 | 12.8698 |
| Lightning2 | unaligned_plato | 0.326009 | 10.1251 | 10.1471 |
| Lightning7 | aligned_none | 0.245381 | 8.99397 | 9.00651 |
| Lightning7 | unaligned_plato | 0.327452 | 6.6606 | 6.70041 |
| Wafer | aligned_none | 0.530159 | 1.29106 | 1.29405 |
| Wafer | unaligned_plato | 0.589647 | 0.859429 | 0.87617 |

解释：

- 查询加速在长序列上更明显。
- 短序列 benchmark 中函数调用、索引、计时开销会抵消压缩态查询收益。
- Geolife unaligned 的 MAE 很大，是当前多源构造把不同量纲变量纳入同一 generic `value` group 的结果，不应解释为压缩算法普遍失效。

## 5. Paper Baseline Benchmark

来自 `results_paper/paper_summary.csv`：

| Method | Query | compression_ratio | speedup | MAE | error_bound |
|---|---|---:|---:|---:|---:|
| PLA | point_query | 99.95 | 1.07 | 0.0321256 | 0.0361894 |
| PLA | range_avg | 99.95 | 3.49 | 0.015821 | 0.0198848 |
| PLA | range_sum | 99.95 | 3.30 | 936.92 | 936.924 |
| PLA+Cold | point_query | 159.52 | 1.32 | 0.0334336 | 0.0407207 |
| PLA+Cold | range_avg | 159.52 | 4.34 | 0.0164349 | 0.023722 |
| PLA+Cold | range_sum | 159.52 | 4.19 | 1455.28 | 1455.28 |
| PlatoAlign+PLA+Cold | point_query | 3040.23 | 2.57 | 0.0206338 | 0.113129 |
| PlatoAlign+PLA+Cold | range_avg | 3040.23 | 47.78 | 0.0203675 | 0.112862 |
| PlatoAlign+PLA+Cold | range_sum | 3040.23 | 43.42 | 41.2316 | 41.3242 |

该表提供三类 baseline：

```text
PLA
PLA+Cold
PlatoAlign+PLA+Cold
```

对比结论：

- Cold merge 提高压缩比和查询速度，但可能增大部分查询误差。
- PlatoAlign+PLA+Cold 在该 benchmark 汇总中具有最高压缩比和 range 查询 speedup。
- 当前 Scheme A 多源验证主要证明对齐链路和 per-source 压缩态查询成立；完整跨 source 查询不是本阶段指标。

## 6. 当前可以支撑的科研表述

可以支撑：

```text
1. 多源数据被显式组织为 scenario/source/sensor/alignment_group。
2. aligned 与 unaligned 有可计算、可复现的 group-level 指标。
3. unaligned 数据不是 dirty data。
4. plato + union grid 能把 shared_grid_ratio 提升到 1。
5. 对齐后每条 source 复用既有 PLA/Cold/CompressedQuery pipeline。
6. 压缩比、查询 speedup、MAE、error_bound 均有 raw baseline。
```

不能支撑：

```text
1. 已实现跨 source 压缩态联合查询。
2. 已完整复现 Plato 论文全部算法。
3. 当前多源构造完全还原真实工业设备语义。
```

